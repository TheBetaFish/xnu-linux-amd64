#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""XNU Fusion USB image: the unchanged bootable ISO plus one FAT32 data area.

Claude (Anthropic), Astra 1 candidate. Works on regular files only. It never
opens a device, never writes a disk, never asks which disk to use: the owner
writes the finished image file to the USB stick himself, after checking the
stick's identity (see HANDOFF.md).

  make-usb-image.py ISO FAT_MIB OUTPUT_IMAGE [TARGET_BYTES LOGICAL_SECTOR]

The output is compact: ISO, FAT, alignment and both GPT copies. Optional
target geometry checks that it fits, without padding it to the USB capacity.
The owner must check the real device before writing. On a larger device,
copy every image byte, then relocate the backup GPT to that device's end
and verify the tables again. This recipe only produces the regular file.

The ISO (grub-mkrescue/xorriso hybrid: protective MBR 0xEE, GPT with a
separated entry array, APM, El Torito) is copied byte for byte. After its
end, aligned to 1 MiB, a FAT32 file system labelled XNUFUSION is added with
an empty com.apple.recovery.boot folder and a README naming the two files
the owner copies there. Only these sectors change:
  * MBR entry 1 (0xEE) size field, extended to the compact image end;
  * primary GPT header (LBA 1) and one free entry of its entry array;
  * a new backup entry array and backup header at the compact image end.
Every other byte of the ISO is compared before the output is published.
The FAT area is formatted from a separate regular file with mkfs.fat and
mtools (no loop device, no mount, no root).
"""
import hashlib, os, re, shutil, stat, struct, subprocess, sys, tempfile, uuid, zlib
from pathlib import Path

SECTOR = 512
ALIGN = 2048                     # 1 MiB in sectors
MIN_FAT_MIB = 896
# Original 21G83 files, plus allocation rounding and directory growth.
# Check actual free FAT space after mkfs, directory and README creation.
RECOVERY_FREE_BYTES = 653_691_436 + 2_560 + (1 << 20)
BASIC_DATA = uuid.UUID("ebd0a0a2-b9e5-4433-87c0-68b6b72699c7").bytes_le
LABEL = "XNUFUSION"
README = """XNU Fusion Recovery data area (FAT32, label XNUFUSION)

Copy these two files from macOS Monterey 12.5.1 (21G83) Recovery into this
folder, com.apple.recovery.boot, keeping their names:

  BaseSystem.dmg        653691436 bytes
  BaseSystem.chunklist       2560 bytes

Choose XNU Fusion Diagnostics and press m to check the two files offline.
Recovery can start only when this medium also carries its reviewed
kernel/module pair and combined display reader. Checking files or selecting
a boot entry does not authorize writing to another disk.
"""


def fail(msg):
    raise SystemExit(f"make-usb-image: {msg}")


def regular_input(path):
    st = os.stat(path)
    if not stat.S_ISREG(st.st_mode):
        fail(f"{path} is not a regular file")
    return st.st_size


def new_output(path):
    p = Path(path)
    if p.exists() or p.is_symlink():
        fail(f"{p} exists; give a new file name")
    if str(p.resolve()).startswith(("/dev/", "/sys/", "/proc/")):
        fail("the output must be a regular file, not a device")
    if not p.parent.is_dir():
        fail(f"{p.parent} is not a directory")
    return p


def gpt_header(raw):
    h = struct.unpack_from("<8sIIIIQQQQ16sQIII", raw)
    names = ("sig", "rev", "hsize", "hcrc", "res", "cur", "alt", "first", "last", "guid",
             "entries", "count", "esize", "ecrc")
    return dict(zip(names, h))


def pack_header(h):
    def raw(crc):
        return struct.pack("<8sIIIIQQQQ16sQIII", h["sig"], h["rev"], h["hsize"], crc, 0, h["cur"], h["alt"],
                           h["first"], h["last"], h["guid"], h["entries"], h["count"], h["esize"], h["ecrc"])
    body = raw(0)
    return raw(zlib.crc32(body[:h["hsize"]])) + bytes(SECTOR - len(body))


def read_gpt(f):
    f.seek(SECTOR)
    h = gpt_header(f.read(SECTOR))
    if h["sig"] != b"EFI PART" or h["hsize"] != 92 or h["esize"] != 128 or h["cur"] != 1:
        fail("the ISO has no usable primary GPT")
    f.seek(SECTOR)
    raw = bytearray(f.read(92))
    crc = h["hcrc"]
    raw[16:20] = b"\0\0\0\0"
    if zlib.crc32(raw) != crc:
        fail("primary GPT header checksum")
    f.seek(h["entries"] * SECTOR)
    arr = bytearray(f.read(h["count"] * 128))
    if zlib.crc32(arr) != h["ecrc"]:
        fail("primary GPT entry checksum")
    return h, arr


def check_recovery_space(listing):
    values = re.findall(r"^\s*([0-9][0-9 ]*) bytes free\s*$", listing, re.M)
    if len(values) != 1:
        fail("cannot determine formatted FAT free space")
    free = int(values[0].replace(" ", ""))
    if free < RECOVERY_FREE_BYTES:
        fail(f"formatted FAT has {free} free bytes; Recovery needs {RECOVERY_FREE_BYTES}")
    return free


def fat_area(sectors, workdir):
    img = Path(workdir) / "data.fat"
    with open(img, "wb") as f:
        f.truncate(sectors * SECTOR)
    run = lambda *a: subprocess.run(a, check=True, capture_output=True,
                                  env=dict(os.environ, MTOOLS_SKIP_CHECK="1", LC_ALL="C"))
    run("mkfs.fat", "-F", "32", "-n", LABEL, "-i", "58554e46", "-S", "512", str(img))
    readme = Path(workdir) / "README.TXT"
    readme.write_text(README)
    run("mmd", "-i", str(img), "::com.apple.recovery.boot")
    run("mcopy", "-i", str(img), str(readme), "::com.apple.recovery.boot/README.TXT")
    listing = run("mdir", "-i", str(img), "::com.apple.recovery.boot").stdout.decode("ascii")
    check_recovery_space(listing)
    return img


def image_sectors(minimum, target_bytes=None, logical_sector=None):
    compact = -(-minimum // ALIGN) * ALIGN
    if target_bytes is None and logical_sector is None:
        return compact
    if str(logical_sector) != "512" or not str(target_bytes).isdecimal():
        fail("exact byte capacity and 512-byte logical sectors required")
    sectors, remainder = divmod(int(target_bytes), SECTOR)
    if remainder or sectors < minimum:
        fail("unaligned or insufficient device capacity")
    # Only optional final alignment padding may be shortened to fit a target.
    return min(compact, sectors)


def verify_headers(path, expected, arr, total):
    if path.stat().st_size != total * SECTOR:
        fail("image length")
    with path.open("rb") as f:
        primary, entries = read_gpt(f)
        if primary != gpt_header(pack_header(expected)) or entries != arr:
            fail("primary GPT readback")
        f.seek((total - 1) * SECTOR)
        secondary = dict(expected, cur=total-1, alt=1, entries=expected["last"]+1)
        if f.read(SECTOR) != pack_header(secondary):
            fail("backup GPT readback")
        f.seek(secondary["entries"] * SECTOR)
        if f.read(len(arr)) != arr:
            fail("backup entries readback")


def main(iso, fat_mib, output, target_bytes=None, logical_sector=None):
    iso_bytes = regular_input(iso)
    out = new_output(output)
    if iso_bytes % SECTOR:
        fail("ISO size is not a multiple of 512")
    fat_sectors = int(fat_mib) * 2048
    if fat_sectors < MIN_FAT_MIB * 2048:
        fail(f"the data area needs at least {MIN_FAT_MIB} MiB (BaseSystem.dmg is 624 MiB)")
    iso_sectors = iso_bytes // SECTOR
    with open(iso, "rb") as f:
        mbr = f.read(SECTOR)
        h, arr = read_gpt(f)
    if mbr[510:512] != b"\x55\xaa" or mbr[446 + 4] != 0xEE or any(mbr[462:510]):
        fail("expected one protective MBR entry (0xEE), as written by grub-mkrescue")
    if h["alt"] != iso_sectors - 1:
        fail("the backup GPT is not at the end of the ISO")
    free = [i for i in range(h["count"]) if not any(arr[i * 128:i * 128 + 16])]
    used = [struct.unpack_from("<QQ", arr, i * 128 + 32) for i in range(h["count"]) if i not in free]
    if not free:
        fail("no free GPT entry")
    if free[0] != 4:
        # boot/grub.cfg reads the GUID of (disk,gpt5); grub-mkrescue uses 1..4.
        fail(f"the first free GPT entry is {free[0] + 1}, the menu expects 5")
    if any(end >= iso_sectors for _, end in used):
        fail("a GPT partition extends beyond the ISO")
    start = -(-iso_sectors // ALIGN) * ALIGN
    end = start + fat_sectors - 1
    array_sectors = -(-h["count"] * 128 // SECTOR)
    total = end + 1 + array_sectors + 1
    total = image_sectors(total, target_bytes, logical_sector)
    backup_hdr = total - 1
    backup_arr = backup_hdr - array_sectors

    tmp = Path(tempfile.mkdtemp(prefix=".usb-image-", dir=out.parent))
    try:
        part = tmp / "image.partial"
        shutil.copyfile(iso, part)
        fat = fat_area(fat_sectors, tmp)
        i = free[0]
        arr[i * 128:(i + 1) * 128] = (BASIC_DATA + uuid.uuid4().bytes_le + struct.pack("<QQQ", start, end, 0) +
                                      LABEL.encode("utf-16-le").ljust(72, b"\0"))
        h["ecrc"] = zlib.crc32(arr)
        h["alt"], h["last"] = backup_hdr, backup_arr - 1
        primary = pack_header(h)
        backup = dict(h, cur=backup_hdr, alt=1, entries=backup_arr)
        newmbr = bytearray(mbr)
        struct.pack_into("<I", newmbr, 446 + 12, min(total - 1, 0xFFFFFFFF))
        with open(part, "r+b") as f:
            f.truncate(total * SECTOR)
            f.seek(0); f.write(newmbr)
            f.seek(SECTOR); f.write(primary)
            f.seek(h["entries"] * SECTOR); f.write(arr)
            with open(fat, "rb") as src:
                f.seek(start * SECTOR)
                shutil.copyfileobj(src, f, 1 << 20)
            f.seek(backup_arr * SECTOR); f.write(arr.ljust(array_sectors * SECTOR, b"\0"))
            f.seek(backup_hdr * SECTOR); f.write(pack_header(backup))
            f.flush(); os.fsync(f.fileno())
        verify_headers(part, h, arr, total)
        report = compare(iso, part, h, i, start, fat, fat_sectors)
        os.chmod(part, 0o644)
        os.link(part, out)          # refuses an existing name
        os.unlink(part)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    print(f"image   {out}")
    print(f"sectors {total} ({total * SECTOR} bytes)")
    if target_bytes is not None:
        print(f"target  {target_bytes} bytes; compact image fits")
    if target_bytes is None or int(target_bytes) > total * SECTOR:
        print("owner   on a larger device, relocate the backup GPT after writing and verify it")
    guid = uuid.UUID(bytes_le=bytes(arr[i * 128 + 16:i * 128 + 32]))
    print(f"data    GPT entry {i + 1}, LBA {start}..{end}, FAT32 label {LABEL}, partition GUID {guid}")
    print(f"same    {report['same_ranges']}")
    print(f"changed {report['changed']}")
    print(f"sha256  {report['sha256']}")


def compare(iso, image, h, entry, start, fat, fat_sectors):
    """Every ISO byte is unchanged except the declared fields."""
    allowed = [(446 + 12, 446 + 16),                                      # MBR 0xEE size
               (SECTOR, 2 * SECTOR),                                      # primary GPT header
               (h["entries"] * SECTOR + entry * 128, h["entries"] * SECTOR + (entry + 1) * 128)]
    iso_size = os.path.getsize(iso)
    changed = []
    with open(iso, "rb") as a, open(image, "rb") as b:
        at = 0
        while at < iso_size:
            x = a.read(1 << 20)
            y = b.read(len(x))
            if x != y:
                for k in range(len(x)):
                    if x[k] != y[k]:
                        pos = at + k
                        if not any(lo <= pos < hi for lo, hi in allowed):
                            fail(f"unexpected change at ISO byte {pos}")
                        changed.append(pos)
            at += len(x)
        if any(b.read(start * SECTOR - iso_size)):
            fail("gap after the ISO is not zero")
        b.seek(start * SECTOR)
        with open(fat, "rb") as f:
            while True:
                x = f.read(1 << 20)
                if not x:
                    break
                if b.read(len(x)) != x:
                    fail("data area differs from the formatted FAT")
    digest = hashlib.sha256()
    with open(image, "rb") as f:
        for blk in iter(lambda: f.read(1 << 20), b""):
            digest.update(blk)
    spans = sorted({next(f"{lo}-{hi}" for lo, hi in allowed if lo <= p < hi) for p in changed})
    return dict(same_ranges=f"all {iso_size} ISO bytes except {', '.join(spans)}",
                changed=spans, sha256=digest.hexdigest())


if __name__ == "__main__":
    if len(sys.argv) not in (4, 6):
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
