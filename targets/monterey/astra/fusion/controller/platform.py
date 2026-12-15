# SPDX-License-Identifier: GPL-2.0-only
"""XNU Fusion platform console and Recovery media checks (Astra 1).

Claude (Anthropic) candidate, 2026-12-14. Executed by the owner init after
its digest check, in the launch() child that owns the user terminal, before
any XNU resource is reserved. Never writes to a block device, never mounts
read-write, never starts XNU itself.

* console(reason): the XNU Fusion platform console on the local screen and
  keyboard (also on a serial terminal). Restricted actions only, no shell:
  check the Recovery USB again, list storage, show the kernel log, keyboard
  test (proves which input device delivered a key), restart, power off.
* recovery_media(): finds the boot USB (the disk carrying this ISO's
  ISO9660 volume, named on the kernel command line), its one FAT data
  partition, mounts it read-only, and checks
  com.apple.recovery.boot/BaseSystem.{dmg,chunklist} for 12.5.1 (21G83):
  pinned chunklist, every chunk of the DMG against it, the pinned whole-DMG
  digest, the UDIF run table and the projection map (built in RAM, written
  to /run). The chunklist's Apple RSA signature is verified here, on the
  device, before the build pin, so a forged or damaged chunklist ("signature")
  is told apart from a genuine chunklist of another build ("build").
Every problem is a MediaError with a kind, the exact path and what to do.

Third-party notice: the chunklist signature check follows the format and
verification of macrecovery.py (OpenCorePkg, Copyright (c) 2019, vit9696,
BSD-3-Clause; reviewed copy sha256 3023a9b4): PKCS#1 v1.5 with SHA-256 over
the header and chunk table, little-endian signature, exponent 65537 and the
"Apple EFI ROM public key 1" modulus below. See docs/THIRD-PARTY-NOTICES.md.
"""
# Only modules the R112 runtime already ships and init/terminal.py already
# use (the runtime has no plistlib, subprocess, base64 or xml).
import errno, hashlib, os, re, select, stat, struct, sys, time
from pathlib import Path

SYS = Path("/")                      # tests point this at a private root
BUILD_21G83 = dict(
    product="macOS Monterey 12.5.1 (21G83)",
    dmg_bytes=653691436,
    dmg_sha256="79314d33b881c896c1afbcff929ff798b33489c6c4362dc1b20aaed1b6831119",
    chunklist_bytes=2560,
    chunklist_sha256="7ff09b6da279e30bba9971ad2f3a98431213b508bf8be860ef53126824c38908",
    map_sha256="8e39259835c3101b786f5360e4279b566e06666ad8f7494ade89db65ac863654",
    udif=(653535908, 155016), partition=5, sectors=5613680, runs=2211, physical_end=653535626,
    first_physical=208369, hfs_bytes=2874204160, rsa_n=None)
# Apple EFI ROM public key 1 (modulus), as published in macrecovery.py.
APPLE_EFI_ROM_KEY_1 = int("C3E748CAD9CD384329E10E25A91E43E1A762FF529ADE578C935BDDF9B13F2179D4855E6FC89E9E29CA12517D17DFA1EDCE0BEBF0EA7B461FFE61D94E2BDF72C196F89ACD3536B644064014DAE25A15DB6BB0852ECBD120916318D1CCDEA3C84C92ED743FC176D0BACA920D3FCF3158AFF731F88CE0623182A8ED67E650515F75745909F07D415F55FC15A35654D118C55A462D37A3ACDA08612F3F3F6571761EFCCBCC299AEE99B3A4FD6212CCFFF5EF37A2C334E871191F7E1C31960E010A54E86FA3F62E6D6905E1CD57732410A3EB0C6B4DEFDABE9F59BF1618758C751CD56CEF851D1C0EAA1C558E37AC108DA9089863D20E2E7E4BF475EC66FE6B3EFDCF", 16)
BUILD_21G83["rsa_n"] = APPLE_EFI_ROM_KEY_1
PKCS1_SHA256 = bytes.fromhex("3031300d060960864801650304020105000420")
DATA_LABEL = "XNUFUSION"
FOLDER = "com.apple.recovery.boot"
MOUNT = "/run/xnufusion/data"


class MediaError(Exception):
    def __init__(self, kind, message, path=None, fix=None):
        super().__init__(message)
        self.kind, self.path, self.fix = kind, path, fix

    def lines(self):
        out = [f"Recovery is not available: {self}"]
        if self.path:
            out.append(f"  Expected: {self.path}")
        if self.fix:
            out.append(f"  To fix:   {self.fix}")
        return out


# ------------------------------------------------------------- discovery --

def cmdline_value(key, default=None):
    args = (SYS / "proc/cmdline").read_text().split()
    vals = [a[len(key) + 1:] for a in args if a.startswith(key + "=")]
    if len(vals) > 1:
        raise MediaError("medium", f"duplicate {key}= in the boot entry")
    return vals[0] if vals else default


def read_at(dev, offset, size):
    fd = os.open(dev, os.O_RDONLY | os.O_CLOEXEC)
    try:
        return os.pread(fd, size, offset)
    finally:
        os.close(fd)


def iso_volume_id(dev):
    pvd = read_at(dev, 32768, 2048)
    if len(pvd) < 72 or pvd[:6] != b"\x01CD001":
        return None
    return pvd[40:72].decode("ascii", "replace").rstrip()


def fat_label(dev):
    bs = read_at(dev, 0, 512)
    if len(bs) < 512 or bs[510:512] != b"\x55\xaa":
        return None
    if bs[82:90] == b"FAT32   ":
        return bs[71:82].decode("ascii", "replace").rstrip()
    if bs[54:59] in (b"FAT12", b"FAT16"):
        return bs[43:54].decode("ascii", "replace").rstrip()
    return None


def block_devices():
    """{disk: [partition, ...]} from sysfs."""
    disks = {}
    base = SYS / "sys/class/block"
    for e in sorted(base.iterdir()) if base.is_dir() else []:
        if (e / "partition").exists():
            continue
        parts = sorted(p.name for p in e.iterdir() if (p / "partition").exists()) if e.is_dir() else []
        disks[e.name] = parts
    return disks


def describe(name):
    b = SYS / "sys/class/block" / name
    def rd(p):
        try:
            return (b / p).read_text().strip()
        except OSError:
            return "?"
    size = rd("size")
    gib = int(size) * 512 / 2**30 if size.isdigit() else 0
    removable = rd("removable")
    model = rd("device/model")
    try:
        path = os.path.realpath(b / "device")
    except OSError:
        path = "?"
    bus = "usb" if "/usb" in path else "nvme" if "nvme" in name else "ata" if "/ata" in path else "virtio" if "virtio" in path else "other"
    return f"{name:10} {gib:9.1f} GiB  {bus:6} removable={removable}  {model}"


UUID_RE = re.compile(r"[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}")
BUSES = {"usb": re.compile(r"usb[0-9]+"), "virtio": re.compile(r"virtio[0-9]+")}


def part_uuid(name):
    """GPT unique partition GUID as the kernel reports it (uevent PARTUUID)."""
    try:
        text = (SYS / "sys/class/block" / name / "uevent").read_text()
    except OSError:
        return None
    vals = [l[len("PARTUUID="):].strip().lower() for l in text.splitlines() if l.startswith("PARTUUID=")]
    return vals[0] if len(vals) == 1 else None


def on_bus(disk, bus):
    dev = SYS / "sys/class/block" / disk / "device"
    try:
        parts = dev.resolve().parts
    except OSError:
        return False
    return any(BUSES[bus].fullmatch(p) for p in parts)


def find_data_partition():
    """The data partition of the very USB that GRUB started from.

    GRUB reads the GPT unique GUID of partition 5 of the disk it loaded this
    menu from and passes it as xnufusion.data=. make-usb-image.py writes a
    fresh random GUID into every image, so the GUID names one prepared image.
    The partition must also sit on a USB disk (or, for an explicit test
    path only, xnufusion.databus=virtio) whose ISO9660 volume is this ISO,
    and carry the FAT label XNUFUSION. A volume id or label alone never
    selects a disk: copies of the same ISO or label on other disks are ignored.
    """
    want = cmdline_value("xnufusion.iso")
    if not want:
        raise MediaError("medium", "this boot line does not name the ISO volume (xnufusion.iso=)")
    bus = cmdline_value("xnufusion.databus", "usb")
    if bus not in BUSES:
        raise MediaError("medium", f"unknown data bus {bus!r} (xnufusion.databus=)")
    data = (cmdline_value("xnufusion.data") or "").lower()
    if not UUID_RE.fullmatch(data) or not data.strip("0-"):
        raise MediaError("no-boot-id", "GRUB did not identify the data partition of the USB it started from",
                         fix="Start from a USB written from an image made by make-usb-image.py. "
                             "Diagnostics works without it; only the Recovery check needs it.")
    disks = block_devices()
    hits = [(d, p) for d, parts in disks.items() for p in parts if part_uuid(p) == data]
    if not hits:
        raise MediaError("no-usb", f"the USB XNU Fusion started from (data partition {data}) is not visible",
                         fix="Insert the XNU Fusion USB you booted from, then choose 'Check again'.")
    if len(hits) > 1:
        raise MediaError("two-usb", f"{len(hits)} partitions carry the boot USB identifier "
                         f"({', '.join(p for _, p in hits)}): the same image was written to more than one USB",
                         fix="Leave only the USB you started from connected, then choose 'Check again'.")
    disk, part = hits[0]
    if (SYS / "sys/class/block" / part / "partition").read_text().strip() != "5":
        raise MediaError("foreign", f"{part} is not the prepared GPT data partition 5")
    if not on_bus(disk, bus):
        raise MediaError("foreign", f"{part} is not on a {bus} disk; it is not the boot USB")
    try:
        volid = iso_volume_id(SYS / "dev" / disk)
    except OSError as exc:
        if exc.errno not in (errno.ENOMEDIUM, errno.ENOENT, errno.ENXIO, errno.ENODEV):
            raise
        raise MediaError("no-usb", f"the boot USB {disk} cannot be read ({os.strerror(exc.errno)})",
                         fix="Insert the XNU Fusion USB you booted from, then choose 'Check again'.") from None
    if volid != want:
        raise MediaError("foreign", f"the disk {disk} holding {part} is not this XNU Fusion ISO ({want})")
    if fat_label(SYS / "dev" / part) != DATA_LABEL:
        raise MediaError("no-data", f"the boot USB partition {part} is not a FAT partition labelled {DATA_LABEL}",
                         fix="Prepare the USB with the XNU Fusion USB recipe (it adds the data partition).")
    return disk, part


def spawn(*argv):
    pid = os.posix_spawn(argv[0], argv, {"PATH": "/bin:/sbin"})
    _, status = os.waitpid(pid, 0)
    return os.waitstatus_to_exitcode(status)


def mounted_data():
    # Read the kernel mount table. A detached or dead FAT cannot be trusted
    # to answer stat() after unplug.
    target = str(SYS / MOUNT.lstrip("/"))
    rows = []
    for line in (SYS / "proc/self/mountinfo").read_text().splitlines():
        cols = line.split()
        if len(cols) > 5 and cols[4] == target:
            rows.append(cols)
    if len(rows) > 1:
        raise MediaError("mount", "stacked Recovery mounts, refusing reuse")
    return rows[0] if rows else None


def media_device(disk, part):
    parent = SYS / "sys/class/block" / disk
    child = SYS / "sys/class/block" / part
    if child.resolve().parent != parent.resolve():
        raise MediaError("changed", "the Recovery partition changed parents")
    seq = (parent / "diskseq").read_text().strip()
    dev = (child / "dev").read_text().strip()
    if not seq.isdigit() or not re.fullmatch(r"[0-9]+:[0-9]+", dev):
        raise MediaError("changed", "the Recovery USB identity is unavailable")
    guid = part_uuid(part)
    if not guid or guid != (cmdline_value("xnufusion.data") or "").lower():
        raise MediaError("changed", "the USB partition GUID changed")
    return seq, dev, guid


def mount_data(part, busybox="/bin/busybox"):
    target = SYS / MOUNT.lstrip("/")
    target.mkdir(parents=True, exist_ok=True)
    if mounted_data():
        raise MediaError("mount", "previous Recovery mount is still present")
    rc = spawn(busybox, "mount", "-t", "vfat", "-o", "ro,nodev,nosuid,noexec,utf8", f"/dev/{part}", str(target))
    if rc:
        raise MediaError("mount", f"the data partition {part} could not be mounted read-only (status {rc})",
                         fix="Check the USB on another computer. The data partition must be FAT32.")
    return target


def check_mount(dev):
    row = mounted_data()
    if (not row or row[2] != dev or row[3] != "/" or "-" not in row or
            row[row.index("-") + 1:row.index("-") + 2] != ["vfat"] or
            not {"ro","nodev","nosuid","noexec"}.issubset(row[5].split(","))):
        raise MediaError("mount", "wrong Recovery partition or mount flags")
    return row[0]


def unmount_data(busybox="/bin/busybox"):
    try:
        if mounted_data():
            rc = spawn(busybox, "umount", str(SYS / MOUNT.lstrip("/")))
            if rc or mounted_data():
                raise MediaError("unmount", "cannot release the previous Recovery USB",
                                 fix="Do not remove it while busy. Retry after the reader exits.")
    except OSError as exc:
        raise MediaError("unmount", f"cannot check or release the Recovery USB: {exc}") from exc


# ---------------------------------------------------------- verification --

def parse_chunklist(data):
    """Apple chunklist v1 (macrecovery.py layout): header, (size, SHA-256)
    entries, 256-byte RSA signature."""
    if len(data) < 0x24 or data[:4] != b"CNKL":
        raise MediaError("bad-chunklist", "BaseSystem.chunklist is not a chunklist")
    hsize, version, method, sigmethod, _pad, count, coff, soff = struct.unpack_from("<IBBBBQQQ", data, 4)
    if (hsize, version, method) != (0x24, 1, 1) or sigmethod not in (1, 2) or not count or coff != 0x24 or \
            soff != coff + 36 * count or len(data) != soff + 256:
        raise MediaError("bad-chunklist", "BaseSystem.chunklist has an unexpected layout")
    return [struct.unpack_from("<I32s", data, coff + 36 * i) for i in range(count)]


def chunklist_signed(data, modulus):
    """RSA PKCS#1 v1.5 / SHA-256 signature of an Apple chunklist (signature
    method 1). Layout as checked by parse_chunklist()."""
    count, coff, soff = struct.unpack_from("<QQQ", data, 12)
    if data[10] != 1 or len(data) != soff + 256:
        return False
    digest = hashlib.sha256(data[:soff]).digest()
    em = b"\x00\x01" + b"\xff" * (256 - 3 - len(PKCS1_SHA256) - 32) + b"\x00" + PKCS1_SHA256 + digest
    sig = int.from_bytes(data[soff:soff + 256], "little")
    return sig < modulus and pow(sig, 65537, modulus) == int.from_bytes(em, "big")


def verify_recovery(folder, build=BUILD_21G83, progress=None):
    """Returns (dmg path, chunklist path, open DMG fd, identity). The fd stays
    open: the caller keeps it until the reader has the medium, and checks the
    identity again before the start."""
    folder = Path(folder)
    dmg, cnk = folder / "BaseSystem.dmg", folder / "BaseSystem.chunklist"
    for p in (cnk, dmg):
        if not p.exists():
            raise MediaError("missing", f"{p.name} is missing", path=f"{FOLDER}/{p.name} on the {DATA_LABEL} partition",
                             fix=f"On another computer copy {p.name} for {build['product']} into the folder "
                                 f"{FOLDER} of the {DATA_LABEL} partition, then choose 'Check again'.")
        st = os.lstat(p)
        if not stat.S_ISREG(st.st_mode):
            raise MediaError("type", f"{p.name} is not a regular file", path=str(p))
    # A real 21G83 list is 2560 bytes. Do not pull a large unrelated file
    # into the initramfs heap. Allow signed lists of other builds for diagnosis.
    with cnk.open("rb") as fp:
        data = fp.read(65537)
    if len(data) > 65536:
        raise MediaError("bad-chunklist", "BaseSystem.chunklist exceeds the supported size")
    chunks = parse_chunklist(data)
    if not chunklist_signed(data, build["rsa_n"]):
        raise MediaError("signature", "BaseSystem.chunklist does not carry a valid Apple signature",
                         path=f"{FOLDER}/BaseSystem.chunklist on the {DATA_LABEL} partition",
                         fix="The file is damaged or not from Apple; copy the original again.")
    if len(data) != build["chunklist_bytes"] or hashlib.sha256(data).hexdigest() != build["chunklist_sha256"]:
        raise MediaError("build", f"BaseSystem.chunklist is a signed chunklist of another build, not {build['product']}",
                         fix="Use the Recovery files of exactly this build.")
    fd = os.open(dmg, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW)
    try:
        st = os.fstat(fd)
        if st.st_size != build["dmg_bytes"]:
            raise MediaError("build", f"BaseSystem.dmg has {st.st_size} bytes, {build['product']} has "
                             f"{build['dmg_bytes']}", fix="Use the Recovery files of exactly this build.")
        if sum(size for size, _ in chunks) != st.st_size:
            raise MediaError("build", "the chunklist does not cover BaseSystem.dmg")
        whole, at = hashlib.sha256(), 0
        for i, (size, want) in enumerate(chunks):
            buf = bytearray()
            while len(buf) < size:
                try:
                    got = os.pread(fd, size - len(buf), at + len(buf))
                except OSError as exc:
                    raise MediaError("read", f"reading BaseSystem.dmg failed at byte {at + len(buf)} "
                                     f"({os.strerror(exc.errno)})", fix="Check the USB and choose 'Check again'.")
                if not got:
                    raise MediaError("read", f"BaseSystem.dmg ended early at byte {at + len(buf)}")
                buf += got
            if hashlib.sha256(buf).digest() != want:
                raise MediaError("chunk", f"BaseSystem.dmg chunk {i + 1} of {len(chunks)} does not match the chunklist",
                                 fix="The file is damaged or incomplete; copy it again.")
            whole.update(buf)
            at += size
            if progress:
                progress(at, st.st_size)
        if whole.hexdigest() != build["dmg_sha256"]:
            raise MediaError("build", f"BaseSystem.dmg is not {build['product']}")
        identity = (st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns)
        return dmg, cnk, fd, identity
    except BaseException:
        os.close(fd)
        raise


def unchanged(fd, path, identity):
    """The verified file is still the file at its path, unmodified."""
    try:
        a, b = os.fstat(fd), os.stat(path)
    except OSError:
        return False
    return (a.st_dev, a.st_ino, a.st_size, a.st_mtime_ns, a.st_ctime_ns) == identity and \
        (b.st_dev, b.st_ino) == identity[:2]


B64 = {c: i for i, c in enumerate(b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/")}


def b64decode(text):
    """Strict base64 (plist <data>), whitespace ignored."""
    s = bytes(c for c in text if c not in b" \t\r\n")
    if len(s) % 4:
        raise MediaError("build", "malformed plist data")
    out = bytearray()
    for i in range(0, len(s), 4):
        q = s[i:i + 4]
        pad = q.count(b"=")
        if pad > 2 or (pad and i + 4 != len(s)) or b"=" in q[:4 - pad]:
            raise MediaError("build", "malformed plist data")
        try:
            v = 0
            for c in q[:4 - pad]:
                v = v << 6 | B64[c]
        except KeyError:
            raise MediaError("build", "malformed plist data") from None
        v <<= 6 * pad
        out += v.to_bytes(3, "big")[:3 - pad]
    return bytes(out)


def blkx_data(plist, index, name):
    """Data of blkx entry `index` of the UDIF resource plist, which must be
    called `name`. A narrow reader for Apple's fixed XML layout, enough for a
    file whose every byte is already pinned by its SHA-256."""
    m = re.search(rb"<key>blkx</key>\s*<array>(.*?)</array>", plist, re.S)
    if not m:
        raise MediaError("build", "BaseSystem.dmg has no blkx table")
    entries = re.findall(rb"<dict>(.*?)</dict>", m.group(1), re.S)
    if len(entries) <= index:
        raise MediaError("build", "BaseSystem.dmg has an unexpected partition layout")
    e = entries[index]
    names = re.findall(rb"<key>Name</key>\s*<string>([^<]*)</string>", e)
    datas = re.findall(rb"<key>Data</key>\s*<data>([^<]*)</data>", e)
    if names != [name.encode()] or len(datas) != 1:
        raise MediaError("build", "BaseSystem.dmg has an unexpected partition layout")
    return b64decode(datas[0])


def build_map(fd, build=BUILD_21G83):
    """recovery_map.build() without the host project tree: UDIF koly footer,
    blkx plist, partition 5 mish run table -> XNUMAP01 runs, pinned digest."""
    size = os.fstat(fd).st_size
    footer = os.pread(fd, 512, size - 512)
    if len(footer) != 512:
        raise MediaError("read", "short read of the Recovery image footer")
    at, n = struct.unpack_from(">QQ", footer, 216)
    if footer[:4] != b"koly" or (at, n) != build["udif"]:
        raise MediaError("build", "BaseSystem.dmg has an unexpected UDIF footer")
    plist = os.pread(fd, n, at)
    if len(plist) != n:
        raise MediaError("read", "short read of the Recovery partition list")
    blk = blkx_data(plist, build["partition"], "disk image (Apple_HFS : 5)")
    if blk[:4] != b"mish" or struct.unpack_from(">QQQ", blk, 8) != (409640, build["sectors"], 0) or \
            struct.unpack_from(">I", blk, 200)[0] != build["runs"]:
        raise MediaError("build", "unexpected run index")
    rows = list(struct.iter_unpack(">IIQQQQ", blk[204:]))
    if len(rows) != build["runs"] or rows[-1] != (0xffffffff, 0, build["sectors"], 0, build["physical_end"], 0):
        raise MediaError("build", "unexpected run table end")
    data = bytearray(b"XNUMAP01")
    logical, physical = 0, build["first_physical"]
    for kind, reserved, start, count, off, packed in rows[:-1]:
        if (start, off) != (logical, physical) or reserved or not count or kind not in (1, 2, 0x80000005):
            raise MediaError("build", "invalid or non-contiguous run")
        data += struct.pack("<III", kind, count * 512, packed)
        logical += count
        physical += packed
    if logical * 512 != build["hfs_bytes"] or physical != build["physical_end"]:
        raise MediaError("build", "partition bounds")
    if hashlib.sha256(data).hexdigest() != build["map_sha256"]:
        raise MediaError("build", "the projection map is not the approved one")
    return bytes(data)


USB_SETTLE_S = 15      # USB mass storage appears asynchronously after boot


def settled_data_partition(limit=USB_SETTLE_S):
    """find_data_partition(), waiting while the boot USB is not yet
    registered, at most until `limit` seconds of system uptime."""
    while True:
        try:
            return find_data_partition()
        except MediaError as exc:
            if exc.kind not in ("no-usb", "no-data") or time.clock_gettime(time.CLOCK_BOOTTIME) >= limit:
                raise
        time.sleep(0.25)


def recovery_media(progress=None, build=BUILD_21G83):
    """Everything the Recovery reader needs, checked. Returns a dict."""
    unmount_data()
    fd = None
    ready = False
    try:
        t0 = time.monotonic()
        disk, part = settled_data_partition()
        identity = media_device(disk, part)
        mnt = mount_data(part)
        mount_id = check_mount(identity[1])
        if media_device(disk, part) != identity:
            raise MediaError("changed", "the Recovery USB changed while mounting")
        t1 = time.monotonic()
        dmg, cnk, fd, ident = verify_recovery(mnt / FOLDER, build, progress)
        t2 = time.monotonic()
        runs = build_map(fd, build)
        out = SYS / "run/xnufusion/21G83.map"
        tmp = out.with_suffix(".new")
        with open(tmp, "wb") as f:
            f.write(runs)
        os.chmod(tmp, 0o400)
        os.replace(tmp, out)

        def current():
            try:
                return (media_device(disk, part) == identity and
                        check_mount(identity[1]) == mount_id and
                        find_data_partition() == (disk, part) and
                        unchanged(fd, dmg, ident))
            except (OSError, MediaError):
                return False

        if not current():
            raise MediaError("changed", "the Recovery USB changed during the check")
        result = dict(disk=disk, partition=part, dmg=str(dmg), map=str(out), fd=fd,
                      identity=ident, unchanged=current,
                      seconds=dict(find_and_mount=round(t1 - t0, 3), verify=round(t2 - t1, 3),
                                   map=round(time.monotonic() - t2, 3)))
        ready = True
        return result
    except (OSError, struct.error) as exc:
        raise MediaError("read", f"Recovery media check failed: {exc}",
                         fix="Check the USB and choose Check again.") from exc
    finally:
        if not ready:
            try:
                if fd is not None:
                    os.close(fd)
            finally:
                unmount_data()


# ---------------------------------------------------------------- console --

def say(text=""):
    try:
        print(text, file=sys.stderr, flush=True)
    except (OSError, ValueError):
        pass


def ask(prompt):
    """Enter is an empty choice. Only EOF or loss returns None."""
    say(prompt)
    try:
        line = sys.stdin.readline()
    except (OSError, ValueError):
        return None
    return line.strip().lower() if line else None


def kernel_log(lines=40):
    try:
        fd = os.open(SYS / "dev/kmsg", os.O_RDONLY | os.O_NONBLOCK | os.O_CLOEXEC)
    except OSError as exc:
        return [f"(kernel log unavailable: {exc})"]
    out = []
    try:
        while True:
            try:
                rec = os.read(fd, 8192)
            except BlockingIOError:
                break
            except OSError as exc:
                if exc.errno == errno.EPIPE:
                    continue        # overwritten record
                break
            if not rec:
                break
            head, _, text = rec.decode(errors="replace").partition(";")
            out.append(text.split("\n", 1)[0])
    finally:
        os.close(fd)
    return out[-lines:]


EV_KEY, EV_SYN, SYN_REPORT, KEY_ESC = 1, 0, 0, 1
EVENT = struct.Struct("llHHi")


def input_devices():
    out = []
    base = SYS / "sys/class/input"
    for e in sorted(base.glob("event*")) if base.is_dir() else []:
        try:
            name = (e / "device/name").read_text().strip()
        except OSError:
            name = "?"
        try:
            path = os.path.realpath(e / "device")
        except OSError:
            path = ""
        out.append((e.name, name, "USB" if "/usb" in path else "serio" if "serio" in path else "other"))
    return out


def keyboard_test(seconds=30):
    """Reports the first complete key events (up to SYN_REPORT) per device.
    Esc on any keyboard ends the test."""
    devs = input_devices()
    if not devs:
        say("No input devices are registered by Linux.")
        return False
    fds = {}
    for ev, name, bus in devs:
        try:
            fds[os.open(SYS / "dev/input" / ev, os.O_RDONLY | os.O_NONBLOCK | os.O_CLOEXEC)] = (ev, name, bus)
        except OSError as exc:
            say(f"  {ev} {name} ({bus}): cannot open ({exc.strerror})")
    say(f"Keyboard test: press A on each keyboard. Esc ends ({seconds} s).")
    pending, seen, dropped, end = {}, set(), set(), time.monotonic() + seconds
    try:
        while fds and time.monotonic() < end:
            r, _, _ = select.select(list(fds), [], [], max(end - time.monotonic(), 0))
            for fd in r:
                try:
                    data = os.read(fd, EVENT.size * 64)
                except BlockingIOError:
                    continue
                except OSError:
                    say(f"  {fds[fd][0]} removed")
                    os.close(fd)
                    del fds[fd]
                    continue
                if not data:
                    os.close(fd)
                    del fds[fd]
                    continue
                for i in range(0, len(data) - EVENT.size + 1, EVENT.size):
                    _, _, typ, code, value = EVENT.unpack_from(data, i)
                    if typ == EV_SYN and code == 3:  # SYN_DROPPED
                        pending.pop(fd, None)
                        dropped.add(fd)
                    elif fd in dropped:
                        # Lost input: discard through the next synchronization.
                        if typ == EV_SYN and code == SYN_REPORT:
                            dropped.remove(fd)
                    elif typ == EV_KEY and value == 1 and code in (30, KEY_ESC):
                        pending.setdefault(fd, []).append(code)
                    elif typ == EV_SYN and code == SYN_REPORT and pending.get(fd):
                        ev, name, bus = fds[fd]
                        for k in pending.pop(fd):
                            say(f"  key {k:3} from {name} ({bus}, {ev})")
                            if k == 30:  # Linux KEY_A, never BTN_LEFT or KEY_POWER
                                seen.add((ev, bus))
                            if k == KEY_ESC:
                                end = 0
    finally:
        for fd in fds:
            os.close(fd)
    usb = any(bus == "USB" for _, bus in seen)
    say("Result: " + ("key input received from a USB keyboard." if usb else
                      "key input received, but not from USB." if seen else "no key input received."))
    return usb


def cooked(fd=0):
    """Line editing and echo for the console; returns the previous mode."""
    import termios
    try:
        saved = termios.tcgetattr(fd)
    except termios.error:
        return None
    a = list(saved)
    a[0] |= termios.ICRNL
    a[1] |= termios.OPOST | termios.ONLCR
    a[3] |= termios.ICANON | termios.ECHO | termios.ECHOE
    a[3] &= ~termios.ISIG
    # Do not strand PID 1 on Ctrl-D. A true hangup still returns EOF.
    a[6] = list(saved[6])
    a[6][termios.VEOF] = b"\0"
    termios.tcsetattr(fd, termios.TCSANOW, a)
    return saved


def console(reason=None, retry=None, mode="diagnostics"):
    """The platform console. retry() is called for 'Check again'; when it
    returns a value the console returns it. Without retry the console only
    returns on EOF or a confirmed restart or power off."""
    import termios
    saved = cooked()
    try:
        return _console(reason, retry, mode)
    finally:
        if saved is not None:
            try:
                termios.tcsetattr(0, termios.TCSANOW, saved)
            except (termios.error, OSError):
                pass


def quiet_kernel_console():
    """Once the menu is up, routine kernel lines (USB enumeration and the
    like) stop landing in the middle of the prompt: the console log level
    drops to warnings and errors (4) and ignore_loglevel, which the
    Diagnostics entry sets for an early, complete screen log, is cleared at
    run time. Nothing is lost: every line stays in the kernel log ("l").
    Returns what was changed, for the screen and the kernel log."""
    done = []
    for path, value in (("sys/module/printk/parameters/ignore_loglevel", "N"),
                        ("proc/sys/kernel/printk", "4")):
        try:
            with open(SYS / path, "w") as f:
                f.write(value + "\n")
            done.append(path)
        except OSError:
            pass
    return done


def _console(reason, retry, mode):
    if quiet_kernel_console():
        say("Kernel messages below warning level now go to the kernel log (l).")
    say()
    say("XNU Fusion platform console" + (" (Diagnostics)" if mode == "diagnostics" else ""))
    say("This is the Linux platform console of XNU Fusion, not macOS Terminal.")
    say(f"Linux {os.uname().release}")
    if reason:
        say()
        for line in reason.lines():
            say(line)
    while True:
        say()
        say("  r  Check the Recovery USB again" if retry else "  m  Check the Recovery USB (read-only)")
        say("  d  Storage devices")
        say("  l  Kernel log (last 40 lines)")
        say("  k  Keyboard test")
        say("  s  Restart        p  Power off")
        c = ask("Choice:")
        if c == "r" and retry:
            try:
                return retry()
            except MediaError as exc:
                for line in exc.lines():
                    say(line)
        elif c == "m" and not retry:
            try:
                media = recovery_media(progress=None)
                os.close(media["fd"])
                unmount_data()
                say(f"Recovery USB ready: {media['dmg']} ({media['seconds']})")
            except MediaError as exc:
                for line in exc.lines():
                    say(line)
        elif c == "d":
            try:
                devices = block_devices()
            except OSError as exc:
                say(f"Storage changed: {exc}")
                continue
            for disk, parts in devices.items():
                say(describe(disk))
                for p in parts:
                    say("   " + describe(p))
        elif c == "l":
            for line in kernel_log():
                say("  " + line)
        elif c == "k":
            keyboard_test()
            try:
                import termios
                termios.tcflush(0, termios.TCIFLUSH)   # the same keys also reached the VT
            except Exception:
                pass
        elif c in ("s", "p"):
            if ask("Type yes to " + ("restart" if c == "s" else "power off") + ":") == "yes":
                return "restart" if c == "s" else "poweroff"
        elif c is None:
            return None          # terminal closed
