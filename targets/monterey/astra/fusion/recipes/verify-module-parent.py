#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Verify the used inputs of Miko's completed Astra build, without reading media.

The complete original owner manifest is pinned, including its four media
records. The module consumes fourteen files; only those bytes are read here.
This does not requalify or claim fresh verification of the ISO or USB image.
"""
import hashlib
import os
from pathlib import Path
import re
import stat
import sys

PARENT_MANIFEST_SHA256 = "f18367709f49aecb01dbf3848831817c0d8e150e18244c90cd10e1297f2740ed"
REQUIRED = (
    "astra-owner.source", "astra-owner.toolchain", "astra-owner.build-id", "resolved.config",
    "kbuild/.config", "kbuild/vmlinux", "kbuild/arch/x86/boot/bzImage", "kbuild/Module.symvers",
    "kbuild/include/config/kernel.release", "kbuild/include/generated/utsrelease.h",
    "kbuild/include/generated/autoconf.h", "kbuild/scripts/mod/modpost",
    "kbuild/drivers/fki/x86_64/.fki_common.o.cmd",
    "kbuild/drivers/fki/x86_64/.fki_x86_contig.o.cmd",
)
MEDIA = (
    "media/astra-media.sha256", "media/astra-members.json",
    "media/xnu-fusion-astra1-monterey-x86_64.iso", "xnu-fusion-astra1-usb.img",
)


def regular_file(root, name):
    path = root / name
    for part in (path, *path.parents):
        if part == root:
            break
        if part.is_symlink():
            raise ValueError("Symlink in parent input: " + name)
    fd = os.open(path, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW | os.O_NONBLOCK)
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise ValueError("Non-regular parent input: " + name)
    return os.fdopen(fd, "rb")


def verify(root, expected_manifest=PARENT_MANIFEST_SHA256):
    root = Path(root)
    if root.is_symlink() or not root.is_dir():
        raise ValueError("Parent build must be a real directory")
    with regular_file(root, "astra-owner.sha256") as f:
        data = f.read(16385)
    if len(data) > 16384 or hashlib.sha256(data).hexdigest() != expected_manifest:
        raise ValueError("Original complete owner manifest identity changed")
    records = {}
    for line in data.decode("ascii").splitlines():
        m = re.fullmatch(r"([0-9a-f]{64})  ([A-Za-z0-9_./-]+)", line)
        if not m or m[2] in records:
            raise ValueError("Malformed or duplicate owner manifest record")
        records[m[2]] = m[1]
    if set(records) != set(REQUIRED + MEDIA):
        raise ValueError("Owner manifest must name the complete original set of 18 files")
    verified = []
    for name in REQUIRED:
        digest = hashlib.sha256()
        with regular_file(root, name) as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                digest.update(block)
        if digest.hexdigest() != records[name]:
            raise ValueError("Parent module input changed: " + name)
        verified.append(records[name] + "  " + name + "\n")
    return "".join(verified)


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("usage: verify-module-parent.py WORK_DIR [NEW_PARENT_RECEIPT]")
    try:
        receipt = verify(sys.argv[1])
        if len(sys.argv) == 3:
            with open(sys.argv[2], "x") as f:
                f.write(receipt)
        print("MODULE_PARENT_VERIFIED: original 18-record manifest; 14 consumed files; media not reread")
    except (OSError, ValueError, UnicodeError) as e:
        sys.exit("MODULE_PARENT_STOP: " + str(e))
