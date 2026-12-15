#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""XNULINUX, OpenAI Codex. Foreground relay for a local interactive TTY.

Claude (Anthropic), R112 candidate: input already accepted is delivered or
reported lost; output to a slow or stalled terminal is queued (bounded) and
written without blocking through a private open file description, so a
stuck terminal never stops Ctrl-] or the end of the session.
"""
import errno, os, sys, termios, tty, select, stat, signal, time

# Relay outcomes. Zero is reserved for a clean channel EOF with no input left.
REMOTE_EOF, LOST_INPUT, DISCONNECT, LOCAL_EOF = 0, 1, 125, 126
# The same local endings when accepted input could not be delivered, and a
# terminal that can no longer be read or written.
DISCONNECT_LOST, LOCAL_EOF_LOST, TERMINAL_LOST = 123, 122, 121
LOST = {DISCONNECT: DISCONNECT_LOST, LOCAL_EOF: LOCAL_EOF_LOST}
# After Ctrl-] or a local EOF, accepted input is still delivered for at most
# this long; at a remote EOF pending output gets the same time.
DRAIN_LIMIT = 2.0
INPUT_MAX = OUTPUT_MAX = 65536


def private_writer(target):
    """A non-blocking descriptor for target that shares no file status flags
    with other users of target (a new open file description). Returns
    (fd, owned)."""
    for path in (lambda: os.ttyname(target), lambda: f"/proc/self/fd/{target}"):
        try:
            return os.open(path(), os.O_WRONLY | os.O_NOCTTY | os.O_NONBLOCK | os.O_CLOEXEC), True
        except OSError:
            continue
    if os.get_blocking(target):
        raise OSError(errno.ENOTSUP, "no private non-blocking terminal descriptor")
    return target, False


def pump(fd, source, target, drain_limit=DRAIN_LIMIT, *, ready=None):
    send, out = bytearray(), bytearray()
    ending = deadline = None
    remote_eof = False
    # XNULINUX controller. Never wait for the peer to open, and wait for it
    # to drain only within drain_limit. Ctrl-] and a closed local input are
    # reported separately so a supervisor can tell a request from a lost
    # terminal.
    owned = False
    try:
        try:
            writer, owned = private_writer(target)
            if ready is not None:
                os.write(ready, b"R")
        except OSError:
            return TERMINAL_LOST
        finally:
            if ready is not None:
                os.close(ready)     # EOF without R means setup failed
        while True:
            if remote_eof:
                if send:
                    return LOST[ending] if ending in LOST else LOST_INPUT
                if not out:
                    return REMOTE_EOF if ending is None else ending
            elif ending is not None and not send:
                return ending
            timeout = None
            if deadline is not None:
                timeout = deadline - time.monotonic()
                if timeout <= 0:
                    if remote_eof:
                        return TERMINAL_LOST
                    return LOST[ending]
            readers = []
            if ending is None and not remote_eof and len(send) < INPUT_MAX:
                readers.append(source)
            if not remote_eof and len(out) < OUTPUT_MAX:
                readers.append(fd)
            writers = ([fd] if send and not remote_eof else []) + ([writer] if out else [])
            readable, writable, _ = select.select(readers, writers, [], timeout)
            if source in readable:
                try:
                    b = os.read(source, INPUT_MAX - len(send))
                except OSError:
                    return LOST[ending] if ending in LOST else TERMINAL_LOST
                if not b:
                    ending = LOCAL_EOF
                else:
                    cut = b.find(b'\x1d')
                    if cut >= 0:
                        b, ending = b[:cut], DISCONNECT
                    send.extend(b)
                if ending is not None:
                    deadline = time.monotonic() + drain_limit
            if fd in readable:
                try:
                    b = os.read(fd, OUTPUT_MAX - len(out))
                except BlockingIOError:
                    b = None
                if b == b"":
                    remote_eof = True
                    if deadline is None:
                        deadline = time.monotonic() + drain_limit
                elif b:
                    out.extend(b)
            if writer in writable and out:
                try:
                    del out[:os.write(writer, out)]
                except BlockingIOError:
                    pass
                except OSError:
                    return LOST[ending] if ending in LOST else TERMINAL_LOST
            if fd in writable and send:
                try:
                    n = os.write(fd, send)
                    if not n:
                        raise OSError("no progress")
                    del send[:n]
                except BlockingIOError:
                    pass
                except (BrokenPipeError, ConnectionResetError):
                    remote_eof = True
    finally:
        if owned:
            os.close(writer)


def relay(fd, source, target, ready=None):
    """Announce readiness only after raw mode and writer setup succeed."""
    saved = termios.tcgetattr(source)
    try:
        tty.setraw(source, termios.TCSANOW)
        return pump(fd, source, target, ready=ready)
    finally:
        try:
            termios.tcsetattr(source, termios.TCSANOW, saved)
        except (termios.error, OSError):
            pass        # the terminal is gone; the outcome above stands


def main():
    if len(sys.argv) != 1 or not os.isatty(0) or not os.isatty(1):
        sys.exit("Run from a terminal. Ctrl-] disconnects.")
    fd = os.open('/dev/xnu-chan0', os.O_RDWR | os.O_CLOEXEC | os.O_NOFOLLOW | os.O_NONBLOCK)
    try:
        if not stat.S_ISCHR(os.fstat(fd).st_mode):
            sys.exit("Expected the FKI character device")
        def interrupt(sig, _frame):
            raise SystemExit(128 + sig)
        for sig in (signal.SIGHUP, signal.SIGTERM, signal.SIGQUIT):
            signal.signal(sig, interrupt)
        print("Channel 0 open. Ctrl-] disconnects.", file=sys.stderr)
        rc = relay(fd, 0, 1)
        # Standalone contract unchanged: a local disconnect is 125; lost
        # input or a lost terminal is 1.
        return {DISCONNECT: 125, LOCAL_EOF: 125, REMOTE_EOF: 0}.get(rc, 1)
    finally:
        os.close(fd)

if __name__ == '__main__':
    sys.exit(main())
