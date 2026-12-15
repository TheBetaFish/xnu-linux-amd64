#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build the loader component and verify the exact kalloc Mach-O on ordinary heap memory."""
from hashlib import file_digest
import json
from pathlib import Path
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
owner = root / "owner"
parts = owner / "components"
fusion = owner / "fusion"
logs = root / "logs"
release = "5a1d3c69760f29777950916eca814226d61656d0b59c9d7bbb7cf5f6e7af9102"
previous = "ce799fc9a99d5c89b7a38b6ed1f19aca2f7a215b977bcfd0054a74dbdf327c6e"
original = owner / "evidence/owner-linux/build.4aAdygHg/xnu.o"
generator = root.parents[1] / "shared-monterey-entry-mailbox-20261211/owned-entry-normal-20261212/recovery-runtime-20261212/recipes/identity.py"

def sha(path):
    with path.open("rb") as f:
        return file_digest(f, "sha256").hexdigest()

def check(condition, message):
    if not condition:
        raise ValueError(message)

def blob_header(image, digest):
    body = ",\n".join("\t" + ", ".join("0x" + digest[i:i+2] for i in range(j, j+16, 2))
                       for j in range(0, 64, 16))
    return ("/* SPDX-License-Identifier: APSL-2.0 */\n"
            "/* Generated qualification input. Exclude from general distribution. */\n"
            f"#define XNU_OWNED_SIZE {image.stat().st_size}UL\n"
            "static const u8 owned_digest[SHA256_DIGEST_SIZE] = {\n" + body + ",\n};\n")

def invoke(argv, cwd):
    run = sp.run(argv, cwd=cwd, capture_output=True, text=True, timeout=45)
    if run.returncode:
        sys.stderr.write(run.stdout + run.stderr)
        run.check_returncode()
    return run.stdout + run.stderr

def recipe(stage):
    spec = json.loads((fusion / (stage + ".json")).read_text())
    check(Path(spec["cwd"]) == fusion, "unexpected loader component directory")
    return spec["argv"]

def build_loader(tmp, x):
    cmd = [v.replace(str(owner / "src/loader"), str(x.parent)) for v in recipe("xnu_loader")]
    invoke(cmd, tmp)
    deps = (tmp / ".xnu_loader.o.d").read_text()
    check(all(str(x / n) in deps for n in ["xnu_owned_input.h", "xnu_vector_input.h"]),
          "compiler did not use both generated headers")
    invoke(recipe("link"), tmp)
    check(not invoke(recipe("objtool"), tmp), "loader objtool diagnostics")
    imports = invoke(recipe("imports"), tmp)
    expected = invoke(["nm", "-u", original], tmp)
    check(imports == expected, "loader imports differ from the owner build")
    check("Proprietary" in invoke(recipe("license"), tmp), "loader license")
    return imports

def build():
    firmware = parts / "kalloc-kernel-x86_64.unstripped"
    old = parts / "ce799fc9-kernel-x86_64.unstripped"
    check(sha(original) == "87b3f556ad7687c313d9f6220cc7418f1572b3458501fdd6500d7c2d774608bc",
          "preceding owner loader identity")
    check(sha(firmware) == release and sha(old) == previous, "wrong Mach-O inputs")
    check(sha(generator) == "57fb29fcc222be5011219122872e9721b1ab24945828e6829ecd8a84a2dba793",
          "vector generator identity")
    check(sha(owner / "tests/layout.c") == "6d8087ebe34863d296b1997441d4dd938214c884894683faba06941110147e19",
          "offline placement test identity")

    with TemporaryDirectory(prefix="fusion-loader-") as dirname:
        tmp = Path(dirname)
        x = tmp / "src/loader/xnu-ko"
        shutil.copytree(owner / "src/loader", x.parent)
        members = (fusion / "xnu.mod").read_text().splitlines()
        check(members == ["./xnu_loader.o", "./xnu_payload.o", "./xnu_boot.o", "./adt.o", "./xnu_machine.o"],
              "unexpected loader component list")
        shutil.copyfile(fusion / "xnu.mod", tmp / "xnu.mod")
        for name in members[1:]:
            shutil.copyfile(fusion / name, tmp / name)
        owned, vector = x / "xnu_owned_input.h", x / "xnu_vector_input.h"
        owned.write_text(blob_header(old, previous))
        shutil.copyfile(parts / "ce799fc9-xnu_vector_input.h", vector)
        build_loader(tmp, x)
        check(sha(tmp / "xnu.o") == sha(original), "the recipe did not reproduce the retained owner xnu.o")

        owned.write_text(blob_header(firmware, release))
        # identity.py resolves the assembler and DWARF inputs through the sibling link.filelist.
        local_image = tmp / "kernel-x86_64.unstripped"
        local_image.symlink_to(firmware)
        (tmp / "link.filelist").symlink_to(parts / "kalloc-link.filelist")
        candidate = tmp / "new-vector.h"
        metadata = json.loads(invoke([sys.executable, "-IB", generator, parts / "kalloc-qualification.json",
                                      local_image, owned, candidate], tmp))
        abi = lambda data: [s for s in data.splitlines() if s.startswith("#define XNU_ASSYM_")]
        check(len(abi(vector.read_text())) == 52 and abi(candidate.read_text()) == abi(vector.read_text()),
              "Monterey ABI constants changed")
        candidate.replace(vector)
        imports = build_loader(tmp, x)
        for n in ["xnu_loader.o", "xnu.o"]:
            data = (tmp / n).read_bytes()
            check(data.count(bytes.fromhex(release)) == 1 and bytes.fromhex(previous) not in data,
                  "component does not bind exactly one selected Mach-O")
        check(sha(vector) == metadata["header_sha256"] and metadata["selected"]["sha256"] == release,
              "vector receipt identity")

        tests = tmp / "tests"
        tests.mkdir()
        script = tests / "layout.c"
        shutil.copyfile(owner / "tests/layout.c", script)
        body = script.read_text()
        loader = (x / "xnu_loader.c").read_text()
        for name in ("owned_vector_check", "owned_root_check"):
            pos = body.index("static int " + name)
            check(body[pos:body.index("\n}", pos)+2] in loader, name + " differs from actual loader")
        lh = "src/loader/xnu-ko"
        cc = ["gcc", "-std=gnu11", "-O1", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
              "-fsanitize-undefined-trap-on-error", "-include", "src/loader/fki-ko/x86_64/fki_x86_exec_api.h",
              "-DCONFIG_XNULINUX_FKI=1", "-DCONFIG_X86_FKI_INTERVAL=1", "-I"+lh, "-I"+lh+"/include",
              "tests/layout.c", *[lh + "/" + n for n in ["xnu_payload.c", "xnu_boot.c", "adt.c"]],
              "-o", "layout", "-lcrypto"]
        invoke(cc, tmp)
        entry, = [row.split()[0] for row in (parts / "kalloc-map.txt").read_text(encoding="latin1").splitlines()
                  if row.endswith(" _xnufusion_vstart_v1")]
        args = ["./layout", str(firmware), entry, "rd=md0 serial=3", "terminal.page"]
        placement = invoke(args, tmp)
        fixups = metadata["header_slides"] + len(metadata["rx_local_relocations"])
        spans = metadata["hash_spans"]
        check(f"RX spans {spans}, fixups {fixups}," in placement and "command line rd=md0 serial=3" in placement,
              "placement coverage")
        page = (tmp / "terminal.page").read_bytes()
        check(len(page) == 4096 and page[8:1032].split(b"\0", 1)[0] == b"rd=md0 serial=3",
              "boot_args page")
        # Check the boot placement a second time at the observed owner RAM base.
        variant = "const struct xnu_boot_ram range = {16ULL << 20, 256ULL << 20};"
        check(body.count(variant) == 1, "placement fixture range changed")
        script.write_text(body.replace(variant, variant.replace("16ULL", "256ULL", 1)))
        real_cc = [a if a != "layout" else "owner-range-layout" for a in cc]
        invoke(real_cc, tmp)
        real_args = ["./owner-range-layout", *args[1:-1], "owner-range-terminal.page"]
        real_placement = invoke(real_args, tmp)
        check("slide 0x10000000," in real_placement and
              f"RX spans {spans}, fixups {fixups}," in real_placement and
              "command line rd=md0 serial=3" in real_placement,
              "owner-range placement coverage")
        exports = {
            "xnu_owned_input.h": owned, "xnu_vector_input.h": vector,
            "xnu_loader.o": tmp / "xnu_loader.o", "xnu.o": tmp / "xnu.o",
            "layout": tmp / "layout", "terminal.page": tmp / "terminal.page",
        }
        for name, f in exports.items():
            shutil.copy2(f, parts / ("kalloc-" + name))
        normalized = (tmp / ".xnu_loader.o.d").read_text().replace(str(x.parent), str(owner / "src/loader"))
        (parts / "kalloc-xnu_loader.d").write_text(normalized)
        (logs / "kalloc-placement.log").write_text(placement + real_placement)
        (logs / "kalloc-vector.json").write_text(json.dumps(metadata, indent=2) + "\n")
        result = {"kernel": release, "source_recipe_baseline": sha(original),
                  "unchanged_abi_constants": 52, "objtool_bytes": 0,
                  "imports": [row.split()[-1] for row in imports.splitlines()],
                  "members": {name: sha(tmp / name) for name in members}, "sha256": sha(tmp / "xnu.o"),
                  "outputs": {name: sha(f) for name, f in exports.items()},
                  "layout_argv": cc, "layout_run": args, "spans": spans, "fixups": fixups}
        (logs / "kalloc-loader.json").write_text(json.dumps(result, indent=2) + "\n")
        print(placement + real_placement, end="")
        print("loader", result["sha256"], "unchanged ABI fields 52, clean objtool")

if __name__ == "__main__":
    build()
