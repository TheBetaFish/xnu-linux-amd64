#!/usr/bin/env python3
"""Emit the reviewed public XNU firmware, or an explicitly selected local developer payload."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

from fusion_inputs import (XNU_MEMBER, manifest_data, open_member, payload_record,
                          public_payload_record, receipt, validate_xnu_archive)

RECIPE = Path(__file__).with_name("xnu-payload.list")


def firmware_recipe(fd):
    """Require exactly the manifest-free template before opening the generator."""
    rows = [line.split() for line in RECIPE.read_text().splitlines()
            if line.strip() and not line.lstrip().startswith("#")]
    expected = [
        ["dir", "/lib/firmware-nova", "0755", "0", "0"],
        ["dir", "/lib/firmware-nova/xnu", "0755", "0", "0"],
        ["file", "/" + XNU_MEMBER, "@XNU_KERNEL@", "0444", "0", "0"],
    ]
    if rows != expected:
        raise ValueError("unexpected firmware recipe members or metadata")
    rows[2][2] = f"/proc/self/fd/{fd}"
    return ("\n".join(" ".join(row) for row in rows) + "\n").encode()


def package(workspace, candidate_result=None, candidate_sha256=None):
    if bool(candidate_result) != bool(candidate_sha256):
        raise ValueError("supply the candidate receipt and SHA256 together")
    manifest = manifest_data(workspace)
    if candidate_result is None:
        _, candidate = public_payload_record(workspace, manifest)
    else:
        selected = receipt(candidate_result, candidate_sha256)
        _, candidate = payload_record(workspace, manifest, selected)
    with open_member(workspace, candidate["path"]) as kernel, open_member(
            workspace, "FUSION-NOVA/iso-builder/gen_init_cpio") as generator:
        if candidate_result is None and hashlib.file_digest(generator, "sha256").hexdigest() != candidate["generator_sha256"]:
            raise ValueError("unexpected public archive generator")
        argv = [f"/proc/self/fd/{generator.fileno()}", "-t", "0", "-"]
        archive = subprocess.run(argv, cwd=workspace, input=firmware_recipe(kernel.fileno()),
                                 stdout=subprocess.PIPE, pass_fds=(kernel.fileno(), generator.fileno()),
                                 check=True).stdout
    validate_xnu_archive(archive, candidate)
    if candidate_result is None and hashlib.sha256(archive).hexdigest() != candidate["archive_sha256"]:
        raise ValueError("public firmware archive differs from its reviewed composition")
    sys.stdout.buffer.write(archive)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("workspace", type=Path)
    p.add_argument("--public", action="store_true", help="require the public composition (default without a candidate)")
    p.add_argument("--candidate-result", type=Path, help="select a private developer candidate")
    p.add_argument("--candidate-sha256", help="independently pinned SHA256 of the private receipt")
    args = p.parse_args()
    if args.public and (args.candidate_result or args.candidate_sha256):
        p.error("private candidate overrides are not public inputs")
    try:
        package(args.workspace.resolve(), args.candidate_result, args.candidate_sha256)
    except (OSError, KeyError, TypeError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f"XNU payload packaging failed: {exc}")
