#!/usr/bin/env python3
"""Check the exact staging tree for an explicitly selected Nova composition."""
import argparse
import hashlib
import json
import os
import re
import shutil
from pathlib import Path
import stat
import subprocess
import sys
from contextlib import ExitStack, contextmanager
import ctypes
import mmap

# The opaque vendor image and the historical Linux root belong to the local
# foundation profile only. An inventory of non-free packages is not a license grant.
PRIVATE = {
    "README.txt": (443, "12dff2b6c6787a649f6100871ecab2960ffde9fe2569b2949cef1c478509122b"),
    "boot/grub/grub.cfg": (264, "84b6028b436ac03ee77d9c087ada240fd790140024019b7dd15002a5608ce603"),
    "boot/vmlinuz": (17670656, "5e5946ac155d35a2427b05be7f0a58e1e008b2c576e4e1b03d3ebe9076d20040"),
    "firmware.squashfs": (513662976, "444c1c10a3a3321526819cb2c399198d1b604a29182b8dd3e4e823cc1ba237b0"),
}
INIT = "boot/initramfs.cpio.zst"
PAYLOAD = "boot/xnu-firmware.cpio"
# Canonical content and permissions of *both* newc archives in the retained
# private foundation initramfs, identified independently in BOOT_ARCHIVES.
PRIVATE_INIT = "4de219c0b574ed26da1fa6f18de3b374ef171b834ecd9a1634048dde19c43167"
MAX_INIT = 176 * 1024 * 1024
DIR_FLAGS = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW

def require(condition, message):
    if not condition:
        raise ValueError(message)

@contextmanager
def directory(path):
    # openat-style traversal prevents an intermediate symlink from redirecting reads.
    path = Path(path).absolute()
    require(".." not in path.parts, "parent traversal in stage path")
    with ExitStack() as stack:
        fd = os.open(path.anchor, DIR_FLAGS)
        stack.callback(os.close, fd)
        for part in path.parts[1:]:
            fd = os.open(part, DIR_FLAGS, dir_fd=fd)
            stack.callback(os.close, fd)
        yield fd

@contextmanager
def member_fd(parent, name):
    # O_PATH inspects the inode without opening a staged device or FIFO.
    # Reopen that same inspected regular inode, even if the name is replaced.
    token = os.open(name, os.O_PATH | os.O_NOFOLLOW, dir_fd=parent)
    try:
        require(stat.S_ISREG(os.fstat(token).st_mode), "expected regular staging file: " + name)
        with open(f"/proc/self/fd/{token}", "rb") as stream:
            yield stream.fileno()
    finally:
        os.close(token)

def exact(stream, size):
    data = stream.read(size)
    require(len(data) == size, "truncated newc")
    return data

def init_inventory(raw):
    """Read both concatenated Linux archives including nodes, contents and padding."""
    digest = hashlib.sha256()
    consumed = 0
    seen = set()
    for archive in range(2):
        while True:
            header = exact(raw, 110)
            require(header[:6] == b"070701" and re.fullmatch(b"[0-9A-Fa-f]{104}", header[6:]), "expected a newc header")
            fields = [int(header[p:p+8], 16) for p in range(6, 110, 8)]
            _, mode, uid, gid, links, _, length, _, _, rmajor, rminor, namelen, check = fields
            require(0 < namelen <= 4096 and check == 0 and uid == gid == 0 and
                    consumed + length + namelen + 120 <= MAX_INIT, "invalid newc metadata")
            name = exact(raw, namelen)
            require(name[-1:] == b"\0" and b"\0" not in name[:-1], "invalid newc name")
            padding = (-(110 + namelen)) % 4
            require(exact(raw, padding) == bytes(padding), "nonzero name padding")
            consumed += 110 + namelen + padding
            if name == b"TRAILER!!!\0":
                require(not length and not mode and links == 1, "invalid newc trailer")
                padding = (-consumed) % 512
                require(exact(raw, padding) == bytes(padding), "nonzero archive padding")
                consumed += padding
                break
            path = os.fsdecode(name[:-1])
            require(path == "." or not any(s in ("", ".", "..") for s in path.split("/")),
                    "ambiguous newc path")
            require(path not in seen, "duplicate newc member")
            seen.add(path)
            # No hard-linked file data in this specific foundation profile.
            require(stat.S_ISDIR(mode) or links == 1, "unexpected hardlink")
            require((not archive and (stat.S_ISDIR(mode) or stat.S_ISREG(mode) or stat.S_ISLNK(mode))) or
                    (archive and stat.S_ISCHR(mode)), "unexpected member type")
            require(not (stat.S_ISDIR(mode) or stat.S_ISCHR(mode)) or length == 0, "data on node")
            member_hash = hashlib.sha256()
            left = length
            while left:
                chunk = exact(raw, min(left, 1024*1024))
                left -= len(chunk)
                member_hash.update(chunk)
            padding = (-length) % 4
            require(exact(raw, padding) == bytes(padding), "nonzero data padding")
            consumed += length + padding
            row = [archive, path, mode, rmajor, rminor, length, member_hash.hexdigest()]
            digest.update((json.dumps(row, separators=(",", ":")) + "\n").encode())
    require(not raw.read(1), "unconsumed initramfs data")
    return digest.hexdigest(), len(seen)

def compressed_inventory(file):
    # The decompressor transparently skips zstd metadata frames. Require exactly
    # one regular frame so otherwise invisible extra data cannot enter an image.
    lib = ctypes.CDLL("libzstd.so.1")
    lib.ZSTD_findFrameCompressedSize.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
    lib.ZSTD_findFrameCompressedSize.restype = ctypes.c_size_t
    with mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_COPY) as mapped:
        require(mapped[:4] == bytes.fromhex("28b52ffd"), "unexpected zstd frame")
        extent = lib.ZSTD_findFrameCompressedSize(ctypes.addressof(ctypes.c_char.from_buffer(mapped)), len(mapped))
        require(extent == len(mapped), "extra, skipped or malformed zstd frame")
    with subprocess.Popen(["zstd", "-dcq"], stdin=file, stdout=subprocess.PIPE) as proc:
        try:
            result = init_inventory(proc.stdout)
        finally:
            proc.stdout.close()
        require(proc.wait() == 0, "zstd rejected initramfs")
    return result

def public_record(workspace):
    from fusion_inputs import manifest_data, public_payload_record
    _, record = public_payload_record(workspace, manifest_data(workspace))
    return record

def verify(stage, profile, destination=None, assembled_init=None, *, workspace=None):
    if profile == "public":
        record = public_record(workspace or Path(__file__).resolve().parents[2])
        catalog = {PAYLOAD: (record["archive_bytes"], record["archive_sha256"])}
    else:
        catalog = PRIVATE
    require(profile in ("public", "private-foundation"), "unknown composition")
    paths = set(catalog)
    if profile == "private-foundation" and assembled_init is None:
        paths.add(INIT)
    if assembled_init is not None:
        require(profile == "private-foundation" and destination is not None, "invalid replacement initramfs")
    dirs = {str(p) for rel in paths for p in Path(rel).parents if str(p) != "."}
    result = {}
    with ExitStack() as stack:
        root = stack.enter_context(directory(stage))
        out = None
        # A snapshot is a fresh child of a caller-owned private build directory.
        # On failure only that newly created child is removed. The source tree
        # is never handed to GRUB after checking it.
        cleanup = ExitStack()
        if destination is not None:
            require(destination.name not in ("", ".", ".."), "invalid snapshot name")
            parent = stack.enter_context(directory(destination.parent))
            require(not (os.fstat(parent).st_mode & 0o077) and
                    os.fstat(parent).st_uid == os.geteuid(), "expected a private snapshot parent")
            stack.enter_context(cleanup)
            os.mkdir(destination.name, 0o700, dir_fd=parent)
            cleanup.callback(shutil.rmtree, destination.name, dir_fd=parent)
            out = os.open(destination.name, DIR_FLAGS, dir_fd=parent)
            stack.callback(os.close, out)

        def read_member(src, rel, outdir):
            name = Path(rel).name
            regular = os.fstat(src)
            require(stat.S_ISREG(regular.st_mode), "nonregular member: " + rel)
            size = regular.st_size
            if rel == INIT:
                require(0 < size <= MAX_INIT, "oversized initramfs")
            else:
                require(size == catalog[rel][0], "wrong member size: " + rel)
            dst = None
            if outdir is not None:
                dst = stack.enter_context(os.fdopen(os.open(name, os.O_RDWR | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=outdir), "w+b"))
            sha = hashlib.sha256()
            public_bytes = bytearray()
            with os.fdopen(src, "rb", closefd=False) as f:
                remain = size
                while remain:
                    chunk = exact(f, min(1024*1024, remain))
                    remain -= len(chunk)
                    sha.update(chunk)
                    if dst:
                        dst.write(chunk)
                    if rel == PAYLOAD:
                        public_bytes.extend(chunk)
                require(not f.read(1), "stage member changed size")
                if rel == INIT:
                    # When composing, the snapshot is the exact stream GRUB will use.
                    checked = dst or f
                    checked.seek(0)
                    tree_hash, count = compressed_inventory(checked)
                    require(tree_hash == PRIVATE_INIT, "unapproved private initramfs inventory")
                    result["private_initramfs_members"] = count
                else:
                    require(sha.hexdigest() == catalog[rel][1], "unapproved bytes: " + rel)
                    if rel == PAYLOAD:
                        from fusion_inputs import validate_xnu_archive
                        validate_xnu_archive(bytes(public_bytes), record)
            result[rel] = sha.hexdigest()

        def visit(fd, prefix, outdir):
            for name in sorted(os.listdir(fd)):
                rel = prefix + name
                if rel in dirs:
                    child = os.open(name, DIR_FLAGS, dir_fd=fd)
                    stack.callback(os.close, child)
                    dest_child = None
                    if outdir is not None:
                        os.mkdir(name, 0o700, dir_fd=outdir)
                        dest_child = os.open(name, DIR_FLAGS, dir_fd=outdir)
                        stack.callback(os.close, dest_child)
                    visit(child, rel + "/", dest_child)
                else:
                    require(rel in paths, "unapproved staging member: " + rel)
                    with member_fd(fd, name) as src:
                        read_member(src, rel, outdir)
        visit(root, "", out)
        require(paths <= result.keys(), "missing required staging members")
        if assembled_init is not None:
            with directory(assembled_init.parent) as parent:
                with member_fd(parent, assembled_init.name) as src:
                    boot = os.open("boot", DIR_FLAGS, dir_fd=out)
                    try:
                        read_member(src, INIT, boot)
                    finally:
                        os.close(boot)
        cleanup.pop_all()
    return result

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("stage", type=Path)
    ap.add_argument("--private-foundation", action="store_true", help="inspect historical local inputs only")
    ap.add_argument("--snapshot", type=Path, help="copy approved files to a new child of a private build directory")
    ap.add_argument("--assembled-initramfs", type=Path)
    a = ap.parse_args()
    profile = "private-foundation" if a.private_foundation else "public"
    try:
        print(json.dumps({"profile":profile, "members":verify(a.stage, profile, a.snapshot, a.assembled_initramfs)}, indent=2))
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        ap.exit(1, "Stage verification failed: " + str(exc) + "\n")
