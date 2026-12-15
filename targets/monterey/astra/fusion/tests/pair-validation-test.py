#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Tiny read_pair checks. Synthetic ELF bytes are not an owner-built module.

The positive fixture substitutes only the parent-manifest trust anchor in
memory. Production must reject it. The reviewed 62 KiB r112-xnu.o is read
from the existing input tar; no module, kernel, archive or media is built.
"""
import hashlib
import json
from pathlib import Path
import runpy
import shutil
import struct
import tarfile
import tempfile
from unittest.mock import patch

CAND = Path(__file__).resolve().parents[1]
M = runpy.run_path(str(CAND / "recipes/make-astra-media.py"))
HELPER = CAND / "recipes/verify-module-parent.py"
P = runpy.run_path(str(HELPER))
REAL_RUN_PATH = runpy.run_path
LINUX_ID, MODULE_ID = "11" * 20, "22" * 20
MONTEREY = "b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90"
XNU_O = "3c846675e6e92643f839529856902b91920fea48b7c46a8eb429d72e5bc62219"
FILES = ("pair.json", "parent.sha256", "mo/xnu.o", "fki-imports", "module.info",
         "loader.log", "modpost.log", "module.log", "xnu.ko", "owner.ids", "fki-versions")
count = 0


def sha(data):
    return hashlib.sha256(data).hexdigest()


def passed(label):
    global count
    count += 1
    print("PASS", label)


def refused(label, fn, reason):
    try:
        fn()
    except (SystemExit, ValueError, OSError) as exc:
        if reason not in str(exc):
            raise AssertionError(label + ": wrong refusal: " + str(exc)) from exc
        passed(label)
    else:
        raise AssertionError(label + ": accepted")


def elf(identity, module=False):
    """Metadata-only ELF: no instructions, link, compiler, loader or execution."""
    names = b"\0.shstrtab\0.note.gnu.build-id\0.modinfo\0"
    note = struct.pack("<III", 4, 20, 3) + b"GNU\0" + bytes.fromhex(identity)
    info = ("name=xnu\0vermagic=" + M["RELEASE"] + " SMP preempt \0").encode()
    payload = bytearray(64)
    heads = [(0,) * 10]
    for name, typ, data in ((".shstrtab", 3, names), (".note.gnu.build-id", 7, note), (".modinfo", 1, info)):
        payload += bytes(-len(payload) % 4)
        at = len(payload)
        payload += data
        heads.append((names.index(name.encode()), typ, 0, 0, at, len(data), 0, 0, 4, 0))
    payload += bytes(-len(payload) % 8)
    shoff = len(payload)
    payload += b"".join(struct.pack("<IIQQQQIIQQ", *head) for head in heads)
    ident = b"\x7fELF\x02\x01\x01" + bytes(9)
    payload[:64] = struct.pack("<16sHHIQQQIHHHHHH", ident, 1 if module else 2, 62, 1,
                               0, 0, shoff, 0, 64, 0, 0, 64, len(heads), 1)
    return bytes(payload)


def seal(root, names=FILES):
    (root / "xnu-pair.sha256").write_text("".join(
        f"{sha((root / 'xnu-pair' / name).read_bytes())}  xnu-pair/{name}\n" for name in names))


with tarfile.open(CAND.parent / "module-inputs.tar") as archive:
    member = next(m for m in archive.getmembers() if m.name.lstrip("./") == "components/r112-xnu.o")
    reviewed_object = archive.extractfile(member).read()
if sha(reviewed_object) != XNU_O:
    raise AssertionError("existing reviewed object input changed")

with tempfile.TemporaryDirectory(prefix="astra-pair-validator-") as temp:
    base = Path(temp)
    work, good = base / "parent", base / "pair"
    work.mkdir()
    bz = work / "kbuild/arch/x86/boot/bzImage"
    records = []
    for name in P["REQUIRED"]:
        path = work / name
        path.parent.mkdir(parents=True, exist_ok=True)
        data = ("synthetic metadata " + name).encode()
        if name == "kbuild/vmlinux":
            data = elf(LINUX_ID)
        elif name == "astra-owner.build-id":
            data = f"linux build id {LINUX_ID}\n".encode()
        path.write_bytes(data)
        records.append(f"{sha(data)}  {name}\n")
    receipt = "".join(records)
    # None of the four media paths exists, so opening one would fail.
    manifest = (receipt + "".join("0" * 64 + "  " + name + "\n" for name in P["MEDIA"])).encode()
    (work / "astra-owner.sha256").write_bytes(manifest)
    fixture_pin = sha(manifest)
    pair = good / "xnu-pair"
    pair.mkdir(parents=True)
    for name in FILES:
        path = pair / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(("synthetic review metadata " + name).encode())
    ko = elf(MODULE_ID, module=True)
    (pair / "xnu.ko").write_bytes(ko)
    (pair / "mo/xnu.o").write_bytes(reviewed_object)
    (pair / "parent.sha256").write_text(receipt)
    ids = f"{LINUX_ID}\n{MODULE_ID}\n{MONTEREY}\n{sha(ko)}\n".encode()
    (pair / "owner.ids").write_bytes(ids)
    record = dict(format="astra1-xnu-pair-1", release=M["RELEASE"],
                  bzimage_sha256=sha(bz.read_bytes()), vmlinux_sha256=sha((work / "kbuild/vmlinux").read_bytes()),
                  module_symvers_sha256=sha((work / "kbuild/Module.symvers").read_bytes()),
                  astra_owner_sha256=fixture_pin, linux_build_id=LINUX_ID, module_build_id=MODULE_ID,
                  monterey_sha256=MONTEREY, xnu_ko_sha256=sha(ko), xnu_o_sha256=XNU_O,
                  owner_ids_sha256=sha(ids))
    (pair / "pair.json").write_text(json.dumps(record))
    seal(good)
    refused("production parent pin rejects the synthetic fixture",
            lambda: M["read_pair"](good, bz), "Original complete owner manifest identity changed")

    # Explicit test-only trust anchor substitution, in memory. Production
    # source and its fixed pin are unchanged; no CLI override is added.
    fixture_api = dict(P, PARENT_MANIFEST_SHA256=fixture_pin,
                       verify=lambda root: P["verify"](root, fixture_pin))
    def fixture_load(path, *args, **kwargs):
        return fixture_api if Path(path) == HELPER else REAL_RUN_PATH(path, *args, **kwargs)

    def clone(tag):
        target = base / tag
        shutil.copytree(good, target)
        return target

    with patch.object(runpy, "run_path", side_effect=fixture_load):
        got = M["read_pair"](good, bz)
        if got["ko"] != ko or got["ids"] != ids:
            raise AssertionError("accepted bytes differ")
        passed("synthetic coherence only: 14 inputs, 11 entries, ELF IDs; no media opened")
        bad = clone("four-entries")
        seal(bad, ("pair.json", "parent.sha256", "xnu.ko", "owner.ids"))
        refused("four-entry self-consistent manifest", lambda: M["read_pair"](bad, bz), "all 11")
        for field in ("astra_owner_sha256", "bzimage_sha256", "vmlinux_sha256",
                      "module_symvers_sha256", "xnu_o_sha256", "monterey_sha256"):
            bad = clone(field)
            altered = dict(record, **{field: "0" * 64})
            (bad / "xnu-pair/pair.json").write_text(json.dumps(altered))
            seal(bad)
            refused("rewritten manifest with false " + field, lambda: M["read_pair"](bad, bz), field)
        bad = clone("linux-id")
        altered_ids = ids.replace(LINUX_ID.encode(), b"33" * 20, 1)
        (bad / "xnu-pair/owner.ids").write_bytes(altered_ids)
        (bad / "xnu-pair/pair.json").write_text(json.dumps(dict(record,
            linux_build_id="33" * 20, owner_ids_sha256=sha(altered_ids))))
        seal(bad)
        refused("self-consistent Linux ID differs from actual ELF", lambda: M["read_pair"](bad, bz), "verified vmlinux")
        bad = clone("parent-receipt")
        (bad / "xnu-pair/parent.sha256").write_text("x  kbuild/vmlinux\n")
        seal(bad)
        refused("rewritten manifest with partial parent receipt", lambda: M["read_pair"](bad, bz), "all 14")
        bad = clone("wrong-object")
        (bad / "xnu-pair/mo/xnu.o").write_bytes(b"another object")
        seal(bad)
        refused("rewritten manifest with replaced R112 object", lambda: M["read_pair"](bad, bz), "reviewed R112")
        bad = clone("symlink-directory")
        (bad / "xnu-pair/mo").rename(bad / "moved-mo")
        (bad / "xnu-pair/mo").symlink_to(bad / "moved-mo", target_is_directory=True)
        refused("symlink in a manifest path", lambda: M["read_pair"](bad, bz), "Symlink")
        bad = clone("unsafe-path")
        sums = bad / "xnu-pair.sha256"
        sums.write_text(sums.read_text().replace("xnu-pair/module.log", "xnu-pair/../../outside"))
        refused("traversal path refused before reading", lambda: M["read_pair"](bad, bz), "unsafe")

print(f"PASS {count}/{count}; validator tests only, no real module qualification or media creation")
