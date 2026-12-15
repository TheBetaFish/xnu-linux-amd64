#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""XNULINUX, OpenAI Codex. Foreground relay for a local interactive TTY."""
import os, sys, termios, tty, select, stat, signal

def pump(fd, source, target):
    send = bytearray()
    done = False
    while not done or send:
        read = [fd]
        if not done and len(send) < 65536:
            read.append(source)
        readable, writable, _ = select.select(read, [fd] if send else [], [])
        if fd in readable:
            try:
                b = os.read(fd, 4096)
            except BlockingIOError:
                pass
            else:
                if not b:
                    return 1 if send else 0
                while b:
                    n = os.write(target, b)
                    if not n:
                        raise OSError("terminal unavailable")
                    b = b[n:]
        if source in readable:
            b = os.read(source, min(4096, 65536 - len(send)))
            line, esc, _ = b.partition(b'\x1d')
            send.extend(line)
            done = not b or bool(esc)
        if fd in writable:
            try:
                n = os.write(fd, send)
                if not n:
                    raise OSError("no progress")
                del send[:n]
            except BlockingIOError:
                pass
    return 0


def relay(fd, source, target):
    saved = termios.tcgetattr(source)
    try:
        tty.setraw(source, termios.TCSANOW)
        return pump(fd, source, target)
    finally:
        termios.tcsetattr(source, termios.TCSANOW, saved)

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
        return relay(fd, 0, 1)
    finally:
        os.close(fd)

if __name__ == '__main__':
    sys.exit(main())
