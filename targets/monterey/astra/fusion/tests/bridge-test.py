#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""ttybridge.py, tty-timeline.py and receipt.py against scripted guests.

Claude (Anthropic), R112 candidate, revision 3. A scripted guest stands in
for QEMU: on its stdio (the bridged pty) it shows the GRUB entry, waits for
Enter, prints the credits and a dsh-like prompt and answers one command
like a canonical PTY. When --kernel is used it also writes a syslog-format
kernel log to the FIFO, as QEMU's second serial port would. Variants break
the framing in the ways the review listed; each must be rejected.

Usage: bridge-test.py CANDIDATE_DIR
"""
import json, os, pty, runpy, select, struct, subprocess, sys, tempfile, termios, time
from pathlib import Path

CAND = Path(sys.argv[1]).resolve()
GUEST = r'''
import os, sys, time, tty, shlex, termios
inherited = termios.tcgetattr(0)
tty.setraw(0)
serial = None
if STDIO_TEST:
    # Raw test guests used to hide the bug. Re-enable OPOST over the
    # private slave's actual inherited mappings, as a stdio backend can.
    attrs = termios.tcgetattr(0)
    attrs[1] = inherited[1] | termios.OPOST
    attrs[3] |= termios.ISIG
    termios.tcsetattr(0, termios.TCSANOW, attrs)
    serial = open(os.path.join(os.path.dirname(__file__), "serial.log"), "xb", buffering=0)
K = sys.argv[1] if len(sys.argv) > 1 else None
k = os.open(K + ".out", os.O_WRONLY) if K else None
def w(b):
    if serial is not None: serial.write(b)
    v = memoryview(b)
    while v: v = v[os.write(1, v):]
def kw(b):
    if k is not None: os.write(k, b)
w(b"\x1b[H\x1b[J  XNU Fusion\r\n")
while b"\r" not in os.read(0, 64): pass
w(b"XNU Fusion\r\nTwo kernels. One system.\r\n")
time.sleep(0.05)
kw(b"<6>[    0.000000] Linux version 7.3.5\n")
time.sleep(0.05)
w(b"Preparing FKI...\r\n")
time.sleep(0.05)
kw(b"<6>[    1.376860] fki: xnu: vstart 0xffffff80107243c0\n")
kw(b"<2>[    1.400000] example critical line\n")
time.sleep(0.05)
PRE
w(b"BERINGIA: CPU 0 started (0)\r\nIOKitInitializeTime: IORTC matched; no NVRAM backend, IONVRAM wait skipped\r\n")
w(b"mcache: 1 CPU(s)\r\nifnet_attach: stf0 Proceeding.\r\nIOResources pass: IOBSD present, IOResourceMatched recorded\r\n")
w(b"IOFindBSDRoot: IOResourceMatched IOBSD\r\nStarting Darwin...\r\n")
w(b"Darwin test shell.\r\n" + FIRST)
line = b""
while not line.endswith(b"\n"):
    line += os.read(0, 64)
REPLY
line = b""
while not line.endswith(b"\n"):
    line += os.read(0, 64)
w(b"exit\r\nDP361 session ended status 0\r\n")
if serial is not None and os.read(0, 1) == b"\x1d":
    w(b"stop key received\r\n")
'''
GOOD_REPLY = '''w(line.replace(b"\\n", b"\\r\\n"))
w(("".join(shlex.split(line.decode())[1:]) + "\\r\\n").encode())
w(b"dsh$ ")'''
SPLIT_REPLY = '''data = line.replace(b"\\n", b"\\r\\n") + ("".join(shlex.split(line.decode())[1:]) + "\\r\\n").encode() + b"dsh$ "
for i in range(len(data)):
    w(data[i:i+1]); time.sleep(0.002)'''
VARIANTS = {
    "good": dict(first=b"dsh$ ", reply=GOOD_REPLY),
    "split across reads": dict(first=b"dsh$ ", reply=SPLIT_REPLY),
    "R112 CR CR LF": dict(first=b"dsh$ ", reply=SPLIT_REPLY.replace(r"\r\n", r"\r\r\n")),
    "triple CR": dict(first=b"dsh$ ", reply=GOOD_REPLY.replace(r"\r\n", r"\r\r\r\n")),
    "JUNKdsh$": dict(first=b"JUNKdsh$ ", reply=GOOD_REPLY),
    "duplicate first prompt": dict(first=b"dsh$ dsh$ ", reply=GOOD_REPLY),
    "damaged then whole prompt": dict(first=b"ds\r\ndsh$ ", reply=GOOD_REPLY, pre_ok=True),
    "duplicate return prompt": dict(first=b"dsh$ ", reply=GOOD_REPLY + '\nw(b"dsh$ ")'),
    "echoed command only": dict(first=b"dsh$ ", reply='w(line.replace(b"\\n", b"\\r\\n")); w(b"dsh$ ")'),
}


def run(variant, kernel=True, manual=False, stdio=False):
    v = VARIANTS[variant]
    run_dir = Path(tempfile.mkdtemp(prefix="bridge-"))
    guest = run_dir / "guest.py"
    guest.write_text(GUEST.replace("STDIO_TEST", str(stdio)).replace("PRE", "").replace("FIRST", repr(v["first"])).replace("REPLY", v["reply"]))
    base = str(run_dir / "klog")
    args = ["--probe"] + (["--kernel", base] if kernel else [])
    gargs = [base] if kernel else []
    pid, master = pty.fork()
    if not pid:
        if stdio:
            attrs = termios.tcgetattr(0)
            attrs[1] |= termios.OPOST | termios.ONLCR
            termios.tcsetattr(0, termios.TCSANOW, attrs)
        os.execv(sys.executable, [sys.executable, "-I", str(CAND / "tools/ttybridge.py"), *args, str(run_dir),
                                  "--", sys.executable, "-I", str(guest), *gargs])
    out, entered, exited, typed, first_seen = b"", False, False, False, None
    stopped = False
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        r, _, _ = select.select([master], [], [], 0.05)
        if r:
            try:
                d = os.read(master, 4096)
            except OSError:
                break
            if not d:
                break
            out += d
        if not entered and b"XNU Fusion" in out:
            os.write(master, b"\r")
            entered = True
        if b"dsh$ " in out and first_seen is None:
            first_seen = time.monotonic()
        if first_seen and not typed and b"echo '" not in out and time.monotonic() - first_seen > 1.0:
            os.write(master, b"id\n")   # no probe went out: the owner answers
            typed = True
        if manual and not typed and b"echo '" in out:
            os.write(master, b"l")       # the owner types while the probe runs
            typed = True
        if not exited and out.count(b"dsh$ ") >= 2:
            time.sleep(0.7)
            os.write(master, b"exit\n")
            exited = True
        if stdio and not stopped and b"DP361 session ended status 0" in out:
            os.write(master, b"\x1d")
            stopped = True
        done, st = os.waitpid(pid, os.WNOHANG)
        if done:
            break
    else:
        os.kill(pid, 9)
        os.waitpid(pid, 0)
    probe = json.loads((run_dir / "probe.json").read_text())
    tl = json.loads(subprocess.run([sys.executable, "-I", str(CAND / "tools/tty-timeline.py"), str(run_dir)],
                                   capture_output=True, text=True).stdout)
    return probe, tl, out, run_dir


results = []


def check(name, cond):
    results.append(bool(cond))
    print(f"{name:66} {'ok' if cond else 'FAIL'}", flush=True)


p, tl, out, d = run("good")
sec = tl["seconds_from_enter"]
check("good: probe done, one fresh command", p["state"] == "done" and out.count(p["command"].strip().encode()) == 1)
check("good: timeline valid and rebuilt from the records", tl["valid"] and tl["probe"] == "done")
order = [sec[k] for k in ("Initializing hardware... (kernel stream)", "Preparing FKI...",
                          "Starting XNU... (loader line)", "Starting Darwin...", "first prompt, last byte", "probe command written",
                          "result line and next prompt")]
check("good: events measured in order from the GRUB Enter",
      all(v is not None and v >= 0 for v in order) and order == sorted(order))
check("good: kernel stream shown once each, critical line shown",
      out.count(b"Initializing hardware...") == 1 and out.count(b"Starting XNU...") == 1
      and b"example critical line" in out and b"Linux version" not in out)
check("good: kernel.log written verbatim", (d / "kernel.log").read_bytes().startswith(b"<6>[    0.000000] Linux"))
check("good: both observed intervals and positive IOBSD evidence",
      tl["no_nvram_path_seen"] and tl["iobsd_snapshot_seen"] and sec["IOBSD matched"] is not None and
      tl["observed_intervals_s"]["cpu_to_mcache"] is not None and
      tl["observed_intervals_s"]["network_to_iobsd_match"] is not None and sec["!BSD"] is None)
p, tl, _, _ = run("split across reads")
check("output split across many reads: accepted", p["state"] == "done" and tl["valid"])
p, tl, _, _ = run("R112 CR CR LF")
check("R112 CR CR LF split across reads: accepted", p["state"] == "done" and tl["valid"])
p, tl, screen, serial_dir = run("R112 CR CR LF", stdio=True)
frames = runpy.run_path(str(CAND / "tools/tty-timeline.py"))["records"](serial_dir / "tty.timed")
recorded = b"".join(b for k, _, b in frames if k == "o")
sent_serial = (serial_dir / "serial.log").read_bytes()
print("Private PTY with OPOST: bytes before/after, LF count, extra CR per LF:",
      len(sent_serial), len(recorded), sent_serial.count(b"\n"), recorded == sent_serial.replace(b"\n", b"\r\n"))
check("stdio: timed bytes equal serial bytes with inherited ONLCR", recorded == sent_serial)
check("stdio: strict probe accepted and replayed after OPOST", p["state"] == "done" and tl["valid"])
check("stdio: Ctrl-] after shell exit reaches the peer once",
      b"stop key received" in screen and sum(b.count(b"\x1d") for k, _, b in frames if k == "i") == 1)
for name in ("JUNKdsh$", "duplicate first prompt", "damaged then whole prompt"):
    p, tl, _, _ = run(name)
    check(f"{name}: probe not sent", p["state"].startswith("rejected") and "command_sent_ns" not in p)
for name in ("duplicate return prompt", "echoed command only", "triple CR"):
    p, tl, _, _ = run(name)
    check(f"{name}: rejected", p["state"].startswith("rejected") and not tl["valid"])
p, tl, _, _ = run("good", manual=True)
check("owner input during the probe: rejected", p["state"] == "rejected:owner-input-during-probe")
p, tl, _, _ = run("good", kernel=False)
check("without the kernel stream the probe still needs framing only", p["state"] == "done")
p2, _, _, _ = run("good")
check("random halves differ between runs", p2["result"] != p["result"])

# Timeline: a probe.json that no record supports, and an exit typed as "Enter".
# Mutate a fresh copy of the first good run for each replay.
timeline = runpy.run_path(str(CAND / "tools/tty-timeline.py"))
records = timeline["records"](d / "tty.timed")
j = json.loads((d / "probe.json").read_text())


def replay(rows, **updates):
    raw = b"XFTT1\n" + b"".join(k.encode() + struct.pack("<QI", ns, len(b)) + b for k, ns, b in rows)
    (d / "tty.timed").write_bytes(raw)
    (d / "probe.json").write_text(json.dumps(dict(j, **updates)))
    return timeline["timeline"](d)


check("timeline: unrelated probe.json is contradictory",
      not replay(records, command="echo 'aaaaaa''bbbbbb'\n")["valid"])
check("timeline: stale start rejected", not replay(records, started_ns=j["started_ns"] + 1)["valid"])
check("timeline: invalid command rejected", not replay(records, command="echo a\n")["valid"])
without = [(k,ns,v.replace(b"Starting Darwin...",b"no Darwin marker").replace(
            b"IOFindBSDRoot: IOResourceMatched IOBSD",b"!BSD")) for k,ns,v in records]
fallback = replay(without)
check("timeline: timeout cannot be an IOBSD match, no inferred Darwin marker",
      fallback["seconds_from_enter"]["Starting Darwin..."] is None and
      fallback["observed_intervals_s"]["network_to_iobsd_match"] is None and
      fallback["observed_intervals_s"]["network_to_bsd_timeout"] is not None)
sent = next(r for r in records if r[0] == "p")
others = [r for r in records if r[0] != "p"]
check("timeline: missing probe rejected", not replay(others)["valid"])
for label, index in (("before GRUB", 1), ("after result", len(others) - 1)):
    ns = others[index - 1][1]
    rows = others[:index] + [("p", ns, sent[2])] + others[index:]
    check(f"timeline: command {label} rejected", not replay(rows, command_sent_ns=ns)["valid"])
rows = [r for r in records if r[2] != b"Starting XNU..."]
check("timeline: kernel stream missing XNU start rejected", not replay(rows)["valid"])
rows = [r for r in records if r[2] != b"Initializing hardware..."]
rows.insert(-1, ("d", rows[-1][1], b"Initializing hardware..."))
check("timeline: reversed boot events rejected", not replay(rows)["valid"])
for status, code in ((124 << 8, 124), (15, 143)):
    tl = replay(records[:-1] + [("e", records[-1][1], struct.pack("<i", status))])
    check(f"timeline: waitpid {status} decoded as {code}", tl["qemu_status"] == code and tl["valid"])
check("timeline: empty exit rejected", not replay(records[:-1] + [("e", records[-1][1], b"")])["valid"])
tl = replay([(k, t, b"x" if k == "i" and b == b"\r" else b) for k, t, b in records])
check("timeline: shell exit is never taken as the GRUB Enter",
      not tl["valid"] and all(v is None or v >= 0 for v in tl["seconds_from_enter"].values()))
(d / "tty.timed").write_bytes((d / "tty.timed").read_bytes()[:-5])
tl = json.loads(subprocess.run([sys.executable, "-I", str(CAND / "tools/tty-timeline.py"), str(d)],
                               capture_output=True, text=True).stdout)
check("timeline: truncated record file reported", not tl["valid"] and tl["problems"])

# receipt.py: origins.
R = runpy.run_path(str(CAND / "tools/receipt.py"))
fs = R["first_stop"]
check("receipt: Linux panic in the kernel stream",
      fs("<0>[ 2.0] Kernel panic - not syncing: VFS\n", "")["kernel"]["text"].startswith("Kernel panic"))
check("receipt: PID 1 failure from kmsg",
      fs("<2>[ 3.0] xnufusion: Linux startup failed: X\n", "")["pid1"]["line"] == 1)
check("receipt: fki: XNU panic", "kernel" in fs("<6>[ 9.0] fki: XNU panic at 0x1\n", ""))
check("receipt: user text after the prompt is not a diagnosis",
      fs("", "Darwin test shell.\r\ndsh$ echo 'panic('\r\npanic(\r\n!BSD\r\n") == {})
check("receipt: XNU console panic before the prompt", "xnu-console" in fs("", "panic(cpu 0 caller ...\r\n"))
print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
sys.exit(0 if all(results) else 1)
