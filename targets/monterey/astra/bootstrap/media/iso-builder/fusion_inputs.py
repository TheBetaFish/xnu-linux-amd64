"""Pinned JSON and kernel input selection shared by the Nova packaging commands."""
import hashlib
import json
import os
import re
import stat
from pathlib import Path


def receipt(path, digest):
    if not path.is_file():
        raise ValueError(f"expected a regular receipt: {path}")
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != digest:
        raise ValueError(f"receipt SHA256 mismatch: {path}")
    return json.loads(raw)


def payload_record(workspace, manifest, result=None):
    record = (result["kernel"] if result is not None else
              manifest["shared_runtime_next"]["pmap_host_policy"]["shared_kernel_candidate"])
    source = (workspace / record["path"]).resolve()
    if not source.is_relative_to(workspace) or not source.is_file():
        raise ValueError("expected a regular XNU payload inside the workspace")
    if record["bytes"] <= 0 or source.stat().st_size != record["bytes"]:
        raise ValueError("shared XNU payload size differs from its receipt")
    return source, record


# The reviewed public composition is a single record in the Nova manifest.
# Changing MANIFEST.json or a private developer receipt cannot add a public input.
PUBLIC_XNU_RECORD_SHA256 = "5d4c678a61aab36e1754a6dbca9d5a18a34bec3995b77d9cd44321db92be1302"
XNU_MEMBER = "lib/firmware-nova/xnu/kernel-x86_64.macho"


def open_member(root, name):
    """Open an ordinary workspace input without following links in any component."""
    if not isinstance(name, str) or any(x in ("", ".", "..") for x in name.split("/")):
        raise ValueError("expected a canonical relative input path")
    parts = name.split("/")
    flags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW
    directory = os.open(root, flags)
    try:
        for sub in parts[:-1]:
            child = os.open(sub, flags, dir_fd=directory)
            os.close(directory)
            directory = child
        fd = os.open(parts[-1], os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW, dir_fd=directory)
    finally:
        os.close(directory)
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise ValueError("input must be a regular file: " + name)
    return os.fdopen(fd, "rb")


def manifest_data(workspace):
    with open_member(workspace, "FUSION-NOVA/MANIFEST.json") as stream:
        return json.load(stream)


def public_payload_record(workspace, manifest):
    record = manifest["public_distribution"]["xnu_firmware"]
    canonical = json.dumps(record, sort_keys=True, separators=(",", ":")).encode()
    if hashlib.sha256(canonical).hexdigest() != PUBLIC_XNU_RECORD_SHA256:
        raise ValueError("unapproved public XNU composition")
    leaf = record["build_receipt"]
    with open_member(workspace, leaf["path"]) as stream:
        raw = stream.read()
    if hashlib.sha256(raw).hexdigest() != leaf["sha256"]:
        raise ValueError("source-build receipt digest mismatch")
    build = json.loads(raw)
    if (build["path"], build["kernel_sha256"], build["bytes"]) != (
            record["path"], record["sha256"], record["bytes"]):
        raise ValueError("source-build receipt does not identify the public kernel")
    for path, expected in record["source_files"].items():
        with open_member(workspace, path) as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != expected:
                raise ValueError("source provenance differs: " + path)
    with open_member(workspace, record["path"]) as stream:
        if os.fstat(stream.fileno()).st_size != record["bytes"] or hashlib.file_digest(stream, "sha256").hexdigest() != record["sha256"]:
            raise ValueError("public firmware input differs from the selected source build")
    return workspace / record["path"], record


def validate_xnu_archive(archive, record):
    """Check the complete Linux gen_init_cpio newc grammar for this fixed recipe."""
    expect = (
        ("lib/firmware-nova", 0o40755, 2, 0),
        ("lib/firmware-nova/xnu", 0o40755, 2, 0),
        (XNU_MEMBER, 0o100444, 1, record["bytes"]),
        ("TRAILER!!!", 0, 1, 0),
    )
    view = memoryview(archive)
    at = 0
    for index, (name, mode, links, size) in enumerate(expect):
        header = archive[at:at + 110]
        if not re.fullmatch(rb"070701[0-9a-fA-F]{104}", header):
            raise ValueError("malformed firmware newc header")
        fields = [int(header[i:i+8], 16) for i in range(6, 110, 8)]
        rawname = name.encode("ascii") + b"\0"
        trailer = name == "TRAILER!!!"
        dev = [0, 0] if trailer else [3, 1]
        inode = 0 if trailer else 721 + index
        if fields != [inode, mode, 0, 0, links, 0, size, *dev, 0, 0, len(rawname), 0]:
            raise ValueError("unexpected firmware member type, metadata or extent")
        at += len(header)
        name_end = at + len(rawname)
        data_at = (name_end + 3) & ~3
        if archive[at:at+len(rawname)] != rawname or any(view[at+len(rawname):data_at]):
            raise ValueError("unexpected firmware member name or padding")
        end = data_at + size
        at = (end + 3) & ~3
        if at > len(view) or any(view[end:at]):
            raise ValueError("truncated firmware record or invalid data padding")
        if name == XNU_MEMBER and hashlib.sha256(view[data_at:end]).hexdigest() != record["sha256"]:
            raise ValueError("archived firmware differs from its source")
    if len(view) != ((at + 511) & ~511) or any(view[at:]):
        raise ValueError("extra members, data or archives after the firmware trailer")
