#!/usr/bin/env python3
"""Check existing Nova assembly inputs without extracting, loading or writing them."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from fusion_inputs import manifest_data, payload_record, public_payload_record, receipt

# Matched byte-for-byte to the corresponding extents in the retained logged USB.
# Both values identify the Linux foundation and logging overlay used by this builder.
BOOT_ARCHIVES = {
    "stage/boot/initramfs.cpio.zst": "4a751516bc5e6fa92ff9c1a02e68c17b29cf4575a815651bd11a8166d89b1672",
    "usb-preparation/init-overlay.cpio.gz": "0b5df8a886f79fe7d525e75fd69818552a891ce8789c574510eb435d1500b617",
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def regular(path):
    require(path.is_file(), f"expected a regular file: {path}")
    return path


def member(root, name):
    path = (root / name).resolve()
    require(path.is_relative_to(root), f"path outside input tree: {name}")
    return regular(path)


def pinned(path, digest):
    with regular(path).open("rb") as f:
        actual = hashlib.file_digest(f, "sha256").hexdigest()
    require(actual == digest, f"SHA256 mismatch: {path}")
    return actual


def tool(*args):
    return subprocess.check_output(args, text=True, env={**os.environ, "LC_ALL": "C"})


def modinfo(path):
    with path.open("rb") as f:
        header = f.read(20)
    require(header[:6] == b"\x7fELF\x02\x01" and header[16:20] == b"\x01\x00\x3e\x00",
            f"expected x86_64 ELF relocatable module: {path}")
    info = tool("readelf", "--string-dump=.modinfo", path)
    rows = re.findall(r"^\s*\[\s*[0-9a-fA-F]+\]\s+(name|vermagic|depends)=(.*)$", info, re.M)
    require(len(rows) == len(dict(rows)) == 3, f"incomplete or ambiguous module metadata: {path}")
    return dict((key, value.rstrip()) for key, value in rows)


def check_components(workspace, candidate_path=None, candidate_sha=None):
    nova = workspace / "FUSION-NOVA"
    builder = nova / "iso-builder"
    m = json.loads((nova / "MANIFEST.json").read_bytes())
    explicit = candidate_path is not None
    if not explicit:
        ref = m["shared_runtime_next"]["ordinary_task_services_20261211"]
        candidate_path, candidate_sha = member(workspace, ref["result"]), ref["result_sha256"]
    cand = receipt(candidate_path, candidate_sha)
    release = m["stock_linux_candidate"]["kernelrelease"]
    require(cand["target"] == release, "stock and candidate release differ")
    source, kernel = payload_record(workspace, m, cand)
    if not explicit:
        _, default_kernel = payload_record(workspace, m)
        require(all(kernel[k] == default_kernel[k] for k in ("path", "bytes", "sha256")),
                "default module pair expects a different firmware payload")
    # Older component receipts can select a root independently. A newer result
    # may pin one inventory for this exact module/payload composition.
    expected_root = cand.get("root_receipt_sha256")
    if "root_receipt_sha256" in cand:
        require(isinstance(expected_root, str) and re.fullmatch(r"[0-9a-f]{64}", expected_root),
                "invalid candidate root inventory pin")
    hashes = {"xnu_firmware": pinned(source, kernel["sha256"]),
              "vmlinuz": pinned(builder / "stage/boot/vmlinuz", m["stock_linux_candidate"]["vmlinuz_sha256"])}
    mods = {}
    cdir = candidate_path.resolve().parent
    for name, rel in (("fki", "src/fki-ko/x86_64/fki.ko"), ("xnu", "src/xnu-ko/xnu.ko")):
        mod = member(cdir, rel)
        rec = cand["modules"][name + ".ko"]
        hashes[name + ".ko"] = pinned(mod, rec["sha256"])
        got = modinfo(mod)
        require(got["name"] == name and got["depends"] == ("" if name == "fki" else "fki"),
                f"unexpected module name or dependencies: {name}")
        require(got["vermagic"] == rec["vermagic"] and got["vermagic"].split()[0] == release,
                f"target vermagic mismatch: {name}")
        mods[name] = (mod, got)
    require(mods["fki"][1]["vermagic"] == mods["xnu"][1]["vermagic"], "module pair vermagic differs")
    imports = {row.split()[0] for row in tool("nm", "-u", "-P", mods["xnu"][0]).splitlines()}
    exports = {row.split()[0].removeprefix("__ksymtab_") for row in
               tool("nm", "-P", mods["fki"][0]).splitlines() if row.startswith("__ksymtab_")}
    needed = {name for name in imports if name.startswith(("fki_", "bh_"))}
    require(needed and not (needed - exports), f"FKI imports unavailable: {sorted(needed - exports)}")
    abi = cand.get("abi")
    require(isinstance(abi, dict), "candidate receipt missing ABI")
    require((abi.get("fki_version"), abi.get("linux64_wire_version")) == (5, 9), "unexpected FKI/wire ABI")
    required = abi.get("requires_matched_service_exports")
    require(isinstance(required, list) and bool(required) and all(isinstance(name, str) for name in required),
            "missing required FKI service names")
    require(set(required) <= needed, "required FKI imports absent from loader")

    up = m["next_platform_updates"]
    platform = receipt(member(nova, up["receipt"]), up["sha256"])
    for key in ("early_microcode", "regulatory_overlay", "next_grub_configuration"):
        path = member(nova, up[key])
        rec = platform["archives"][path.name]
        require(path.stat().st_size == rec["bytes"], f"platform file size mismatch: {path}")
        hashes[key] = pinned(path, rec["sha256"])
    hashes["firmware.squashfs"] = pinned(builder / "stage/firmware.squashfs", platform["amd"]["firmware_sha256"])
    for rel, digest in BOOT_ARCHIVES.items():
        hashes[Path(rel).name] = pinned(builder / rel, digest)
    return {"target": release, "vermagic": mods["xnu"][1]["vermagic"],
            "candidate_receipt_sha256": candidate_sha, "fki_imports_resolved": len(needed),
            "expected_root_receipt_sha256": expected_root,
            "input_sha256": hashes, "physical_fusion": "UNQUALIFIED",
            "grub_profile": "retained foundation platform update; Fusion assembly pending"}


def selected_root(inventory, supplied_pin, expected_pin):
    if expected_pin is not None:
        require(supplied_pin == expected_pin, "root inventory differs from the selected candidate")
    return receipt(inventory, supplied_pin)


def root_identity(stream, record, source_manifest=None):
    require(record["filesystem"] == "HFS+", "expected a raw HFS+ volume")
    if record["schema"] == "xnulinux-darwin-source-root-v1":
        require(record["role"] == "source-development" and record["architecture"] == "x86_64"
                and type(record["darwin_abi"]) is int and record["darwin_abi"] == 21,
                "expected x86_64 Darwin 21 development media")
        require(source_manifest is not None, "supply the source-component build manifest")
        source_pin = record["source_manifest_sha256"]
        require(isinstance(source_pin, str) and re.fullmatch(r"[0-9a-f]{64}", source_pin),
                "invalid source manifest pin")
        source = receipt(source_manifest, source_pin)
        require(isinstance(source, dict) and source.get("target") == "x86_64-apple-macos12.5",
                "source build must target the Monterey x86_64 ABI")
        require(isinstance(source.get("original_source_sha256"), str) and
                re.fullmatch(r"[0-9a-f]{64}", source["original_source_sha256"]),
                "source build manifest lacks its source digest")
        products = source.get("products_sha256")
        require(isinstance(products, dict) and products and all(
            isinstance(value, str) and re.fullmatch(r"[0-9a-f]{64}", value)
            for value in products.values()), "source build manifest lacks product digests")
        identity = {"architecture": record["architecture"], "darwin_abi": record["darwin_abi"],
                    "source_manifest_sha256": source_pin, "scope": "private-component-media"}
    else:
        require(record["schema"] == "xnulinux-root-input-v1" and record["role"] in {"system", "recovery"},
                "expected a raw Monterey HFS+ root receipt")
        require(source_manifest is None, "external source manifests apply only to source-development media")
        require(isinstance(record["product_version"], str) and record["product_version"].startswith("12.")
                and re.fullmatch(r"21[A-Z][0-9]+[a-z]?", record["product_build"]),
                "expected a Monterey release/build")
        identity = {"product_version": record["product_version"], "product_build": record["product_build"]}
    digest = hashlib.sha256()
    prefix = bytearray()
    size = 0
    for block in iter(lambda: stream.read(1 << 20), b""):
        digest.update(block)
        size += len(block)
        if len(prefix) < 2048:
            prefix.extend(block[:2048 - len(prefix)])
    require(size == record["bytes"] and digest.hexdigest() == record["sha256"], "root size/SHA256 mismatch")
    require(len(prefix) >= 2048 and prefix[1024:1028] == b"H+\0\x04", "expected HFS+ volume at raw offset zero")
    block_size, blocks = struct.unpack_from(">II", prefix, 1064)
    require(512 <= block_size and block_size.bit_count() == 1 and blocks > 0 and blocks * block_size <= size,
            "invalid HFS+ allocation geometry")
    # mdevadd_host admits complete pages and the file-backed HFS mount
    # requires the volume's allocation geometry to cover this entire medium.
    require(size % 4096 == 0, "partial page outside visible md0 capacity")
    require(block_size * blocks == size, "file-backed root must cover the entire md0 medium")
    require(block_size == record["block_bytes"] and blocks == record["total_blocks"],
            "root volume geometry differs from inventory")
    require(size >= 4096 and size >> 12 <= 0xffffffff, "root outside Monterey md0 capacity")
    return {**identity, **{key: record[key] for key in ("role", "filesystem", "bytes", "sha256")}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path)
    parser.add_argument("--public", action="store_true", help="require reviewed public XNU firmware inputs only")
    parser.add_argument("--candidate-result", type=Path, help="select a private developer composition")
    parser.add_argument("--candidate-sha256", help="independent digest of the override receipt")
    parser.add_argument("--root", help="private raw HFS+ volume file, or - for its byte stream")
    parser.add_argument("--root-receipt", type=Path)
    parser.add_argument("--root-receipt-sha256", help="digest from the selected root inventory")
    parser.add_argument("--root-source-manifest", type=Path, help="private source-development media build manifest")
    args = parser.parse_args()
    if bool(args.candidate_result) != bool(args.candidate_sha256):
        parser.error("supply the candidate receipt and SHA256 together")
    roots = (args.root, args.root_receipt, args.root_receipt_sha256)
    if (any(roots) or args.root_source_manifest) and not all(roots):
        parser.error("supply the raw root, its receipt and receipt SHA256 together")
    if (args.public or args.candidate_result is None) and (any(roots) or args.candidate_result):
        parser.error("external roots and developer candidates require private candidate selection")
    try:
        if args.candidate_result is None:
            workspace = args.workspace.resolve()
            _, selected = public_payload_record(workspace, manifest_data(workspace))
            print(json.dumps({"composition": "public-source-built-xnu-firmware",
                              "payload_sha256": selected["sha256"], "bytes": selected["bytes"],
                              "build_receipt_sha256": selected["build_receipt"]["sha256"],
                              "external_userspace": "not_included", "physical_fusion": "UNQUALIFIED"},
                             indent=2, sort_keys=True))
            return 0
        result = check_components(args.workspace.resolve(), args.candidate_result, args.candidate_sha256)
        result["composition"] = "private-development"
        if args.root:
            rec = selected_root(args.root_receipt, args.root_receipt_sha256,
                                result["expected_root_receipt_sha256"])
            if args.root == "-":
                root = root_identity(sys.stdin.buffer, rec, args.root_source_manifest)
            else:
                with regular(Path(args.root)).open("rb") as f:
                    root = root_identity(f, rec, args.root_source_manifest)
            result["root"] = {"status": "RAW_BYTES_MATCH_RECEIPT",
                              "receipt_sha256": args.root_receipt_sha256, **root}
        else:
            result["root"] = {"status": "NOT_SUPPLIED"}
        print(json.dumps(result, indent=2, sort_keys=True))
        return 0 if args.root else 3
    except (KeyError, TypeError, ValueError, OSError, subprocess.CalledProcessError) as e:
        print(f"Fusion input check failed: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
