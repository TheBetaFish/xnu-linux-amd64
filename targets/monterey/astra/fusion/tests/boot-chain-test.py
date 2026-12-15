#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Real execution path of the owner init and controller, from launch().

Claude (Anthropic), R112 candidate, revision 3. Every scenario builds a probe
package the way the stage does (r112_profile.stamp_controller, stamp_init),
writes it into a private root, reads it back from there and runs the real
boot/init launch() in a user and mount namespace chrooted to that root.
launch() runs prepare_terminal(), run(), params(), md0_deferred_begin(),
submit(), supervise(), report() and md0_finish() unchanged.

GPT-6 (OpenAI Codex), 2026-12-14. Astra platform stamp and Diagnostics checks.
Test doubles, only at the system boundaries:
  * power(action)      log the requested action, never call a power utility
  * /sbin/insmod       a program that parses its argv as module parameters
  * state parameter    os.open/os.write on that one path go to a fake loader
                       with xnu_machine.c state_set() semantics (start is
                       synchronous; stop <grant> answers 0 for the same grant
                       when submitted, draining or stopped). Requests travel
                       over a SOCK_SEQPACKET socketpair (SCM_RIGHTS), no
                       filesystem socket
  * /dev/xnu-chan0     a socketpair end reported as a character device
  * md0.so             ctypes.CDLL: a reader process ended by the loader
  * os.uname()         the release string
  * /dev/kmsg          a FIFO read by the driver
  * the user terminal  a real pseudo terminal, opened at 9600 baud
ARGS is never supplied by the test. In the probe package the pins of md0.so,
rootd and root.hfs are replaced by the doubles' digests (the only change
before stamping).

With --package RUNTIME_CPIO_GZ STAGED_INIT the controller, platform and relay come from
a packed runtime archive, validated first (newc format, bounds, trailer,
exactly one regular non-empty member each, no duplicates, one development
profile, pins for init -> platform.py and init -> terminal.py -> console.py, unchanged
bytes against the candidate sources). An invalid archive fails before any
simulation. The package validator's own negative cases always run.

Usage: boot-chain-test.py CANDIDATE_DIR [--package RUNTIME_CPIO_GZ STAGED_INIT]
Needs: unshare -U -m (user and mount namespaces). The interpreter running
this file, its prefix and /usr are bind-mounted into the private root.
"""
import array, ctypes, errno, gzip, hashlib, json, os, pty, re, select, signal, socket, stat, struct
import subprocess, sys, tempfile, termios, threading, time
from pathlib import Path

RELEASE = "7.3.5-lqx2-xnufusion-astra1"   # Astra 1 image (boot/init LINUX_RELEASE)
GRANT = b"00000000000000a1"
OTHER = b"00000000000000b2"
PACKAGE = None
PLAT_PATH = "opt/xnulinux/platform.py"
TERM_PATH, CONS_PATH = "opt/xnulinux/terminal.py", "opt/xnulinux/console.py"


def sha(b):
    return hashlib.sha256(b).hexdigest()


def note(build_id_hex):
    desc = bytes.fromhex(build_id_hex)
    return struct.pack("<III", 4, len(desc), 3) + b"GNU\0" + desc


# ------------------------------------------------------- package validation --

class PackageError(Exception):
    pass


def newc_members(data):
    """Every member of a newc archive, strictly: magic, hex fields, bounds,
    alignment, a final TRAILER!!! and only zero padding after it."""
    at, members = 0, []
    while True:
        if at + 110 > len(data):
            raise PackageError("truncated header")
        h = data[at:at + 110]
        if h[:6] != b"070701":
            raise PackageError("not a newc header")
        try:
            f = [int(h[6 + 8 * i:14 + 8 * i], 16) for i in range(13)]
        except ValueError:
            raise PackageError("bad header field")
        mode, size, namesize = f[1], f[6], f[11]
        if namesize < 2 or at + 110 + namesize > len(data) or data[at + 110 + namesize - 1] != 0:
            raise PackageError("bad name")
        name = data[at + 110:at + 109 + namesize].decode()
        body = (at + 110 + namesize + 3) & ~3
        end = body + size
        if end > len(data):
            raise PackageError("truncated body of " + name)
        if name == "TRAILER!!!":
            if data[(end + 3) & ~3:].strip(b"\0"):
                raise PackageError("data after the trailer")
            return members
        members.append((name, mode, data[body:end]))
        at = (end + 3) & ~3


def validate_package(raw_gz, init, cand):
    """The three runtime members and the staged init, against independent
    expectations from the candidate sources. Returns the four byte strings."""
    try:
        data = gzip.decompress(raw_gz)
    except (OSError, EOFError) as exc:
        raise PackageError("not gzip: " + str(exc))
    members = newc_members(data)
    names = [m[0] for m in members]
    if len(names) != len(set(names)):
        raise PackageError("duplicate member")
    found = {}
    for want in (TERM_PATH, CONS_PATH, PLAT_PATH):
        rows = [m for m in members if m[0] == want]
        if len(rows) != 1:
            raise PackageError("missing member " + want)
        name, mode, body = rows[0]
        if not stat.S_ISREG(mode) or not body:
            raise PackageError(want + " is not a non-empty regular file")
        found[want] = body
    term, cons, plat = found[TERM_PATH], found[CONS_PATH], found[PLAT_PATH]
    if plat != (cand / "controller/platform.py").read_bytes():
        raise PackageError("platform.py differs from the candidate")
    profiles = re.findall(rb'^PROFILE = (.*)$', term, re.M)
    if profiles != [b'"development"']:
        raise PackageError("profile is not exactly one development stamp: %r" % profiles)
    src_term = (cand / "controller/terminal.py").read_bytes()
    source_term = term.replace(b'PROFILE = "development"\n', b"PROFILE = None\n", 1)
    display_pins = re.findall(rb'^RECOVERY_READER_SHA256 = (.*)$', term, re.M)
    if len(display_pins) != 1:
        raise PackageError("terminal.py needs exactly one Recovery reader selection")
    display_rows = [m for m in members if m[0] == "opt/xnulinux/xnu-display-fb"]
    display = None
    if display_pins != [b"None"]:
        if not re.fullmatch(rb'"[0-9a-f]{64}"', display_pins[0]) or len(display_rows) != 1:
            raise PackageError("Recovery reader pin or packed member missing")
        _, display_mode, display = display_rows[0]
        if (not stat.S_ISREG(display_mode) or not display_mode & 0o100 or display_mode & 0o022 or
                not display or display_pins[0] != f'"{sha(display)}"'.encode()):
            raise PackageError("Recovery reader mode or hash mismatch")
        source_term = source_term.replace(b"RECOVERY_READER_SHA256 = " + display_pins[0],
                                          b"RECOVERY_READER_SHA256 = None", 1)
    elif display_rows:
        raise PackageError("unselected Recovery reader in runtime")
    if source_term != src_term:
        raise PackageError("terminal.py differs from the candidate beyond its profile and reader stamps")
    if cons != (cand / "controller/console.py").read_bytes():
        raise PackageError("console.py differs from the candidate")
    if term.count(f'"console.py": "{sha(cons)}",'.encode()) != 1:
        raise PackageError("terminal.py does not pin the packed console.py")
    pins = re.findall(rb'^TERMINAL_SHA256=(.*)$', init, re.M)
    if pins != [f'"{sha(term)}"'.encode()]:
        raise PackageError("init does not pin the packed terminal.py")
    plat_pins = re.findall(rb'^PLATFORM_SHA256=(.*)$', init, re.M)
    if plat_pins != [f'"{sha(plat)}"'.encode()]:
        raise PackageError("init does not pin the packed platform.py")
    # Claude, Astra 1 rev3: one stamp of the modes the medium carries.
    allowed = re.findall(rb'^ALLOWED_MODES=(.*)$', init, re.M)
    if len(allowed) != 1 or allowed[0] not in (b"('diagnostics',)", b"('recovery', 'development', 'diagnostics')"):
        raise PackageError("init does not carry exactly one known mode selection: %r" % allowed)
    if (display is not None) != (allowed == [b"('recovery', 'development', 'diagnostics')"]):
        raise PackageError("Recovery mode and verified display reader must be selected together")
    source = init.replace(b"TERMINAL_SHA256=" + pins[0], b"TERMINAL_SHA256=None", 1)
    source = source.replace(b"PLATFORM_SHA256=" + plat_pins[0], b"PLATFORM_SHA256=None", 1)
    source = source.replace(b"ALLOWED_MODES=" + allowed[0], b"ALLOWED_MODES=None", 1)
    if source != (cand / "boot/init").read_bytes():
        raise PackageError("init differs from the candidate beyond its pins")
    return {"terminal.py": term, "console.py": cons, "platform.py": plat, "init": init,
            "xnu-display-fb": display}


def newc(entries):
    out = bytearray()
    for i, (name, mode, body) in enumerate(entries + [("TRAILER!!!", 0, b"")]):
        n = name.encode() + b"\0"
        f = [i + 1, mode, 0, 0, 1, 0, len(body), 0, 0, 0, 0, len(n), 0]
        out += b"070701" + b"".join(b"%08x" % v for v in f) + n
        out += b"\0" * ((-len(out)) % 4) + body + b"\0" * ((-len(body)) % 4)
    return bytes(out) + b"\0" * ((-len(out)) % 512)


def package_negatives(cand):
    """The validator must refuse each of these before any simulation."""
    sys.path.insert(0, str(cand / "recipes"))
    import r112_profile
    cons = (cand / "controller/console.py").read_bytes()
    term = r112_profile.stamp_controller((cand / "controller/terminal.py").read_bytes(), "development", sha(cons))
    init = r112_profile.stamp_init((cand / "boot/init").read_bytes(), term)
    plat = (cand / "controller/platform.py").read_bytes()
    init = init.replace(b"ALLOWED_MODES=None\n", b"ALLOWED_MODES=('diagnostics',)\n", 1)
    unstamped = init
    init = init.replace(b"PLATFORM_SHA256=None\n", f'PLATFORM_SHA256="{sha(plat)}"\n'.encode(), 1)
    good = [(TERM_PATH, 0o100500, term), (CONS_PATH, 0o100500, cons), (PLAT_PATH, 0o100400, plat)]
    display = b"explicit reader double for archive validation\n"
    display_term = term.replace(b"RECOVERY_READER_SHA256 = None\n",
                                f'RECOVERY_READER_SHA256 = "{sha(display)}"\n'.encode())
    display_init = init.replace(sha(term).encode(), sha(display_term).encode()).replace(
        b"ALLOWED_MODES=('diagnostics',)\n", b"ALLOWED_MODES=('recovery', 'development', 'diagnostics')\n")
    display_good = [(TERM_PATH, 0o100500, display_term), *good[1:],
                    ("opt/xnulinux/xnu-display-fb", 0o100500, display)]
    changed = plat + b"\n# changed\n"
    alternate = init.replace(sha(plat).encode(), sha(changed).encode())
    cases = {
        "valid archive accepted": (newc(good), init, True),
        "trailer only, zero pin": (newc([]), init.replace(sha(term).encode(), b"0" * 64), False),
        "console omitted": (newc([good[0], good[2]]), init, False),
        "duplicate console": (newc(good + [good[1]]), init, False),
        "platform omitted": (newc(good[:2]), init, False),
        "duplicate platform": (newc(good + [good[2]]), init, False),
        "empty platform": (newc(good[:2] + [(PLAT_PATH, 0o100400, b"")]), init, False),
        "platform is not regular": (newc(good[:2] + [(PLAT_PATH, 0o120777, plat)]), init, False),
        "unstamped platform pin": (newc(good), unstamped, False),
        "missing platform and absent pin": (newc(good[:2]), unstamped, False),
        "wrong platform pin": (newc(good), alternate, False),
        "changed platform and matching new pin": (newc(good[:2] + [(PLAT_PATH, 0o100400, changed)]),
                                                   alternate, False),
        "truncated archive": (newc(good)[:300], init, False),
        "wrong console pin": (newc([good[0], (CONS_PATH, 0o100500, cons + b"#"), good[2]]), init, False),
        "mixed profile": (newc([(TERM_PATH, 0o100500, term.replace(b'PROFILE = "development"\n',
                                b'PROFILE = "development"\nPROFILE = "production"\n')), *good[1:]]), init, False),
        "member not a regular file": (newc([(TERM_PATH, 0o120777, term), *good[1:]]), init, False),
        "init pins another terminal.py": (newc(good), init.replace(sha(term).encode(), sha(b"x").encode()), False),
        "Recovery and Diagnostics with reader selection accepted": (newc(display_good), display_init, True),
        "Recovery without display reader refused": (newc(good), init.replace(
            b"ALLOWED_MODES=('diagnostics',)\n", b"ALLOWED_MODES=('recovery', 'development', 'diagnostics')\n"), False),
        "Recovery reader missing": (newc(display_good[:-1]), display_init, False),
        "Recovery reader not executable": (newc(display_good[:-1] + [
            ("opt/xnulinux/xnu-display-fb", 0o100400, display)]), display_init, False),
        "Recovery reader altered": (newc(display_good[:-1] + [
            ("opt/xnulinux/xnu-display-fb", 0o100500, display + b"x")]), display_init, False),
        "display reader in Diagnostics refused": (newc(display_good), display_init.replace(
            b"ALLOWED_MODES=('recovery', 'development', 'diagnostics')\n", b"ALLOWED_MODES=('diagnostics',)\n"), False),
        "unstamped mode selection": (newc(good), init.replace(
            b"ALLOWED_MODES=('diagnostics',)\n", b"ALLOWED_MODES=None\n"), False),
        "development mode stamped into a public medium": (newc(good), init.replace(
            b"ALLOWED_MODES=('diagnostics',)\n", b"ALLOWED_MODES=('development', 'diagnostics')\n"), False),
        "two mode stamps": (newc(good), init.replace(
            b"ALLOWED_MODES=('diagnostics',)\n", b"ALLOWED_MODES=('diagnostics',)\nALLOWED_MODES=('recovery', 'development', 'diagnostics')\n"), False),
    }
    rows = []
    for name, (arc, ini, accept) in cases.items():
        try:
            validate_package(gzip.compress(arc), ini, cand)
            ok = accept
        except PackageError:
            ok = not accept
        rows.append((name, ok))
    return rows


# ---------------------------------------------------------------- the root --

def build_root(cand, root, scen):
    sys.path.insert(0, str(cand / "recipes"))
    import r112_profile
    doubles = {"md0.so": b"md0 double\n", "rootd": b"rootd double\n", "root.hfs": b"root double\n"}
    term = (PACKAGE or {}).get("terminal.py") or (cand / "controller/terminal.py").read_bytes()
    console = (PACKAGE or {}).get("console.py") or (cand / "controller/console.py").read_bytes()
    # A separate copy for the test substitutions; the validated bytes stay.
    term = term.replace(b'PROFILE = "development"\n', b"PROFILE = None\n", 1)
    for name, data in doubles.items():
        old = [l for l in term.decode().splitlines() if l.strip().startswith(f'"{name}":')]
        assert len(old) == 1, name
        term = term.replace(old[0].encode(), f'    "{name}": "{sha(data)}",'.encode())
    display = b"display reader double\n"
    term = re.sub(rb'RECOVERY_READER_SHA256 = (?:None|"[0-9a-f]{64}")\n',
                  f'RECOVERY_READER_SHA256 = "{sha(display)}"\n'.encode(), term, count=1)
    if scen.get("display_unpinned"):
        term = term.replace(f'RECOVERY_READER_SHA256 = "{sha(display)}"\n'.encode(),
                            b"RECOVERY_READER_SHA256 = None\n")
    term = r112_profile.stamp_controller(term, "development", sha(console))
    if scen.get("profile") == "production":
        term = term.replace(b'PROFILE = "development"\n', b'PROFILE = "production"\n')
    init_src = (PACKAGE or {}).get("init") or (cand / "boot/init").read_bytes()
    init_src = re.sub(rb'TERMINAL_SHA256="[0-9a-f]{64}"\n', b"TERMINAL_SHA256=None\n", init_src, count=1)
    init = r112_profile.stamp_init(init_src, term)
    # Preserve the packed platform bytes and their pin when testing an archive.
    plat = PACKAGE["platform.py"] if PACKAGE is not None else (cand / "controller/platform.py").read_bytes()
    init = re.sub(rb'PLATFORM_SHA256=None\n', f'PLATFORM_SHA256="{sha(plat)}"\n'.encode(), init, count=1)
    # The fixture carries every mode unless the scenario names the medium's selection.
    modes = scen.get("allowed", ("development", "recovery", "diagnostics"))
    init = re.sub(rb'ALLOWED_MODES=.*\n', f"ALLOWED_MODES={modes!r}\n".encode(), init, count=1)
    if scen.get("tamper_terminal"):
        term += b"\n# tampered\n"
    if scen.get("unstamped_init"):
        init = (cand / "boot/init").read_bytes()
    for d in ("opt/xnulinux", "lib/firmware/xnu", "sys/kernel", "sys/module/fki", "sys/class/tty/tty0",
              "sys/devices/system/clocksource/clocksource0", "proc", "dev", "sbin", "tmp", "etc"):
        (root / d).mkdir(parents=True, exist_ok=True)
    os.chmod(root / "tmp", 0o1777)
    bundle = root / "opt/xnulinux"
    (bundle / "terminal.py").write_bytes(term)
    (bundle / "console.py").write_bytes(console)
    (bundle / "platform.py").write_bytes(plat)
    for name, data in doubles.items():
        (bundle / name).write_bytes(data)
    (bundle / "rootd").chmod(0o500)
    (bundle / "xnu-display-fb").write_bytes(display)
    (bundle / "xnu-display-fb").chmod(0o500)
    if scen.get("no_test_root"):
        (bundle / "root.hfs").unlink()
    (root / "proc/self").mkdir()
    (root / "proc/self/mountinfo").touch()
    (root / "init").write_bytes(init)
    firmware, module = b"firmware double\n", b"xnu.ko double\n"
    (root / "lib/firmware/xnu/kernel-x86_64.macho").write_bytes(firmware)
    (root / "xnu.ko").write_bytes(module)
    linux_id, loader_id = "11" * 20, "22" * 20
    ids = [linux_id if not scen.get("bad_identity") else "33" * 20, loader_id, sha(firmware), sha(module)]
    (root / "owner.ids").write_text("\n".join(ids) + "\n")
    (root / "sys/kernel/notes").write_bytes(note(linux_id))
    (root / "sys/class/tty/tty0/active").write_text("tty1\n")
    (root / "sys/devices/system/clocksource/clocksource0/current_clocksource").write_text("tsc\n")
    (root / "proc/cmdline").write_text(scen.get("cmdline", "console=ttyS1,115200n8 xnufusion.tty=ttyS0 xnufusion.mode=development rdinit=/init") + "\n")
    insmod = root / "sbin/insmod"
    insmod.write_text("#!" + sys.executable + "\n" + INSMOD.replace("@LOADER@", loader_id).replace("@RAM@", scen.get("ram_mb", "256")))
    insmod.chmod(0o755)
    os.mkfifo(root / "dev/kmsg")
    for n in ("dev/ttyS0", "dev/null"):
        (root / n).touch()
    for p in (root, bundle):
        os.chmod(p, 0o755)
    return ((bundle / "terminal.py").read_bytes() == term and (root / "init").read_bytes() == init
            and (bundle / "platform.py").read_bytes() == plat and (bundle / "console.py").read_bytes() == console)


INSMOD = r'''import os, sys, struct
from pathlib import Path
P = Path("/sys/module/xnu")
with Path("/tmp/insmod.log").open("a") as f:
    f.write(repr(sys.argv[1:]) + "\n")
if P.exists():
    sys.exit("insmod: module already loaded")
allowed = {"autostart", "linux_cpu", "ram_mb", "hostdisk_rw", "bootargs"}
values = dict(image="xnu/kernel-x86_64.macho", bootargs="", autostart="1", state="stopped",
              linux_cpu="0", ram_mb="256", hostdisk_rw="0")
assert sys.argv[1] == "/xnu.ko"
for arg in sys.argv[2:]:
    key, eq, value = arg.partition("=")
    if not eq or key not in allowed:
        sys.exit("insmod: unknown parameter " + repr(arg))
    values[key] = value
values["ram_mb"] = "@RAM@" if values["ram_mb"] == "256" else values["ram_mb"]
(P / "parameters").mkdir(parents=True)
(P / "notes").mkdir()
desc = bytes.fromhex("@LOADER@")
(P / "notes/.note.gnu.build-id").write_bytes(struct.pack("<III", 4, len(desc), 3) + b"GNU\0" + desc)
for k, v in values.items():
    (P / "parameters" / k).write_text(v + "\n")
'''


# ------------------------------------------------------------ fake loader --

class Loader:
    """state_set()/state_get() of xnu_machine.c with a scripted XNU."""

    def __init__(self, root, chan, scen, events, slave_path):
        self.root, self.chan, self.scen, self.events = root, chan, scen, events
        self.slave_path = slave_path
        self.state_file = root / "sys/module/xnu/parameters/state"
        self.lock = threading.Lock()
        self.phase = "stopped"
        self.ended = threading.Event()
        self.cancelled = False
        self.stops = []

    def publish(self, phase, grant=GRANT):
        self.phase = phase
        text = "stopped\n" if phase == "stopped" else (phase + "\n" if phase == "bogus" else f"{phase} {grant.decode()}\n")
        tmp = self.state_file.with_suffix(".new")
        tmp.write_text(text)
        os.replace(tmp, self.state_file)
        self.events.append(("state", text.strip()))

    def close_chan(self):
        try:
            self.chan.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass

    def terminal_at_start(self):
        fd = os.open(self.slave_path, os.O_RDONLY | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            a = termios.tcgetattr(fd)
        finally:
            os.close(fd)
        return dict(raw=not (a[1] & termios.OPOST) and not (a[3] & (termios.ICANON | termios.ECHO)),
                    speed=(a[4], a[5]), cs8=(a[2] & termios.CSIZE) == termios.CS8 and not (a[2] & termios.PARENB))

    def start(self):
        s = self.scen
        with self.lock:
            if self.phase not in ("stopped", "bogus"):
                return -errno.EBUSY
        self.events.append(("start", self.terminal_at_start()))
        if s.get("start_fails"):
            (self.root / "tmp/run-ended").touch()
            return -errno.EIO
        if s.get("bogus_state"):
            with self.lock:
                self.publish("bogus")
        time.sleep(s.get("publish_delay", 0))
        with self.lock:
            self.publish("submitted")
        threading.Thread(target=self.xnu, daemon=True).start()
        self.ended.wait()
        with self.lock:
            # RPC retires first (the md0 reader ends), then chan0 closes,
            # then the state returns to stopped and the submitter wakes.
            (self.root / "tmp/run-ended").touch()
            self.close_chan()
            self.publish("stopped")
        return -errno.ECANCELED if self.cancelled else 0

    def stop(self, grant):
        with self.lock:
            self.events.append(("stop", grant))
            self.stops.append(grant)
            if self.scen.get("revoke_before_write") and self.phase == "submitted":
                self.publish("draining")       # someone else, just before ours
                self.cancelled = True
            if self.scen.get("stop_errno"):
                return -self.scen["stop_errno"]
            if grant != GRANT:
                return -errno.ESTALE
            if self.phase in ("stopped", "draining"):
                if self.cancelled:
                    threading.Timer(0.05, self.ended.set).start()
                return 0
            self.publish("draining")
            self.cancelled = True
        self.ended.set()
        return 0

    def send(self, data):
        """Write to chan0 without blocking past the end of the run."""
        view = memoryview(data)
        while view and not self.ended.is_set():
            try:
                view = view[self.chan.send(view):]
            except BlockingIOError:
                select.select([], [self.chan], [], 0.05)

    def xnu(self):
        s, c = self.scen, self.chan
        c.setblocking(False)
        try:
            time.sleep(s.get("boot_delay", 0.3))
            self.send(b"Darwin test shell.\r\ndsh$ ")
            if s.get("reader_dies"):
                (self.root / "tmp/reader-dies").touch()
            if s.get("flood"):
                self.send(b"x" * 4096 + b"\r\n" + b"y" * s["flood"])
            if s.get("chan_closes_early"):
                time.sleep(0.2)
                self.close_chan()
                time.sleep(s["chan_closes_early"])
                self.ended.set()
                return
            if s.get("external_stop"):
                time.sleep(0.3)
                with self.lock:
                    self.publish("draining")
                    self.cancelled = True
                self.send(b"\r\n[provider revoked]\r\n")
                time.sleep(s.get("external_hold", 0.0))
                self.ended.set()
                return
            if s.get("generation_change"):
                time.sleep(0.3)
                with self.lock:
                    self.publish("submitted", OTHER)
                time.sleep(0.5)
                self.ended.set()
                return
            buf = b""
            while not self.ended.is_set():
                r, _, _ = select.select([c], [], [], 0.05)
                if not r:
                    if s.get("natural_after") and time.monotonic() > s["natural_after"]:
                        break
                    continue
                try:
                    d = c.recv(4096)
                except BlockingIOError:
                    continue
                if not d:
                    break
                buf += d
                self.events.append(("xnu-input", d))
                if not s.get("flood"):
                    self.send(d.replace(b"\n", b"\r\n"))
                if b"exit\n" in buf:
                    self.send(b"DP361 session ended status 0\r\n")
                    if s.get("ending_hold") is not None:
                        with self.lock:
                            self.publish("stopped")     # just before the submitter wakes
                        time.sleep(s["ending_hold"])
                    break
        except OSError:
            pass
        if not self.ended.is_set():
            self.ended.set()


def serve_requests(ctl, loader_box):
    """One request per received descriptor (SCM_RIGHTS)."""
    while True:
        try:
            msg, fds, _, _ = socket.recv_fds(ctl, 256, 1)
        except OSError:
            return
        if not fds:
            return
        conn = socket.socket(fileno=fds[0])

        def handle(conn=conn, msg=msg):
            loader = loader_box["loader"]
            if msg == b"start\n":
                rc = loader.start()
            elif msg.startswith(b"stop "):
                rc = loader.stop(msg[5:].strip())
            else:
                rc = -errno.EINVAL
            try:
                conn.send(struct.pack("<i", rc))
            finally:
                conn.close()
        threading.Thread(target=handle, daemon=True).start()


# ---------------------------------------------------------- shims (child) --

def install_shims(chan_fd, ctl, scen):
    real_open, real_write, real_close, real_fstat = os.open, os.write, os.close, os.fstat
    state_fds, chan_fds, vt_fds = set(), set(), set()
    STATE = "/sys/module/xnu/parameters/state"

    def open_(path, flags, mode=0o777, *, dir_fd=None):
        p = os.fspath(path)
        if p == "/dev/xnu-chan0":
            fd = os.dup(chan_fd)
            os.set_blocking(fd, False)
            chan_fds.add(fd)
            return fd
        if p == "/dev/tty0":
            fd = real_open("/dev/null", os.O_RDWR | os.O_CLOEXEC)
            vt_fds.add(fd)
            return fd
        if p == STATE and flags & (os.O_WRONLY | os.O_RDWR):
            fd = real_open("/dev/null", os.O_WRONLY | os.O_CLOEXEC)
            state_fds.add(fd)
            return fd
        return real_open(path, flags, mode, dir_fd=dir_fd)

    def write_(fd, data):
        if fd in state_fds:
            a, b = socket.socketpair()
            socket.send_fds(ctl, [bytes(data)], [b.fileno()])
            b.close()
            rc = struct.unpack("<i", a.recv(4))[0]
            a.close()
            if rc < 0:
                raise OSError(-rc, os.strerror(-rc))
            if scen.get("short_stop") and bytes(data).startswith(b"stop "):
                return len(data) - 1
            return len(data)
        return real_write(fd, data)

    def close_(fd):
        state_fds.discard(fd)
        chan_fds.discard(fd)
        vt_fds.discard(fd)
        return real_close(fd)

    def fstat_(fd):
        st = real_fstat(fd)
        if fd in chan_fds or fd in vt_fds:
            return os.stat_result((stat.S_IFCHR | 0o600,) + tuple(st)[1:])
        return st

    os.open, os.write, os.close, os.fstat = open_, write_, close_, fstat_
    real_uname = os.uname
    os.uname = lambda: os.uname_result(real_uname()[:2] + (RELEASE,) + real_uname()[3:])
    calls = {"watch": 0}

    class Lib:
        class f:
            def __init__(self, fn):
                self.fn, self.argtypes = fn, None

            def __call__(self, *a):
                return self.fn(*a)

        def __init__(self, path):
            self.md0_deferred_begin = self.f(self.begin)
            self.md0_alive = self.f(lambda s: 0 if os.waitid(os.P_PID, s.pid, os.WEXITED | os.WNOHANG | os.WNOWAIT) is None else -1)
            self.md0_watch = self.f(self.watch)
            self.md0_finish = self.f(self.finish)

        def begin(self, session, rootd, mode, root, pin, flags, args, budget):
            if scen.get("recovery_fixture"):
                assert (root, pin) == (b"/fixture/BaseSystem.dmg", b"/fixture/21G83.map")
                assert rootd == b"/opt/xnulinux/xnu-display-fb"
            else:
                assert rootd == b"/opt/xnulinux/rootd"
            assert flags == 0
            with open("/tmp/md0.log", "a") as f:
                f.write(repr((mode, args, budget)) + "\n")
            if scen.get("reader_ready_error"):
                # Boundary double for md0_begin's documented failure cleanup:
                # no live child remains and Session is zeroed before return.
                session.pid = session.pidfd = 0
                return -errno.ETIMEDOUT
            pid = os.fork()
            if not pid:
                while not (Path("/tmp/run-ended").exists() or Path("/tmp/reader-dies").exists()):
                    time.sleep(0.01)
                os._exit(scen.get("reader_status", 0))
            if scen.get("recovery_fixture"):
                # This chroot has no procfs. Model the ready child's open file
                # with a hard link. The separate descriptor test uses procfs.
                directory = Path(f"/proc/{pid}/fd")
                directory.mkdir(parents=True, exist_ok=True)
                os.link(root, directory / "4")
            session.pid = pid
            session.pidfd = os.pidfd_open(pid)
            return 0

        def watch(self, session, pfd, ms):
            calls["watch"] += 1
            if scen.get("eintr") and calls["watch"] <= 3:
                return -errno.EINTR
            if scen.get("watch_fails") and calls["watch"] > 2:
                return -errno.EIO
            r, _, _ = select.select([session.pidfd, pfd], [], [], ms / 1000)
            return (1 if session.pidfd in r else 0) | (2 if pfd in r else 0)

        def finish(self, session, ms, status):
            end = time.monotonic() + ms / 1000
            while time.monotonic() < end:
                pid, st = os.waitpid(session.pid, os.WNOHANG)
                if pid:
                    status._obj.value = os.waitstatus_to_exitcode(st)
                    os.close(session.pidfd)
                    session.pid = session.pidfd = 0  # real md0_finish clears it
                    return 0
                time.sleep(0.01)
            return -errno.ETIMEDOUT

    class Ioctls:
        def __init__(self):
            self.ioctl = Lib.f(self.call)

        def call(self, fd, request, arg):
            assert fd in vt_fds
            if request == 0x4B3B:
                arg._obj.value = 0
                return 0
            if request == 0x4B3A:
                assert (arg.value or 0) == 0
                with open("/tmp/vt-restored", "a") as f:
                    f.write("KD_TEXT after reader join\n")
                return 0
            raise AssertionError("unexpected VT ioctl")

    ctypes.CDLL = lambda path, **kwargs: Ioctls() if path is None else Lib(path)


# ---------------------------------------------------------------- scenario --

def bind_runtime(root):
    """/usr, /etc, the multiarch libraries and this interpreter's prefix."""
    paths = {"/usr", "/etc", os.path.dirname(os.path.realpath(sys.executable)),
             os.path.realpath(sys.base_prefix)}
    if os.path.isdir("/usr/lib/x86_64-linux-gnu"):
        os.makedirs(root / "lib/x86_64-linux-gnu", exist_ok=True)
        subprocess.run(["mount", "--rbind", "/usr/lib/x86_64-linux-gnu", str(root / "lib/x86_64-linux-gnu")], check=True)
    for p in sorted(paths, key=len):
        if any(p != q and p.startswith(q + "/") for q in paths):
            continue
        dst = root / p.lstrip("/")
        dst.mkdir(parents=True, exist_ok=True)
        subprocess.run(["mount", "--rbind", p, str(dst)], check=True)
    for link, target in (("lib64", "usr/lib64"), ("bin", "usr/bin")):
        if not (root / link).exists():
            os.symlink(target, root / link)


def run_scenario(cand, scen):
    root = Path(tempfile.mkdtemp(prefix="chain-"))
    re_read = build_root(cand, root, scen)
    bind_runtime(root)
    master, slave = pty.openpty()
    slave_path = os.ttyname(slave)
    a = termios.tcgetattr(slave)
    a[4] = a[5] = termios.B9600          # Linux opens a serial port at 9600
    termios.tcsetattr(slave, termios.TCSANOW, a)
    subprocess.run(["mount", "--bind", slave_path, str(root / "dev/ttyS0")], check=True)
    subprocess.run(["mount", "--bind", "/dev/null", str(root / "dev/null")], check=True)
    os.close(slave)
    chan_ctl, chan_krn = socket.socketpair()
    ctl_parent, ctl_child = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    events = []
    kmsg = os.open(root / "dev/kmsg", os.O_RDONLY | os.O_NONBLOCK)
    if scen.get("natural_after"):
        scen["natural_after"] += time.monotonic()
    box = {"loader": Loader(root, chan_krn, scen, events, slave_path)}

    controller = os.fork()
    if not controller:
        ctl_parent.close()
        chan_krn.close()
        os.close(master)
        os.chroot(root)
        os.chdir("/")
        install_shims(chan_ctl.fileno(), ctl_child, scen)
        scope = {"__name__": "init_under_test"}
        exec(compile(Path("/init").read_bytes(), "init", "exec"), scope)
        scope["power"] = lambda action: scope["kernel_log"](5, "test power request " + action)
        if scen.get("recovery_fixture"):
            # Media verification is tested separately. Run the real stamped
            # launch, start_session and run path with no development root.
            def checked_exec(code, ns):
                exec(code, ns)
                if ns.get("__name__") == "xnufusion_platform":
                    def checked_medium(progress):
                        Path("/fixture").mkdir(exist_ok=True)
                        Path("/fixture/BaseSystem.dmg").touch()
                        return dict(disk="test", partition="test1", seconds={},
                                    fd=os.open("/fixture/BaseSystem.dmg", os.O_RDONLY),
                                    dmg="/fixture/BaseSystem.dmg", map="/fixture/21G83.map",
                                    unchanged=lambda: not scen.get("removed"))
                    ns["recovery_media"] = checked_medium
            scope["exec"] = checked_exec
        main_child = os.fork()      # as init's main(): launch() in a child
        if not main_child:
            try:
                ok = scope["launch"]()
            except BaseException as exc:
                scope["kernel_log"](2, "Fusion session failed: " + repr(exc))
                try:
                    print("Fusion session failed", repr(exc), file=sys.stderr, flush=True)
                except BaseException:
                    pass
                os._exit(1)
            os._exit(0 if ok else 1)
        os._exit(os.waitstatus_to_exitcode(os.waitpid(main_child, 0)[1]))
    chan_ctl.close()
    ctl_child.close()
    threading.Thread(target=serve_requests, args=(ctl_parent, box), daemon=True).start()

    out, pos, stalled_until = b"", 0, 0
    kbuf = b""
    plan = list(scen.get("input", []))
    deadline = time.monotonic() + scen.get("limit", 15)
    status = None
    while time.monotonic() < deadline:
        reading = [kmsg] + ([master] if master >= 0 and time.monotonic() >= stalled_until else [])
        r, _, _ = select.select(reading, [], [], 0.02)
        if kmsg in r:
            try:
                kbuf += os.read(kmsg, 4096)
            except BlockingIOError:
                pass
            *lines, kbuf = kbuf.split(b"\n")
            events += [("kmsg", l.decode()) for l in lines]
        if master in r:
            try:
                data = os.read(master, 4096)
            except OSError:
                data = b""
            out += data
        if plan and plan[0][0].encode() in out[pos:]:
            trigger, payload = plan.pop(0)
            pos = out.index(trigger.encode(), pos) + len(trigger)
            if payload == "SIGTERM":
                subprocess.run(["pkill", "-TERM", "-P", str(controller)], check=False)
            elif payload == "HANGUP":
                os.close(master)
                master = -1
            elif payload.startswith("STALL "):
                stalled_until = time.monotonic() + float(payload.split()[1])
                os.write(master, payload.split(" ", 2)[2].encode())
            elif payload:
                os.write(master, payload.encode())
            events.append(("typed", payload))
        pid, st = os.waitpid(controller, os.WNOHANG)
        if pid:
            status = os.waitstatus_to_exitcode(st)
            break
    if status is None:
        os.kill(controller, signal.SIGKILL)
        os.waitpid(controller, 0)
        status = "hung"
    time.sleep(0.05)
    if master >= 0:
        try:
            while select.select([master], [], [], 0.05)[0]:
                d = os.read(master, 65536)
                if not d:
                    break
                out += d
        except OSError:
            pass
    try:
        kbuf += os.read(kmsg, 65536)
    except OSError:
        pass
    events += [("kmsg", l.decode()) for l in kbuf.split(b"\n") if l]
    ctl_parent.close()
    insmod = (root / "tmp/insmod.log").read_text().splitlines() if (root / "tmp/insmod.log").exists() else []
    md0 = (root / "tmp/md0.log").read_text().splitlines() if (root / "tmp/md0.log").exists() else []
    vt_restored = (root / "tmp/vt-restored").read_text().splitlines() if (root / "tmp/vt-restored").exists() else []
    return dict(status=status, out=out.decode(errors="replace"), insmod=insmod, md0=md0,
                stops=box["loader"].stops, events=events, re_read=re_read, vt_restored=vt_restored)


SCENARIOS = {
    "natural exit": dict(input=[("dsh$ ", "id\n"), ("id\r\n", "exit\n")]),
    "key typed during boot reaches Darwin first": dict(input=[("Preparing FKI", "q"), ("dsh$ ", "exit\n")]),
    "Ctrl-] stop": dict(input=[("dsh$ ", "\x1d")]),
    "Ctrl-] before publication (late publish)": dict(publish_delay=0.6, input=[("Preparing FKI", "\x1d")]),
    "external stop before Ctrl-] (ECANCELED not ours)": dict(external_stop=True, external_hold=0.4,
                                                              input=[("[provider revoked]", "\x1d")]),
    "external revoke between read and own write": dict(revoke_before_write=True, input=[("dsh$ ", "\x1d")]),
    "stop write EIO, single attempt": dict(stop_errno=errno.EIO, natural_after=2.0, input=[("dsh$ ", "\x1d")]),
    "short stop write": dict(short_stop=True, input=[("dsh$ ", "\x1d")]),
    "generation change": dict(generation_change=True),
    "start fails": dict(start_fails=True),
    "EINTR from the pidfd monitor": dict(eintr=True, input=[("dsh$ ", "exit\n")]),
    "reader exits unsuccessfully": dict(reader_status=3, input=[("dsh$ ", "exit\n")]),
    "md0 reader lost during a live run": dict(reader_dies=True),
    "remote EOF while the run lives on": dict(chan_closes_early=2.4),
    "signal to the controller": dict(input=[("dsh$ ", "SIGTERM")]),
    "terminal hangup (master closed)": dict(input=[("dsh$ ", "HANGUP")]),
    "stalled terminal output, then input and Ctrl-]": dict(flood=400000, input=[("dsh$ ", "STALL 3 id\n\x1d")]),
    "Ctrl-] during natural ending, hold 6 ms": dict(ending_hold=0.006, input=[("dsh$ ", "exit\n"), ("session ended", "\x1d")]),
    "Ctrl-] during natural ending, hold 15 ms": dict(ending_hold=0.015, input=[("dsh$ ", "exit\n"), ("session ended", "\x1d")]),
    "Ctrl-] during natural ending, hold 40 ms": dict(ending_hold=0.040, input=[("dsh$ ", "exit\n"), ("session ended", "\x1d")]),
    "Ctrl-] during natural ending, hold 500 ms": dict(ending_hold=0.5, input=[("dsh$ ", "exit\n"), ("session ended", "\x1d")]),
    "typed input then Ctrl-] in one chunk": dict(input=[("dsh$ ", "id\n\x1d")]),
    "loader state unreadable before publication": dict(bogus_state=True, publish_delay=0.5, natural_after=2.0,
                                                       input=[("Preparing FKI", "\x1d")]),
    "monitor fails before publication (late publish on exit)": dict(watch_fails=True, publish_delay=0.6),
    "wrong controller hash": dict(tamper_terminal=True),
    "unstamped init": dict(unstamped_init=True),
    "production profile": dict(profile="production"),
    "wrong Linux identity": dict(bad_identity=True),
    "loader parameter mismatch": dict(ram_mb="128"),
    "no xnufusion.tty=": dict(cmdline="console=ttyS0,115200n8 rdinit=/init"),
    # Astra 1 modes: no XNU step happens before the platform console.
    "Recovery fixture without development root": dict(
        cmdline="xnufusion.tty=ttyS0 xnufusion.mode=recovery", no_test_root=True,
        recovery_fixture=True, input=[("dsh$ ", "exit\n"), ("Choice:", "s\n"), ("Type yes to restart", "yes\n")]),
    "Recovery replacement before loader": dict(
        cmdline="xnufusion.tty=ttyS0 xnufusion.mode=recovery", no_test_root=True,
        recovery_fixture=True, removed=True, input=[("Choice:", "s\n"), ("Type yes to restart", "yes\n")]),
    "Recovery display pin absent before loader": dict(
        cmdline="xnufusion.tty=ttyS0 xnufusion.mode=recovery", no_test_root=True,
        recovery_fixture=True, display_unpinned=True,
        input=[("Choice:", "s\n"), ("Type yes to restart", "yes\n")]),
    "Recovery reader readiness failure after internal cleanup": dict(
        cmdline="xnufusion.tty=ttyS0 xnufusion.mode=recovery", no_test_root=True,
        recovery_fixture=True, reader_ready_error=True,
        input=[("Choice:", "s\n"), ("Type yes to restart", "yes\n")]),
    "development root still required": dict(no_test_root=True),
    "mode not carried by this medium (hand-edited GRUB line)": dict(
        cmdline="xnufusion.tty=ttyS0 xnufusion.mode=recovery", allowed=("diagnostics",)),
    "development refused on a Recovery medium": dict(allowed=("recovery",)),
    "diagnostics: blank line then explicit poweroff": dict(
        cmdline="console=ttyS1,115200n8 xnufusion.tty=ttyS0 xnufusion.mode=diagnostics rdinit=/init",
        input=[("Choice:", "\x04\n"), ("Choice:", "p\n"), ("Type yes to power off", "yes\n")]),
    "recovery without the USB: reason, check again, no XNU step": dict(
        cmdline="console=ttyS1,115200n8 xnufusion.tty=ttyS0 xnufusion.mode=recovery xnufusion.iso=XNUFUSION_A1 "
                "xnufusion.data=8550e504-a463-437e-bda3-f7b36c07ad91 rdinit=/init",
        input=[("Choice:", "r\n"), ("is not visible", "HANGUP")]),
    "recovery without a boot USB identity from GRUB: reason, no XNU step": dict(
        cmdline="console=ttyS1,115200n8 xnufusion.tty=ttyS0 xnufusion.mode=recovery xnufusion.iso=XNUFUSION_A1 "
                "xnufusion.data=none rdinit=/init",
        input=[("Choice:", "HANGUP")]),
    "no xnufusion.mode=": dict(cmdline="console=ttyS1,115200n8 xnufusion.tty=ttyS0 rdinit=/init"),
}


def judge(name, r):
    out, ev = r["out"], r["events"]
    order = [e[0] if e[0] != "kmsg" else e[1] for e in ev]
    kmsgs = [e[1] for e in ev if e[0] == "kmsg"]
    starts = [e for e in ev if e[0] == "start"]
    inputs = [e[1] for e in ev if e[0] == "xnu-input"]
    one_insmod = r["insmod"] == [repr(["/xnu.ko", "autostart=0", "linux_cpu=1", "ram_mb=256", "hostdisk_rw=0",
                                       "bootargs=rd=md0 serial=3"])]
    md0_ok = r["md0"] == [repr((b"raw", b"rd=md0 serial=3", 10000))]
    clean_tty = "Grant" not in out and "Starting XNU" not in out and "Loader state" not in out and "NoneType" not in out
    wake = [int(k.split()[-1]) for k in kmsgs if "supervisor wakeups" in k]
    c = []
    if name == "natural exit":
        st = starts[0][1] if starts else {}
        c = [r["status"] == 0, one_insmod, md0_ok, len(starts) == 1, r["stops"] == [],
             "<5>xnufusion: Preparing FKI..." in order and order.index("<5>xnufusion: Preparing FKI...") < order.index("start"),
             st.get("raw") is True, st.get("speed") == (termios.B115200, termios.B115200), st.get("cs8") is True,
             "Darwin session ended." in out, clean_tty, any("grant 00000000000000a1 submitted" in k for k in kmsgs)]
    elif name.startswith("key typed"):
        c = [r["status"] == 0, inputs[:1] and inputs[0].startswith(b"q"), "q" not in out.split("Darwin test shell")[0]]
    elif name == "Ctrl-] stop":
        c = [r["status"] == 0, r["stops"] == [GRANT], "the loader acknowledged the stop request" in out, clean_tty]
    elif name.startswith("Ctrl-] before publication"):
        c = [r["status"] == 0, r["stops"] == [GRANT], "acknowledged" in out]
    elif name.startswith("external stop"):
        c = [r["status"] == 1, r["stops"] == [], "without an acknowledged request" in out]
    elif name.startswith("external revoke between"):
        c = [r["status"] == 0, r["stops"] == [GRANT], "does not confirm the cause" in out,
             "caused" not in out]
    elif name.startswith("stop write EIO"):
        c = [r["status"] == 1, r["stops"] == [GRANT], "not confirmed (EIO)" in out]
    elif name == "short stop write":
        c = [r["status"] == 1, r["stops"] == [GRANT], "short state write" in out]
    elif name == "generation change":
        c = [r["status"] == 1, r["stops"] == [], "loader grant changed" in out]
    elif name == "start fails":
        c = [r["status"] == 1, r["stops"] == [], "FKI start failed (status 1)" in out]
    elif name.startswith("EINTR"):
        c = [r["status"] == 0, "Darwin session ended." in out]
    elif name.startswith("reader exits"):
        c = [r["status"] == 1, "md0 reader exited with status 3" in out or "md0 reader join failed" in out]
    elif name.startswith("md0 reader lost"):
        c = [r["status"] == 1, r["stops"] == [GRANT], "Session interrupted (reader-lost)" in out,
             bool(wake) and wake[0] < 80]
    elif name.startswith("remote EOF while"):
        c = [r["status"] == 1, r["stops"] == [GRANT], "Session interrupted (channel-closed)" in out]
    elif name.startswith("signal"):
        c = [r["status"] == 1, r["stops"] == [GRANT], "Session interrupted (signal)" in out]
    elif name.startswith("terminal hangup"):
        # SIGHUP reaches the session first; the terminal loss is kept too.
        c = [r["status"] == 1, r["stops"] == [GRANT],
             any("Session interrupted (signal)" in k or "Session interrupted (relay-lost)" in k for k in kmsgs),
             any("terminal" in k.lower() and "lost" in k.lower() for k in kmsgs)]
    elif name.startswith("stalled terminal"):
        c = [r["status"] == 0, r["stops"] == [GRANT], any(e[0] == "xnu-input" and b"id\n" in e[1] for e in ev)
             or any("acknowledged" in k for k in kmsgs)]
    elif name.startswith("Ctrl-] during natural ending"):
        c = [r["status"] == 0, r["stops"] == [],
             "already ended, no stop sent" in out or "Darwin session ended." in out]
    elif name.startswith("typed input"):
        c = [r["status"] == 0, r["stops"] == [GRANT], any(e[0] == "xnu-input" and e[1] == b"id\n" for e in ev)]
    elif name.startswith("loader state unreadable"):
        c = [r["status"] == 1, "invalid loader state" in out or any("invalid loader state" in k for k in kmsgs),
             "NoneType" not in out]
    elif name.startswith("monitor fails"):
        c = [r["status"] == 1, r["stops"] == [GRANT], "pidfd monitor failed" in out]
    elif name.startswith("Recovery fixture"):
        recovery_insmod = r["insmod"] == [repr(["/xnu.ko", "autostart=0", "linux_cpu=1", "ram_mb=512",
                                                "hostdisk_rw=0", "bootargs=rd=md0 xnucow=1 serial=3"])]
        c = [r["status"] == 0, recovery_insmod, len(starts) == 1,
             r["md0"] == [repr((b"recovery-cow", b"rd=md0 xnucow=1 serial=3", 40000))],
             r["vt_restored"] == ["KD_TEXT after reader join"],
             "Recovery session ended." in out,
             sum("test power request restart" in k for k in kmsgs) == 1,
             "Check the Recovery USB again" not in out]
    elif name.startswith("mode not carried") or name.startswith("development refused"):
        c = [r["status"] == 1, not r["insmod"], not r["md0"], not starts,
             "does not carry the" in out or any("does not carry the" in k for k in kmsgs)]
    elif name in ("Recovery replacement before loader", "development root still required"):
        reason = "Recovery USB changed" if name.startswith("Recovery") else "root.hfs"
        c = [r["status"] == 1, not r["insmod"], not r["md0"], not starts,
             reason in out or any(reason in k for k in kmsgs)]
        if name.startswith("Recovery"):
            c += ["Choice:" in out, "Check the Recovery USB again" not in out,
                  sum("test power request restart" in k for k in kmsgs) == 1]
    elif name == "Recovery display pin absent before loader":
        c = [r["status"] == 1, not r["insmod"], not r["md0"], not starts,
             "Recovery display reader is not pinned" in out,
             sum("test power request restart" in k for k in kmsgs) == 1,
             "Check the Recovery USB again" not in out]
    elif name == "Recovery reader readiness failure after internal cleanup":
        c = [r["status"] == 1, len(r["insmod"]) == 1, len(r["md0"]) == 1, not starts,
             not r["stops"], "md0 reader unavailable (-110)" in out,
             r["vt_restored"] == ["KD_TEXT after reader join"],
             sum("test power request restart" in k for k in kmsgs) == 1]
    elif name.startswith("diagnostics"):
        c = [r["status"] == 0, starts == [], r["md0"] == [], r["insmod"] == [],
             "XNU Fusion platform console (Diagnostics)" in out, "Keyboard test" in out,
             out.count("Choice:") >= 2, sum("test power request poweroff" in k for k in kmsgs) == 1]
    elif name.startswith("recovery without the USB"):
        c = [r["status"] != 0, starts == [], r["md0"] == [], r["insmod"] == [],   # hangup ends the session
             out.count("(data partition 8550e504-a463-437e-bda3-f7b36c07ad91) is not visible") >= 2,
             "Insert the XNU Fusion USB" in out, "Check the Recovery USB again" in out]
    elif name.startswith("recovery without a boot USB identity"):
        c = [r["status"] != 0, starts == [], r["md0"] == [], r["insmod"] == [],
             "GRUB did not identify the data partition" in out, "Check the Recovery USB again" in out]
    else:   # refusals: the named check stops the path before the next action
        why = {"wrong controller hash": "controller identity", "unstamped init": "controller identity",
               "production profile": "unsupported profile 'production'",
               "wrong Linux identity": "unexpected Linux image",
               "loader parameter mismatch": "loader mismatch ram_mb", "no xnufusion.tty=": "xnufusion.tty",
               "no xnufusion.mode=": "xnufusion.mode="}[name]
        c = [r["status"] == 1, starts == [], r["stops"] == [], r["md0"] == [],
             r["insmod"] == [] if name != "loader parameter mismatch" else len(r["insmod"]) == 1,
             why in out or any(why in k for k in kmsgs)]
    return all(bool(x) for x in c) and r["re_read"], c


def main():
    global PACKAGE
    cand = Path(sys.argv[1]).resolve()
    args = sys.argv[2:]
    if "--inner" not in args:
        os.execvp("unshare", ["unshare", "-Urm", "--fork", sys.executable, "-B", "-W", "ignore::DeprecationWarning",
                              __file__, str(cand), *args, "--inner"])
    print("interpreter", sys.executable, sys.version.split()[0])
    results = []
    for name, ok in package_negatives(cand):
        results.append(ok)
        print(f"package check: {name:40} {'ok' if ok else 'FAIL'}", flush=True)
    if args[:1] == ["--package"]:
        try:
            PACKAGE = validate_package(Path(args[1]).read_bytes(), Path(args[2]).read_bytes(), cand)
        except PackageError as exc:
            print("PACKAGE REFUSED:", exc)
            sys.exit(1)
        print("package members validated:", sorted(PACKAGE))
    only = os.environ.get("CHAIN_ONLY")
    for name, scen in SCENARIOS.items():
        if only and only not in name:
            continue
        r = run_scenario(cand, dict(scen))
        ok, checks = judge(name, r)
        results.append(ok)
        print(f"{name:56} {'ok' if ok else 'FAIL'}", flush=True)
        if not ok or os.environ.get("CHAIN_VERBOSE"):
            print("  checks", [bool(x) for x in checks], "status", r["status"], "stops", r["stops"])
            print("  insmod", r["insmod"], "md0", r["md0"])
            print("  events", [e for e in r["events"] if e[0] != "xnu-input"][:24])
            print("  out", r["out"][-1200:].replace("\r", ""))
    print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
