#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Host terminal bridge for the private KVM guest (development evidence).

Claude (Anthropic), R112 candidate, revision 3. Runs COMMAND (timeout + QEMU)
on a new pseudo terminal, relays it to the owner's terminal and records
every chunk with the host's monotonic receive time in RUN/tty.timed.

--kernel BASE  The guest's kernel log console (ttyS1) arrives on the FIFO
               BASE.out (QEMU `-chardev pipe,path=BASE`; BASE.in is created
               too). It is written to RUN/kernel.log and recorded. From it
               the bridge shows the owner exactly three kinds of lines, each
               when received: "Initializing hardware..." once at the first
               kernel byte (Linux has started), "Starting XNU..." once at
               the loader's last boot_prepare() line ("xnu: vstart"), which
               xnu_loader.c prints right before xnu_run(), and every kernel
               line logged at KERN_CRIT or more severe (console_msg_format=
               syslog gives the level from the source, not from the text).
--probe        Answers the first correctly framed "dsh$ " with one
               echo 'AAAAAA''BBBBBB' and LF (fresh random halves). The probe
               is accepted only when the guest output after that prompt is
               exactly the echoed command, the standalone result line and
               one new prompt, followed by quiet; owner input during the
               probe invalidates it. Nothing typed by the owner is dropped.

Record format: magic b"XFTT1\\n", then per record: kind (s start, i owner
input, o guest terminal output, p probe input, k kernel console bytes,
d line shown by the bridge, e exit status), u64 monotonic ns, u32 length,
bytes. For p the time is when the whole command was written.

Usage: ttybridge.py [--probe] [--kernel BASE] RUN_DIR -- COMMAND...
Exit status: the command's status (128+signal if it was killed).
"""
import errno, fcntl, json, os, pty, re, secrets, select, signal, struct, sys, termios, time, tty

MAGIC = b"XFTT1\n"
PROMPT = b"dsh$ "
QUIET_NS = 500_000_000
STARTING_XNU = re.compile(rb"fki: xnu: vstart 0x[0-9a-f]+$")
SYSLOG = re.compile(rb"^<(\d+)>(?:\[[ 0-9.]+\] )?(.*)$")


def write_all(fd, data):
    view = memoryview(data)
    while view:
        try:
            view = view[os.write(fd, view):]
        except BlockingIOError:
            select.select([], [fd], [])
        except InterruptedError:
            continue


class Probe:
    """One strict echo probe. States end in done or rejected:*."""

    def __init__(self, require_phase=None, command=None):
        if command is None:
            command = f"echo '{secrets.token_hex(3)}''{secrets.token_hex(3)}'\n".encode()
        match = re.fullmatch(rb"echo '([0-9a-f]{6})''([0-9a-f]{6})'\n", command)
        if not match:
            raise ValueError("malformed probe command")
        self.command = command
        self.result = match[1] + match[2]
        # R112 serial captures include CR CR LF. Accept both terminators
        # at the two line boundaries only, even across partial reads.
        eols = (b"\r\n", b"\r\r\n")
        self.expect = tuple(command[:-1] + a + self.result + b + PROMPT
                            for a in eols for b in eols)
        self.seen = bytearray()       # all guest output so far
        self.after = bytearray()      # guest output after the first prompt
        self.state = "wait-prompt"
        self.require_phase = require_phase
        self.phase_seen = require_phase is None
        self.times = {}

    def phase(self):
        self.phase_seen = True

    def owner_input(self, now):
        if self.state in ("sending", "wait-result", "quiet"):
            self.state = "rejected:owner-input-during-probe"

    def output(self, data, now):
        """Feed guest output; returns the command to send, or b""."""
        if self.state == "wait-prompt":
            self.seen += data
            at = self.seen.find(PROMPT)
            if at < 0:
                return b""
            framed = at == 0 or self.seen[at - 1:at] in (b"\n", b"\r")
            previous = re.split(rb"[\r\n]", bytes(self.seen[:at]).rstrip(b"\r\n"))[-1]
            if not framed:
                self.state = "rejected:first-prompt-not-framed"
            elif previous and PROMPT.startswith(previous):
                self.state = "rejected:damaged-prompt-before-first"
            elif not self.phase_seen:
                self.state = "rejected:prompt-before-xnu-started"
            elif self.seen.find(PROMPT, at + 1) >= 0 or len(self.seen) > at + len(PROMPT):
                self.state = "rejected:first-prompt-not-last"
            else:
                self.times["prompt_last_byte_ns"] = now
                self.state = "sending"
                return self.command
            return b""
        if self.state in ("wait-result", "quiet"):
            self.after += data
            if self.state == "quiet" or not any(x.startswith(self.after) for x in self.expect):
                self.state = "rejected:output-differs"
                return b""
            if self.after in self.expect:
                self.times["result_and_prompt_ns"] = now
                self.state = "quiet"
        return b""

    def sent(self, now):
        self.times["command_sent_ns"] = now
        self.state = "wait-result"

    def tick(self, now):
        if self.state == "quiet" and now - self.times["result_and_prompt_ns"] >= QUIET_NS:
            self.state = "done"


def main(argv):
    probe = kernel = None
    while argv and argv[0].startswith("--") and argv[0] != "--":
        if argv[0] == "--probe":
            probe, argv = True, argv[1:]
        elif argv[0] == "--kernel":
            kernel, argv = argv[1], argv[2:]
        else:
            sys.exit(__doc__)
    if len(argv) < 3 or argv[1] != "--":
        sys.exit(__doc__)
    run, command = argv[0], argv[2:]
    if probe:
        probe = Probe(require_phase=b"kernel" if kernel else None)
    rec = os.open(os.path.join(run, "tty.timed"), os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_CLOEXEC, 0o600)
    write_all(rec, MAGIC)

    def record(kind, now, data):
        write_all(rec, kind + struct.pack("<QI", now, len(data)) + data)

    klog = kfile = keep = None
    if kernel:
        for suffix in (".in", ".out"):
            os.mkfifo(kernel + suffix, 0o600)
        klog = os.open(kernel + ".out", os.O_RDONLY | os.O_NONBLOCK | os.O_CLOEXEC)
        keep = os.open(kernel + ".out", os.O_WRONLY | os.O_CLOEXEC)   # no EOF before QEMU opens it
        kfile = os.open(os.path.join(run, "kernel.log"), os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_CLOEXEC, 0o600)
    shown = set()
    kline = bytearray()

    def show(now, text):
        line = b"\r\n" + text + b"\r\n"
        write_all(1, line)
        record(b"d", time.monotonic_ns(), text)

    master, slave = pty.openpty()
    owner_tty = os.isatty(0)
    attrs = termios.tcgetattr(0 if owner_tty else slave)
    # This private PTY transports serial bytes. Clear the output maps too:
    # a stdio backend may enable OPOST again, activating inherited ONLCR.
    # Keep input handling and signals (including Ctrl-C) under its control.
    attrs[1] = 0
    termios.tcsetattr(slave, termios.TCSANOW, attrs)
    if owner_tty:
        fcntl.ioctl(slave, termios.TIOCSWINSZ, fcntl.ioctl(0, termios.TIOCGWINSZ, b"\0" * 8))
    child = os.fork()
    if not child:
        os.close(master)
        os.setsid()
        fcntl.ioctl(slave, termios.TIOCSCTTY, 0)
        os.dup2(slave, 0)
        os.dup2(slave, 1)
        os.close(slave)
        os.execvp(command[0], command)
    os.close(slave)
    saved = termios.tcgetattr(0) if os.isatty(0) else None
    started = time.monotonic_ns()
    record(b"s", started, b"")
    status = None
    try:
        if saved:
            tty.setraw(0, termios.TCSANOW)
        sources = [master, 0] + ([klog] if klog is not None else [])
        while master in sources:
            readable, _, _ = select.select(sources, [], [], 0.1)
            if probe:
                probe.tick(time.monotonic_ns())
            # Each record carries the time its own read returned.
            if 0 in readable:
                data = os.read(0, 4096)
                now = time.monotonic_ns()
                if not data:
                    sources.remove(0)
                else:
                    record(b"i", now, data)
                    if probe:
                        probe.owner_input(now)
                    write_all(master, data)
            if klog is not None and klog in readable:
                data = os.read(klog, 65536)
                now = time.monotonic_ns()
                if data:
                    record(b"k", now, data)
                    write_all(kfile, data)
                    if b"hardware" not in shown:
                        shown.add(b"hardware")
                        show(now, b"Initializing hardware...")
                    kline += data
                    *lines, rest = bytes(kline).split(b"\n")
                    kline = bytearray(rest)
                    for line in lines:
                        line = line.rstrip(b"\r")
                        m = SYSLOG.match(line)
                        level, text = (int(m[1]) & 7, m[2]) if m else (None, line)
                        if b"xnu" not in shown and STARTING_XNU.search(text):
                            shown.add(b"xnu")
                            show(now, b"Starting XNU...")
                            if probe:
                                probe.phase()
                        elif level is not None and level <= 2:
                            show(now, text)
            if master in readable:
                try:
                    data = os.read(master, 65536)
                except OSError as exc:
                    if exc.errno != errno.EIO:
                        raise
                    data = b""
                now = time.monotonic_ns()
                if not data:
                    sources.remove(master)
                    break
                record(b"o", now, data)
                write_all(1, data)
                if probe:
                    reply = probe.output(data, now)
                    if reply:
                        write_all(master, reply)
                        done = time.monotonic_ns()
                        record(b"p", done, reply)
                        probe.sent(done)
    finally:
        if saved:
            try:
                termios.tcsetattr(0, termios.TCSANOW, saved)
            except (termios.error, OSError):
                pass
        try:
            status = os.waitpid(child, 0)[1]
        except ChildProcessError:
            status = None
        record(b"e", time.monotonic_ns(), struct.pack("<i", -1 if status is None else status))
        os.close(rec)
        for fd in (klog, keep, kfile):
            if fd is not None:
                os.close(fd)
        if probe:
            with open(os.path.join(run, "probe.json"), "x") as f:
                json.dump(dict(command=probe.command.decode(), result=probe.result.decode(),
                               state=probe.state, started_ns=started, **probe.times), f, indent=2)
    if status is None:
        return 1
    return os.waitstatus_to_exitcode(status) if not os.WIFSIGNALED(status) else 128 + os.WTERMSIG(status)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
