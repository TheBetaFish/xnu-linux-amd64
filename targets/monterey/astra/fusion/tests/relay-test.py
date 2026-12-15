#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""console.py relay: pump() end cases and the standalone main() contract.

Claude (Anthropic), R112 candidate. pump() runs on real pipes and
socketpairs; nothing in console.py is replaced. Waits are bound to
events (process exit, bytes received), never to a fixed sleep. The
standalone main() is executed as a program in a private user and mount
namespace whose /dev/xnu-chan0 is a pseudo-terminal (a character device).

Usage: relay-test.py CONTROLLER_DIR
Needs: unshare -U -m. The interpreter running this file, its prefix and /usr
are bind-mounted into the private root of the standalone runs.
"""
import os, pty, select, signal, socket, subprocess, sys, tempfile, termios, time
from pathlib import Path

CTRL = Path(sys.argv[1]).resolve()
results = []


def check(name, cond):
    results.append(bool(cond))
    print(f"{name:64} {'ok' if cond else 'FAIL'}", flush=True)


def load():
    g = {"__name__": "relay_test"}
    exec(compile((CTRL / "console.py").read_bytes(), "console.py", "exec"), g)
    return g


def run_pump(feed, peer_reads=True, close_remote_first=False, fill=False, limit=0.3):
    g = load()
    src_r, src_w = os.pipe()
    tgt_r, tgt_w = os.pipe()
    a, b = socket.socketpair()
    a.setblocking(False)
    if fill:
        b.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 4096)
        a.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 4096)
        try:
            while True:
                a.send(b"x" * 4096)
        except BlockingIOError:
            pass
    if close_remote_first:
        b.close()
    os.write(src_w, feed)
    os.close(src_w)
    got = bytearray()
    pid = os.fork()
    if not pid:
        os._exit(g["pump"](a.fileno(), src_r, tgt_w, limit))
    a.close()
    os.close(src_r)
    status = None
    while status is None:
        fds = [b] if (peer_reads and not close_remote_first) else []
        r, _, _ = select.select(fds, [], [], 0.05)
        if r:
            d = b.recv(65536)
            got += d
        done, st = os.waitpid(pid, os.WNOHANG)
        if done:
            status = os.waitstatus_to_exitcode(st)
    if peer_reads and not close_remote_first:
        b.setblocking(False)
        try:
            got += b.recv(65536)
        except BlockingIOError:
            pass
    return status, bytes(got), g


g = load()


def readiness_failure():
    master, slave = pty.openpty()
    ready, notify = os.pipe()
    before = termios.tcgetattr(slave)
    try:
        # Unopenable output must not cause the supervisor to submit a grant.
        rc = g["relay"](master, slave, 1000000, notify)
        return (rc == g["TERMINAL_LOST"] and select.select([ready], [], [], 0)[0]
                and os.read(ready, 1) == b"" and termios.tcgetattr(slave) == before)
    finally:
        for fd in (ready, master, slave):
            os.close(fd)


def stalled_supervisor():
    scope = {"__name__": "controller_test"}
    exec(compile((CTRL / "terminal.py").read_bytes(), "terminal.py", "exec"), scope)
    master, slave = pty.openpty()
    # Stop the output queue deterministically. No process drains the master.
    termios.tcflow(slave, termios.TCOOFF)
    pid = os.fork()
    if not pid:
        os.close(master)
        os.dup2(slave, 2)
        os.close(slave)
        os._exit(0 if scope["say"]("Waiting for the submitter to return the grant.") is False else 1)
    pfd = os.pidfd_open(pid)
    try:
        if not select.select([pfd], [], [], 1)[0]:
            os.kill(pid, signal.SIGKILL)
        return os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]) == 0 and os.get_blocking(slave)
    finally:
        termios.tcflow(slave, termios.TCOON)
        for fd in (pfd, master, slave):
            os.close(fd)


check("failed writer: no ready byte, terminal settings restored", readiness_failure())
check("stopped PTY: supervisor returns, shared fd remains blocking", stalled_supervisor())
st, got, _ = run_pump(b"id\n")
check("input then local EOF: delivered, LOCAL_EOF (126)", st == g["LOCAL_EOF"] and got == b"id\n")
st, got, _ = run_pump(b"ls /bin\n\x1dignored")
check("input and Ctrl-] in one chunk: input delivered, DISCONNECT (125)", st == g["DISCONNECT"] and got == b"ls /bin\n")
st, got, _ = run_pump(b"id\n", peer_reads=False, fill=True, limit=0.3)
check("local EOF, peer never drains: LOCAL_EOF_LOST (122) after the limit", st == g["LOCAL_EOF_LOST"])
st, got, _ = run_pump(b"id\n", close_remote_first=True)
check("remote EOF with input pending: LOST_INPUT (1), never clean", st == g["LOST_INPUT"])
st, got, _ = run_pump(b"")
check("local EOF, nothing pending: LOCAL_EOF", st == g["LOCAL_EOF"])

# Remote EOF first with nothing queued, and remote output to the terminal.
src_r, src_w = os.pipe()
tgt_r, tgt_w = os.pipe()
a, b = socket.socketpair()
a.setblocking(False)
b.sendall(b"dsh$ ")
b.close()
pid = os.fork()
if not pid:
    os._exit(g["pump"](a.fileno(), src_r, tgt_w))
st = os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1])
check("remote EOF, nothing pending: REMOTE_EOF (0), output relayed", st == 0 and os.read(tgt_r, 64) == b"dsh$ ")
os.close(src_w)


# A stalled terminal: its output queue is full and nobody reads it.
def stalled_case(remote_closes):
    g = load()
    tm, ts = pty.openpty()
    import tty as _tty
    _tty.setraw(ts)
    w = os.open(os.ttyname(ts), os.O_WRONLY | os.O_NONBLOCK | os.O_NOCTTY)
    try:
        while True:
            os.write(w, b"z" * 4096)
    except BlockingIOError:
        pass
    os.close(w)
    src_r, src_w = os.pipe()
    a, b = socket.socketpair()
    a.setblocking(False)
    b.sendall(b"o" * 4096)
    if remote_closes:
        b.shutdown(socket.SHUT_WR)
    else:
        os.write(src_w, b"id\n\x1d")
    t0 = time.monotonic()
    pid = os.fork()
    if not pid:
        os._exit(g["pump"](a.fileno(), src_r, ts, 0.5))
    st = os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1])
    took = time.monotonic() - t0
    b.setblocking(False)
    try:
        got = b.recv(64)
    except BlockingIOError:
        got = b""
    return g, st, got, took

g2, st, got, took = stalled_case(False)
check("stalled terminal: input still delivered, Ctrl-] returns DISCONNECT in time",
      st == g2["DISCONNECT"] and got == b"id\n" and took < 2.0)
g2, st, got, took = stalled_case(True)
check("stalled terminal at remote EOF: TERMINAL_LOST (121) after the limit", st == g2["TERMINAL_LOST"] and took < 2.0)

# The terminal itself fails (read error): TERMINAL_LOST, not a clean end.
tm, ts = pty.openpty()
a, b = socket.socketpair()
a.setblocking(False)
os.close(tm)
pid = os.fork()
if not pid:
    os._exit(g["pump"](a.fileno(), ts, ts, 0.3))
st = os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1])
check("terminal hangup (read error): TERMINAL_LOST (121)", st == g["TERMINAL_LOST"])


def standalone(keys, remote_closes=False):
    """console.py as a program, /dev/xnu-chan0 a pty slave."""
    if os.environ.get("RELAY_INNER") != "1":
        raise SystemExit("needs the namespace")
    root = Path(tempfile.mkdtemp(prefix="relay-"))
    for d in ("dev/pts", "tmp"):
        (root / d).mkdir(parents=True, exist_ok=True)
    paths = {"/usr", "/etc", os.path.dirname(os.path.realpath(sys.executable)), os.path.realpath(sys.base_prefix)}
    if os.path.isdir("/usr/lib/x86_64-linux-gnu"):
        (root / "lib/x86_64-linux-gnu").mkdir(parents=True)
        subprocess.run(["mount", "--rbind", "/usr/lib/x86_64-linux-gnu", str(root / "lib/x86_64-linux-gnu")], check=True)
    for p in sorted(paths, key=len):
        if any(p != q and p.startswith(q + "/") for q in paths):
            continue
        (root / p.lstrip("/")).mkdir(parents=True, exist_ok=True)
        subprocess.run(["mount", "--rbind", p, str(root / p.lstrip("/"))], check=True)
    for link, target in (("lib64", "usr/lib64"), ("bin", "usr/bin")):
        if not (root / link).exists():
            os.symlink(target, root / link)
    xm, xs = pty.openpty()           # the "XNU" side of chan0
    tm, ts = pty.openpty()           # the user's terminal
    (root / "dev/xnu-chan0").touch()
    subprocess.run(["mount", "--bind", os.ttyname(xs), str(root / "dev/xnu-chan0")], check=True)
    # The user terminal gets a device name inside the root (ttyname() needs one).
    user_tty = root / "dev/ttyS9"          # as init's /dev/ttyS0: a name under /dev
    user_tty.parent.mkdir(parents=True, exist_ok=True)
    user_tty.touch()
    subprocess.run(["mount", "--bind", os.ttyname(ts), str(user_tty)], check=True)
    (root / "console.py").write_bytes((CTRL / "console.py").read_bytes())
    pid = os.fork()
    if not pid:
        os.close(tm)
        os.close(xm)
        os.chroot(root)
        os.chdir("/")
        os.setsid()
        os.dup2(ts, 0)
        os.dup2(ts, 1)
        os.dup2(ts, 2)
        os.execv(sys.executable, [sys.executable, "-I", "/console.py"])
    os.close(ts)
    os.close(xs)
    out = b""
    sent = False
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        r, _, _ = select.select([tm, xm], [], [], 0.05)
        if tm in r:
            try:
                out += os.read(tm, 4096)
            except OSError:
                pass
        if xm in r:
            try:
                os.read(xm, 4096)
            except OSError:
                pass
        if not sent and b"Channel 0 open" in out:
            if remote_closes:
                os.close(xm)
                xm = os.open("/dev/null", os.O_RDONLY)
            else:
                os.write(tm, keys)
            sent = True
        done, st = os.waitpid(pid, os.WNOHANG)
        if done:
            return os.waitstatus_to_exitcode(st)
    os.kill(pid, 9)
    os.waitpid(pid, 0)
    return "hung"


if os.environ.get("RELAY_INNER") == "1":
    print("interpreter", sys.executable, sys.version.split()[0])
    check("standalone main(): Ctrl-] exits 125 (contract kept)", standalone(b"\x1d") == 125)
    check("standalone main(): input before Ctrl-] still exits 125", standalone(b"id\n\x1d") == 125)
    print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
    sys.exit(0 if all(results) else 1)
else:
    env = dict(os.environ, RELAY_INNER="1")
    inner = subprocess.run(["unshare", "-Urm", "--fork", sys.executable, "-B", __file__, str(CTRL)], env=env,
                           capture_output=True, text=True)
    lines = [l for l in inner.stdout.splitlines() if l.startswith("standalone")]
    for l in lines:
        print(l)
        results.append(l.endswith(" ok"))
    if inner.returncode not in (0, 1) or not lines:
        print(inner.stderr[-2000:])
        results.append(False)
    print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
    sys.exit(0 if all(results) else 1)
