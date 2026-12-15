#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""controller/platform.py on synthetic media in private temporary files.

Claude (Anthropic), Astra 1 candidate. No /dev, loop device, mount or real
USB: block devices are regular files in a private root (SYS), the build
pins are those of a synthetic Recovery built here with the same formats
(chunklist v1, UDIF koly footer, blkx plist, mish run table, XNUMAP01).
The real 21G83 pins stay in platform.BUILD_21G83 and are not used here.

Usage: platform-test.py CANDIDATE_DIR
"""
import hashlib, os, plistlib, runpy, shutil, struct, subprocess, sys, tempfile
from pathlib import Path

CAND = Path(sys.argv[1]).resolve()
P = runpy.run_path(str(CAND / "controller/platform.py"), run_name="platform_test")
MediaError = P["MediaError"]
results = []


def check(name, cond):
    results.append(bool(cond))
    print(f"{name:66} {'ok' if cond else 'FAIL'}", flush=True)


def test_key():
    """A private 2048-bit RSA key for the synthetic chunklists (openssl)."""
    pem = subprocess.run(["openssl", "genrsa", "2048"], capture_output=True, check=True).stdout
    txt = subprocess.run(["openssl", "rsa", "-noout", "-text"], input=pem, capture_output=True, check=True).stdout.decode()
    def field(name, end):
        body = txt.split(name + ":")[1].split(end)[0]
        return int("".join(c for c in body if c in "0123456789abcdef"), 16)
    return field("modulus", "publicExponent"), field("privateExponent", "prime1")


KEY_N, KEY_D = test_key()


def sign(body, n=None, d=None):
    """Chunklist signature (method 1) over header + chunk table, as Apple's."""
    n, d = n or KEY_N, d or KEY_D
    digest = hashlib.sha256(body).digest()
    em = b"\x00\x01" + b"\xff" * (256 - 3 - 19 - 32) + b"\x00" + P["PKCS1_SHA256"] + digest
    return pow(int.from_bytes(em, "big"), d, n).to_bytes(256, "little")


def synthetic_recovery(runs=5, chunk=4096):
    """A small DMG with a valid UDIF/blkx/mish layout and its chunklist."""
    sectors_per_run = 8
    hfs = os.urandom(runs * sectors_per_run * 512)
    first_physical = 4096
    body = bytearray(os.urandom(first_physical))
    rows, logical, physical = [], 0, first_physical
    for i in range(runs):
        packed = sectors_per_run * 512
        rows.append((1, 0, logical, sectors_per_run, physical, packed))
        body += hfs[i * packed:(i + 1) * packed]
        logical += sectors_per_run
        physical += packed
    sectors = logical
    rows.append((0xffffffff, 0, sectors, 0, physical, 0))
    mish = bytearray(b"mish" + b"\0" * 4 + struct.pack(">QQQ", 409640, sectors, 0))
    mish += b"\0" * (200 - len(mish)) + struct.pack(">I", len(rows))
    for r in rows:
        mish += struct.pack(">IIQQQQ", *r)
    blkx = [{"Name": f"p{i}", "Data": b""} for i in range(5)] + [{"Name": "disk image (Apple_HFS : 5)", "Data": bytes(mish)}]
    pl = plistlib.dumps({"resource-fork": {"blkx": blkx}})
    at = len(body)
    body += pl
    footer = bytearray(512)
    footer[:4] = b"koly"
    struct.pack_into(">QQ", footer, 216, at, len(pl))
    body += footer
    data = bytes(body)
    sizes = []
    while sum(sizes) < len(data):
        sizes.append(min(chunk, len(data) - sum(sizes)))
    entries = b"".join(struct.pack("<I32s", s, hashlib.sha256(data[o:o + s]).digest())
                       for s, o in zip(sizes, [sum(sizes[:i]) for i in range(len(sizes))]))
    head = b"CNKL" + struct.pack("<IBBBBQQQ", 0x24, 1, 1, 1, 0, len(sizes), 0x24, 0x24 + 36 * len(sizes))
    cnk = head + entries + sign(head + entries)
    runs_map = bytearray(b"XNUMAP01")
    for r in rows[:-1]:
        runs_map += struct.pack("<III", r[0], r[3] * 512, r[5])
    build = dict(product="Synthetic Recovery", dmg_bytes=len(data), dmg_sha256=hashlib.sha256(data).hexdigest(),
                 chunklist_bytes=len(cnk), chunklist_sha256=hashlib.sha256(cnk).hexdigest(),
                 map_sha256=hashlib.sha256(runs_map).hexdigest(), udif=(at, len(pl)), partition=5,
                 sectors=sectors, runs=len(rows), physical_end=physical, first_physical=first_physical,
                 hfs_bytes=sectors * 512, rsa_n=KEY_N)
    return data, cnk, build


def iso_disk(path, volid, fat_parts):
    """A whole-disk file with an ISO9660 PVD, and FAT partition files."""
    img = bytearray(65536)
    img[32768:32774] = b"\x01CD001"
    img[32768 + 40:32768 + 72] = volid.encode().ljust(32)
    path.write_bytes(bytes(img))


def fat(path, label):
    bs = bytearray(512)
    bs[82:90] = b"FAT32   "
    bs[71:82] = label.encode().ljust(11)
    bs[510:512] = b"\x55\xaa"
    path.write_bytes(bytes(bs))


BOOT_ID = "8550e504-a463-437e-bda3-f7b36c07ad91"


def make_root(disks, data=BOOT_ID, extra=""):
    root = Path(tempfile.mkdtemp(prefix="platform-"))
    (root / "proc").mkdir()
    line = "console=tty0 xnufusion.tty=tty1 xnufusion.iso=XNUFUSION_ASTRA1"
    if data:
        line += " xnufusion.data=" + data
    (root / "proc/cmdline").write_text(line + extra + "\n")
    (root / "dev").mkdir()
    for disk, spec in disks.items():
        volid, parts = spec[:2]
        bus = spec[2] if len(spec) > 2 else "usb1"
        d = root / "sys/class/block" / disk
        d.mkdir(parents=True)
        (d / "device").symlink_to(root / bus / disk)
        (d / "size").write_text("1000000\n")
        (d / "removable").write_text("1\n")
        if volid:
            iso_disk(root / "dev" / disk, volid, parts)
        else:
            (root / "dev" / disk).write_bytes(bytes(65536))
        for name, label, *uuid in parts:
            (d / name).mkdir()
            (d / name / "partition").write_text("5\n")
            (d / name / "uevent").write_text("MAJOR=8\nPARTN=5\n" + (f"PARTUUID={uuid[0]}\n" if uuid else ""))
            (root / "sys/class/block" / name).symlink_to(d / name)
            (root / "dev" / name).touch()
            if label:
                fat(root / "dev" / name, label)
    return root


# --- discovery: the boot USB is named by its GPT partition GUID (xnufusion.data=)
P["SYS"] = None
U = BOOT_ID.upper()                  # sysfs prints lower case; accept either
OTHER = "0b7c1745-01c2-f342-80be-bace277c1938"
def discover(disks, **kw):
    root = make_root(disks, **kw)
    g = runpy.run_path(str(CAND / "controller/platform.py"), run_name="platform_test")
    g["SYS"] = root
    # functions read the module global SYS through their own globals dict
    for f in ("find_data_partition", "block_devices", "cmdline_value"):
        g[f].__globals__["SYS"] = root
    try:
        return g["find_data_partition"](), None
    except g["MediaError"] as exc:
        return None, exc.kind


ISO = "XNUFUSION_ASTRA1"
r, k = discover({"sda": (None, [("sda1", None)]), "sdb": (ISO, [("sdb1", None), ("sdb5", "XNUFUSION", BOOT_ID)])})
check("boot USB found by its data partition GUID", r == ("sdb", "sdb5"))
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", OTHER)]), "sdc": (ISO, [("sdc5", "XNUFUSION", BOOT_ID)])})
check("second USB with the same ISO and label but another GUID is ignored", r == ("sdc", "sdc5"))
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)]), "sdc": (ISO, [("sdc5", "XNUFUSION", BOOT_ID)])})
check("same image on two USBs (cloned GUID): two-usb", k == "two-usb")
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", OTHER)])})
check("only a different XNU Fusion USB present: no-usb", k == "no-usb")
r, k = discover({"sda": (None, [("sda1", "XNUFUSION", OTHER)])})
check("no XNU Fusion USB: no-usb (a FAT label on another disk is not taken)", k == "no-usb")
r, k = discover({"sdb": (ISO, [("sdb5", None, BOOT_ID)])})
check("boot partition without the XNUFUSION FAT: no-data", k == "no-data")
r, k = discover({"sdb": ("OTHER_ISO", [("sdb5", "XNUFUSION", BOOT_ID)])})
check("GUID on a disk with another ISO volume: foreign", k == "foreign")
r, k = discover({"nvme0n1": (ISO, [("nvme0n1p5", "XNUFUSION", BOOT_ID)], "pci0000:00")})
check("GUID on an internal (non-USB) disk: foreign", k == "foreign")
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)])}, data=None)
check("no xnufusion.data= from GRUB: no-boot-id", k == "no-boot-id")
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)])}, data="none")
check("GRUB found no data partition (none): no-boot-id", k == "no-boot-id")
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)])}, data=U)
check("upper-case GUID from GRUB matches sysfs", r == ("sdb", "sdb5"))
r, k = discover({"vda": (ISO, [("vda5", "XNUFUSION", BOOT_ID)], "virtio3")})
check("KVM virtio data disk refused without the explicit test path", k == "foreign")
r, k = discover({"vda": (ISO, [("vda5", "XNUFUSION", BOOT_ID)], "virtio3")}, extra=" xnufusion.databus=virtio")
check("KVM virtio data disk accepted with xnufusion.databus=virtio", r == ("vda", "vda5"))
r, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)])}, extra=" xnufusion.databus=nvme")
check("unknown data bus refused: medium", k == "medium")

for option in ("xnufusion.databus=usb xnufusion.databus=virtio", "xnufusion.data=" + BOOT_ID, "xnufusion.iso=" + ISO):
    _, k = discover({"sdb": (ISO, [("sdb5", "XNUFUSION", BOOT_ID)])}, extra=" " + option)
    check("duplicate option refused: " + option.split("=")[0], k == "medium")
_, k = discover({}, data="00000000-0000-0000-0000-000000000000")
check("null GUID cannot select data", k == "no-boot-id")

# --- verification and map
data, cnk, build = synthetic_recovery()


def folder(files):
    d = Path(tempfile.mkdtemp(prefix="recovery-"))
    for name, body in files.items():
        (d / name).write_bytes(body)
    return d


def verify(files, **kw):
    try:
        dmg, c, fd, ident = P["verify_recovery"](folder(files), build, **kw)
        m = P["build_map"](fd, build)
        os.close(fd)
        return "ok", m
    except MediaError as exc:
        return exc.kind, exc


k, m = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": cnk})
check("valid synthetic Recovery: verified, map built and pinned", k == "ok" and m.startswith(b"XNUMAP01"))
k, e = verify({"BaseSystem.chunklist": cnk})
check("DMG missing: names the file, path and the fix", k == "missing" and "BaseSystem.dmg" in str(e) and e.path and e.fix)
k, e = verify({"BaseSystem.dmg": data})
check("chunklist missing: missing", k == "missing" and "chunklist" in str(e))
k, e = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": cnk[:-1] + bytes([cnk[-1] ^ 1])})
check("chunklist with a damaged signature: signature (not build)", k == "signature" and e.path)
k, e = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": bytes(65537)})
check("unexpected oversized chunklist refused before parsing", k == "bad-chunklist")
forged = bytearray(cnk); forged[0x24 + 4] ^= 1          # one chunk digest changed, old signature
k, e = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": bytes(forged)})
check("chunk table changed under the old signature: signature", k == "signature")
other = bytearray(cnk[:-256]); other[0x24 + 4] ^= 1     # genuinely signed, other content
k, e = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": bytes(other) + sign(bytes(other))})
check("validly signed chunklist of another build: build", k == "build" and "another build" in str(e))
n2, d2 = test_key()
k, e = verify({"BaseSystem.dmg": data, "BaseSystem.chunklist": cnk[:-256] + sign(cnk[:-256], n2, d2)})
check("signed with a different key: signature", k == "signature")
mac = os.environ.get("MACRECOVERY")
if mac:
    # Cross-check with the original verifier, its key constant replaced by the test key.
    src = Path(mac).read_text()
    import re as _re
    src = _re.sub(r"Apple_EFI_ROM_public_key_1 = 0x[0-9A-F]+", f"Apple_EFI_ROM_public_key_1 = {KEY_N:#x}", src)
    g = {"__name__": "macrecovery_test", "__file__": mac}
    exec(compile(src, "macrecovery.py", "exec"), g)
    def mac_ok(blob):
        f = Path(tempfile.mkdtemp()) / "c"
        f.write_bytes(blob)
        try:
            list(g["verify_chunklist"](str(f)))
            return True
        except AssertionError:
            return False
    pairs = [(b, P["chunklist_signed"](b, KEY_N)) for b in (cnk, bytes(forged), cnk[:-1] + bytes([cnk[-1] ^ 1]),
                                                       bytes(other) + sign(bytes(other)))]
    check("same verdicts as macrecovery.py verify_chunklist (4 cases)",
          all(mac_ok(b) == mine for b, mine in pairs) and [m for _, m in pairs] == [True, False, False, True])
bad = bytearray(data); bad[5000] ^= 1
k, e = verify({"BaseSystem.dmg": bytes(bad), "BaseSystem.chunklist": cnk})
check("damaged DMG: chunk mismatch, with its number", k == "chunk" and "chunk 2 of" in str(e))
k, e = verify({"BaseSystem.dmg": data[:-1], "BaseSystem.chunklist": cnk})
check("truncated DMG: build (size)", k == "build")
d = folder({"BaseSystem.chunklist": cnk})
os.symlink("/etc/hostname", d / "BaseSystem.dmg")
try:
    P["verify_recovery"](d, build)
    k = "ok"
except MediaError as exc:
    k = exc.kind
check("DMG as a symlink: refused (type)", k == "type")
# The file changes after verification.
d = folder({"BaseSystem.dmg": data, "BaseSystem.chunklist": cnk})
dmg, c, fd, ident = P["verify_recovery"](d, build)
os.replace(d / "BaseSystem.chunklist", d / "x")
(d / "BaseSystem.dmg").unlink()
(d / "BaseSystem.dmg").write_bytes(data)
check("DMG replaced after the check: unchanged() is false", not P["unchanged"](fd, dmg, ident))
os.close(fd)
# The real 21G83 pins are what the medium uses.
b = P["BUILD_21G83"]
check("medium pins are the GPT-verified 21G83 identities",
      b["dmg_sha256"].startswith("79314d33") and b["chunklist_sha256"].startswith("7ff09b6d")
      and b["map_sha256"].startswith("8e392598") and b["dmg_bytes"] == 653691436)

# --- runtime constraints and helpers
import ast, base64
tree = ast.parse((CAND / "controller/platform.py").read_text())
mods = {a.name.split(".")[0] for n in ast.walk(tree) if isinstance(n, ast.Import) for a in n.names}
mods |= {n.module.split(".")[0] for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
runtime = {"errno", "hashlib", "os", "re", "select", "stat", "struct", "sys", "time", "pathlib", "termios"}
check(f"imports only runtime modules {sorted(mods - runtime) or ''}", mods <= runtime)
ok = all(P["b64decode"](base64.encodebytes(x)) == x for x in (os.urandom(n) for n in range(0, 300, 7)))
check("base64 reader matches the reference on 43 sizes, wrapped", ok)
try:
    P["b64decode"](b"QUJD=A==")
    bad = False
except MediaError:
    bad = True
check("base64 reader refuses padding inside the data", bad)

# --- keyboard test on a fake evdev device (pipe) and fake sysfs
root = Path(tempfile.mkdtemp(prefix="evdev-"))
for ev, name, path in (("event0", "Power Button", "LNXPWRBN"), ("event3", "USB Keyboard", "pci0000:00/0000:00:14.0/usb1/1-2/1-2:1.0")):
    real = root / "devices" / path / "input"
    real.mkdir(parents=True)
    (real / "name").write_text(name + "\n")
    d = root / "sys/class/input" / ev
    d.mkdir(parents=True)
    (d / "device").symlink_to(real)
(root / "dev/input").mkdir(parents=True)
os.mkfifo(root / "dev/input/event0"); os.mkfifo(root / "dev/input/event3")
import threading
E = P["EVENT"]
def feed():
    with open(root / "dev/input/event0", "wb") as f0, open(root / "dev/input/event3", "wb") as f3:
        f3.write(E.pack(0, 0, 4, 4, 0x70004) + E.pack(0, 0, 1, 30, 1) + E.pack(0, 0, 0, 0, 0))   # MSC_SCAN, KEY_A, SYN
        f3.flush(); time.sleep(0.2)
        f3.write(E.pack(0, 0, 1, 1, 1) + E.pack(0, 0, 0, 0, 0))                                  # Esc, SYN
        f3.flush(); time.sleep(0.5)
import time
t = threading.Thread(target=feed); t.start()
P["keyboard_test"].__globals__["SYS"] = root
out = []
P["keyboard_test"].__globals__["say"] = out.append
fds_ready = P["keyboard_test"](5)
t.join()
check("keyboard test: USB key after SYN_REPORT, Esc ends it", fds_ready and any("key  30 from USB Keyboard (USB, event3)" in l for l in out))
check("keyboard test: devices classified (USB by sysfs path)", [d[2] for d in P["input_devices"]()] == ["other", "USB"])
print("\n".join("    " + l for l in out))

# GPT-6 (OpenAI Codex): same device name, new registration and new mount.
from unittest.mock import patch
g = P["recovery_media"].__globals__
usb = make_root({"sdb": ("XNUFUSION_ASTRA1", [("sdb5","XNUFUSION",BOOT_ID)])})
g["SYS"] = usb
info = usb / "proc/self/mountinfo"
info.parent.mkdir()
info.write_text("")
parent = usb / "sys/class/block/sdb"
seq = parent / "diskseq"
seq.write_text("10\n")
(parent / "sdb5/dev").write_text("8:21\n")
target = usb / "run/xnufusion/data"
source = target / P["FOLDER"]
source.mkdir(parents=True)
(source / "BaseSystem.chunklist").write_bytes(cnk)
ops = []
def mount_stub(*argv):
    ops.append(argv[1])
    if argv[1] == "umount":
        info.write_text("")
    else:
        assert argv[1] == "mount" and argv[-2] == "/dev/sdb5"
        assert "ro,nodev,nosuid,noexec,utf8" in argv
        info.write_text(f"43 1 8:21 / {target} ro,nodev,nosuid,noexec - vfat /dev/sdb5 ro\n")
    return 0

def failed_media(kind):
    try:
        P["recovery_media"](build=build)
    except MediaError as exc:
        return exc.kind == kind
    return False

with patch.dict(g, spawn=mount_stub):
    check("failed verification releases the old FAT mount",
          failed_media("missing") and ops == ["mount","umount"] and not info.read_text())
    seq.write_text("11\n")
    (source / "BaseSystem.dmg").write_bytes(data)
    media = P["recovery_media"](build=build)
    check("new USB using the same sdb5 is mounted and verified afresh",
          ops == ["mount","umount","mount"] and media["unchanged"]())
    uevent = parent / "sdb5/uevent"
    original = uevent.read_text()
    uevent.write_text(original.replace(BOOT_ID, OTHER))
    check("GUID changes after mount with unchanged diskseq", not media["unchanged"]())
    uevent.write_text(original)
    partnum = parent / "sdb5/partition"
    partnum.write_text("4")
    check("same GUID in wrong GPT entry rejected", not media["unchanged"]())
    partnum.write_text("5")
    check("unchanged USB identity after fixture restore", media["unchanged"]())
    seq.write_text("12\n")
    check("replaced USB detected despite unchanged cached file", not media["unchanged"]())
    os.close(media["fd"])
    with patch.dict(g, spawn=lambda *a: 1):
        check("busy previous mount blocks retry", failed_media("unmount"))
    P["unmount_data"]()
    with patch.dict(g, build_map=lambda *a: (_ for _ in ()).throw(OSError(5,"I/O"))):
        check("map I/O error returns to console with no old mount",
              failed_media("read") and not info.read_text())
    with patch.dict(g, media_device=lambda *a: ("12","8:19")):
        check("wrong mount device rejected and released",
              failed_media("mount") and not info.read_text())
    with patch.dict(g, verify_recovery=lambda *a: (_ for _ in ()).throw(OSError(19,"unplugged"))):
        check("unplug during verification is recoverable",
              failed_media("read") and not info.read_text())
    (parent / "device").unlink()
    (parent / "device").symlink_to(usb / "ata1" / "sdb")
    with patch.object(g["time"], "clock_gettime", return_value=99):
        check("matching internal disk is not a USB", failed_media("foreign"))

# A USB mouse, an incomplete key event and a dropped report cannot qualify.
ev = usb / "dev/input"
ev.mkdir()
with patch.dict(g,input_devices=lambda:[("event1","test","USB")],say=lambda *a: None):
    for label, records, expected in (
        ("mouse click", [(1,272,1),(0,0,0)],False),
        ("unsynchronized A", [(1,30,1)],False),
        ("lost A", [(1,30,1),(0,3,0),(0,0,0)],False),
        ("A after SYN_DROPPED discarded through next sync", [(0,3,0),(1,30,1),(0,0,0)],False),
        ("A after resynchronization", [(0,3,0),(0,0,0),(1,30,1),(0,0,0)],True),
        ("USB A with SYN_REPORT", [(1,30,1),(0,0,0)],True)):
        (ev / "event1").write_bytes(b"".join(E.pack(0,0,*r) for r in records))
        check(label, P["keyboard_test"](0.5) is expected)

# --- init: mode dispatch before any XNU step
init = (CAND / "boot/init").read_text()
launch = init[init.index("def launch():"):init.index("def main():")]
order = [launch.index(k) for k in ('mode=boot_mode()', 'if mode=="diagnostics":', 'return True',
                                   'if mode=="recovery":', 'Path("/owner.ids")', 'clocksource0', '"/sbin/insmod"')]
check("init: mode, diagnostics return, recovery media, then IDs, TSC wait, insmod", order == sorted(order))
check("init: platform.py runs only with its stamped digest", 'PLATFORM_SHA256 is None or' in launch)
def modes(cmdline, allowed=("development", "recovery", "diagnostics")):
    f = Path(tempfile.mkdtemp()) / "cmdline"
    f.write_text(cmdline)
    env = {"Path": lambda p: f if p == "/proc/cmdline" else Path(p)}
    chunk = init[init.index("MODES="):init.index("def power(")]
    if allowed is not None:
        chunk = chunk.replace("ALLOWED_MODES=None\n", f"ALLOWED_MODES={allowed!r}\n", 1)
    exec(compile(chunk, "init", "exec"), env)
    try:
        return env["boot_mode"]()
    except RuntimeError:
        return "refused"
check("init: exactly one known xnufusion.mode=",
      [modes(c) for c in ("a xnufusion.mode=diagnostics b", "xnufusion.mode=recovery", "x",
                          "xnufusion.mode=recovery xnufusion.mode=diagnostics", "xnufusion.mode=shell")]
      == ["diagnostics", "recovery", "refused", "refused", "refused"])
check("init: only modes stamped by the medium; unstamped init refuses all",
      [modes("xnufusion.mode=recovery", ("diagnostics",)), modes("xnufusion.mode=diagnostics", ("diagnostics",)),
       modes("xnufusion.mode=development", ("recovery", "diagnostics")), modes("xnufusion.mode=diagnostics", None)]
      == ["refused", "diagnostics", "refused", "refused"])

# --- quiet kernel console once the menu is up (Claude, rev3)
qroot = Path(tempfile.mkdtemp(prefix="quiet-"))
(qroot / "sys/module/printk/parameters").mkdir(parents=True)
(qroot / "proc/sys/kernel").mkdir(parents=True)
(qroot / "sys/module/printk/parameters/ignore_loglevel").write_text("Y\n")
(qroot / "proc/sys/kernel/printk").write_text("7\t4\t1\t7\n")
Q = runpy.run_path(str(CAND / "controller/platform.py"), run_name="quiet")
Q["quiet_kernel_console"].__globals__["SYS"] = qroot
done = Q["quiet_kernel_console"]()
check("console quiets: ignore_loglevel cleared, console level 4, log kept",
      len(done) == 2 and (qroot / "sys/module/printk/parameters/ignore_loglevel").read_text() == "N\n"
      and (qroot / "proc/sys/kernel/printk").read_text() == "4\n")
shutil.rmtree(qroot)
Q["quiet_kernel_console"].__globals__["SYS"] = Path(tempfile.mkdtemp(prefix="noproc-"))
check("missing printk controls are not an error", Q["quiet_kernel_console"]() == [])
print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
sys.exit(0 if all(results) else 1)
