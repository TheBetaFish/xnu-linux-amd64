#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-only
"""Owner component build of the one Recovery md0/display/HID reader.

  astra-display.py MAILBOX_INPUTS NEW_OUTPUT_DIRECTORY

Run inside the existing Debian Astra toolroot. No Linux build, image, device,
module load or activation. The output is a real ELF plus its source/tool receipt.
make-astra-media.py imports read_display, stamp_display and validate_runtime;
only those verified output bytes may supply the controller's Recovery pin.
OpenAI GPT-6 Astra Pro, 2026-12-14, on Claude Astra rev3.
"""
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import stat
import struct
import subprocess
import sys

CAND = Path(__file__).resolve().parent.parent
INPUTS = CAND / "devices/fb/INPUTS.sha256"
READER = "xnu-display-fb"
STAMP = b"RECOVERY_READER_SHA256 = None\n"
GCC = "gcc (Debian 14.2.0-19) 14.2.0"
LD = "GNU ld (GNU Binutils for Debian) 2.44"
SOURCES = ("devices/fb/build.sh", "devices/fb/host-fb.c", "devices/fb/fbdev.c",
           "devices/fb/fbdev.h", "devices/fb/INPUTS.sha256", "recipes/astra-display.py")


def require(ok, why):
    if not ok:
        raise RuntimeError("astra-display: " + why)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def regular(path, executable=False):
    st = path.lstat()
    require(stat.S_ISREG(st.st_mode) and not st.st_mode & 0o022,
            f"not a protected regular file: {path}")
    require(not executable or st.st_mode & 0o100, f"reader is not executable: {path}")
    return path.read_bytes()


def source_hashes():
    return {name: sha(regular(CAND / name)) for name in SOURCES}


def input_hashes(root):
    result = {}
    for line in INPUTS.read_text().splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([^\s]+)", line)
        require(match is not None, "invalid pinned input manifest")
        digest, name = match.groups()
        parts = PurePosixPath(name).parts
        require(parts and not name.startswith("/") and ".." not in parts and
                "." not in parts and name not in result, "invalid input path")
        path = root / name
        require(path.resolve().is_relative_to(root), "input escapes its root")
        require(sha(regular(path)) == digest, f"input hash mismatch: {name}")
        result[name] = digest
    require(len(result) == 9, "expected the nine pinned display inputs")
    return result


def elf(data):
    """Only the ELF facts needed to bind this Linux executable to the initramfs.

    No execution and no ldd. Version needs are checked against the real packed
    providers, not just against matching library filenames.
    """
    require(len(data) >= 64 and data[:7] == b"\x7fELF\x02\x01\x01", "not ELF64 little-endian")
    typ, machine = struct.unpack_from("<HH", data, 16)
    require(typ in (2, 3) and machine == 62, "expected x86-64 executable or shared library")
    phoff, shoff = struct.unpack_from("<QQ", data, 32)
    phsize, phnum, shsize, shnum, shstr = struct.unpack_from("<HHHHH", data, 54)
    require(phsize == 56 and 0 < phnum <= 128 and phoff + phsize * phnum <= len(data),
            "invalid program headers")
    require(shsize == 64 and 0 < shnum <= 4096 and shstr < shnum and
            shoff + shsize * shnum <= len(data), "invalid section headers")

    def region(off, size):
        require(0 <= off <= len(data) and 0 <= size <= len(data) - off, "ELF section outside file")
        return data[off:off + size]

    def string(table, offset):
        require(0 <= offset < len(table), "ELF string offset")
        end = table.find(b"\0", offset)
        require(end >= 0, "unterminated ELF string")
        return table[offset:end].decode("ascii")

    interp = []
    for i in range(phnum):
        h = struct.unpack_from("<IIQQQQQQ", data, phoff + i * phsize)
        if h[0] == 1:
            require(h[1] & 3 != 3, "writable executable load segment")
        if h[0] == 0x6474e551:
            require(not h[1] & 1, "executable stack")
        if h[0] == 3:
            raw = region(h[2], h[5])
            require(raw.endswith(b"\0") and b"\0" not in raw[:-1], "invalid interpreter")
            interp.append(raw[:-1].decode("ascii"))
    require(len(interp) <= 1, "multiple ELF interpreters")
    heads = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * shsize) for i in range(shnum)]
    needed, soname, versions, definitions = [], [], {}, set()
    for h in heads:
        if h[1] not in (6, 0x6ffffffe, 0x6ffffffd):
            continue
        require(h[6] < len(heads), "invalid dynamic string table index")
        strings = heads[h[6]]
        table = region(strings[4], strings[5])
        body = region(h[4], h[5])
        if h[1] == 6:  # SHT_DYNAMIC
            require(h[9] == 16 and len(body) % 16 == 0, "invalid dynamic table")
            for at in range(0, len(body), 16):
                tag, value = struct.unpack_from("<QQ", body, at)
                if tag == 0:
                    break
                if tag in (15, 29):
                    require(not string(table, value), "RPATH/RUNPATH is not allowed")
                if tag == 1:
                    needed.append(string(table, value))
                if tag == 14:
                    soname.append(string(table, value))
        elif h[1] == 0x6ffffffe:  # SHT_GNU_verneed
            at, seen = 0, set()
            while True:
                require(at not in seen and at + 16 <= len(body), "invalid version needs")
                seen.add(at)
                version, count, file, aux, nxt = struct.unpack_from("<HHIII", body, at)
                require(version == 1 and 0 < count <= 4096, "invalid version-needs record")
                name = string(table, file)
                require(name not in versions, "duplicate version-needs provider")
                vals, p = [], at + aux
                for i in range(count):
                    require(p + 16 <= len(body), "version-needs auxiliary outside file")
                    _, _, _, key, step = struct.unpack_from("<IHHII", body, p)
                    vals.append(string(table, key))
                    require((i + 1 == count) == (step == 0), "version-needs auxiliary count")
                    p += step
                versions[name] = sorted(set(vals))
                if not nxt:
                    break
                require(nxt >= 16, "version-needs loop")
                at += nxt
        else:  # SHT_GNU_verdef
            at, seen = 0, set()
            while True:
                require(at not in seen and at + 20 <= len(body), "invalid version definitions")
                seen.add(at)
                version, _, _, count, _, aux, nxt = struct.unpack_from("<HHHHIII", body, at)
                require(version == 1 and count and at + aux + 8 <= len(body), "version-definition record")
                key, _ = struct.unpack_from("<II", body, at + aux)
                definitions.add(string(table, key))
                if not nxt:
                    break
                require(nxt >= 20, "version-definition loop")
                at += nxt
    require(len(needed) == len(set(needed)) and len(soname) <= 1, "duplicate dynamic names")
    require(all(re.fullmatch(r"[A-Za-z0-9_.+-]+", n) for n in needed), "unsafe dependency name")
    return dict(interpreter=interp[0] if interp else None, needed=sorted(needed),
                soname=soname[0] if soname else None, versions=versions,
                definitions=sorted(definitions))


def read_display(root):
    root = Path(root).resolve(strict=True)
    lines = regular(root / "display.sha256").decode("ascii").splitlines()
    expected = {READER, "display.json"}
    files = {}
    for line in lines:
        match = re.fullmatch(r"([0-9a-f]{64})  \./(xnu-display-fb|display\.json)", line)
        require(match is not None, "invalid display.sha256 entry")
        digest, name = match.groups()
        require(name not in files, "duplicate display.sha256 entry")
        data = regular(root / name, name == READER)
        require(sha(data) == digest, f"display output hash mismatch: {name}")
        files[name] = data
    require(set(files) == expected, "incomplete display.sha256")
    record = json.loads(files["display.json"])
    require(record.get("format") == "astra1-display-fb-1" and record.get("reader") == READER and
            record.get("abi") == 9 and record.get("display_protocol") == "XNUFB001", "display receipt format")
    require(record.get("tools") == {"gcc": GCC, "ld": LD}, "display toolchain mismatch")
    require(record.get("candidate_sources") == source_hashes(), "display built from different candidate sources")
    inputs = {line.split("  ", 1)[1]: line.split("  ", 1)[0] for line in INPUTS.read_text().splitlines()}
    require(record.get("inputs") == inputs, "display mailbox input pins differ")
    binary = files[READER]
    require(record.get("sha256") == sha(binary), "display binary receipt mismatch")
    abi = elf(binary)
    require(record.get("elf") == abi, "display ELF receipt mismatch")
    require(abi["interpreter"] == "/lib64/ld-linux-x86-64.so.2", "unexpected Linux interpreter")
    require(set(abi["needed"]) == {"libcrypto.so.3", "libz.so.1", "libc.so.6"},
            "display dependencies differ from the existing root reader")
    return dict(binary=binary, record=record, sha256=sha(binary))


def stamp_display(controller, display):
    require(controller.count(STAMP) == 1, "controller must have one unstamped display pin")
    digest = display["sha256"]
    require(re.fullmatch(r"[0-9a-f]{64}", digest) and digest == sha(display["binary"]),
            "display pin is not the supplied reader")
    return controller.replace(STAMP, f'RECOVERY_READER_SHA256 = "{digest}"\n'.encode())


def validate_runtime(display, members):
    """members is {archive_path: (newc_mode, body)} for the actual runtime.

    Resolve only members of this archive. No host filesystem is consulted.
    Each dependency's required GNU symbol versions must exist in its provider.
    """
    def resolve(name):
        parts, count = list(PurePosixPath(name.lstrip("/")).parts), 0
        while True:
            changed = False
            for i in range(len(parts)):
                key = "/".join(parts[:i + 1])
                row = members.get(key)
                if row is not None and stat.S_ISLNK(row[0]):
                    count += 1
                    require(count <= 16, "runtime symlink loop")
                    target = row[1].decode("utf-8")
                    require("\0" not in target and target, "invalid runtime symlink")
                    before = [] if target.startswith("/") else parts[:i]
                    expanded = before + target.split("/") + parts[i + 1:]
                    parts = []
                    for p in expanded:
                        if not p or p == ".":
                            continue
                        if p == "..":
                            require(parts, "runtime symlink leaves root")
                            parts.pop()
                        else:
                            parts.append(p)
                    changed = True
                    break
            if not changed:
                break
        key = "/".join(parts)
        require(key in members and stat.S_ISREG(members[key][0]), f"missing runtime ELF: {name}")
        return key, members[key][1]

    abi = elf(display["binary"])
    interp_key, interpreter = resolve(abi["interpreter"])
    elf(interpreter)
    visited, result = {}, {}
    queue = [(READER, abi), (interp_key, elf(interpreter))]
    while queue:
        consumer, meta = queue.pop()
        if consumer in visited:
            continue
        visited[consumer] = True
        require(set(meta["versions"]) <= set(meta["needed"]), "version provider outside DT_NEEDED")
        for name in meta["needed"]:
            providers = {}
            for directory in ("lib/x86_64-linux-gnu", "usr/lib/x86_64-linux-gnu", "lib64", "usr/lib64", "lib", "usr/lib"):
                path = f"{directory}/{name}"
                try:
                    key, data = resolve(path)
                except RuntimeError as exc:
                    if "missing runtime ELF:" in str(exc):
                        continue
                    raise
                providers[key] = data
            require(providers and len({sha(data) for data in providers.values()}) == 1,
                    f"missing or ambiguous runtime provider: {name}")
            key, data = next(iter(sorted(providers.items())))
            target = elf(data)
            require(target["soname"] == name, f"provider SONAME differs: {name}")
            need = set(meta["versions"].get(name, []))
            require(need <= set(target["definitions"]),
                    f"runtime provider {name} lacks {sorted(need - set(target['definitions']))}")
            result[key] = sha(data)
            queue.append((key, target))
    result[interp_key] = sha(interpreter)
    return result


def main(inputs, output):
    inputs = Path(inputs).resolve(strict=True)
    output = Path(output).absolute()
    require(not output.exists() and not output.is_symlink(), "output directory already exists")
    env = dict(os.environ, PATH="/usr/bin:/bin", LC_ALL="C")
    for key in ("GCC_EXEC_PREFIX", "COMPILER_PATH", "LIBRARY_PATH", "CPATH", "C_INCLUDE_PATH",
                "CPLUS_INCLUDE_PATH", "OBJC_INCLUDE_PATH", "LD_PRELOAD", "LD_LIBRARY_PATH"):
        env.pop(key, None)
    versions = {}
    for tool, wanted in (("gcc", GCC), ("ld", LD)):
        actual = subprocess.check_output([tool, "--version"], env=env, text=True).splitlines()[0]
        require(actual == wanted, f"expected {wanted}, got {actual}")
        versions[tool] = actual
    before, pinned = source_hashes(), input_hashes(inputs)
    output.mkdir(mode=0o700)
    binary = output / READER
    subprocess.run(["bash", str(CAND / "devices/fb/build.sh"), str(inputs), str(binary)],
                   env=env, check=True)
    require(source_hashes() == before and input_hashes(inputs) == pinned, "inputs changed during component build")
    data = regular(binary, True)
    record = dict(format="astra1-display-fb-1", reader=READER, abi=9, display_protocol="XNUFB001",
                  sha256=sha(data), tools=versions, candidate_sources=before, inputs=pinned, elf=elf(data),
                  build_host=dict(hostname=os.uname().nodename, kernel=os.uname().release, uid=os.getuid()),
                  evidence_scope="component compilation and ELF validation; no device, XNU or Recovery execution")
    receipt = json.dumps(record, indent=2, sort_keys=True).encode() + b"\n"
    (output / "display.json").write_bytes(receipt)
    (output / "display.sha256").write_text(f"{sha(data)}  ./{READER}\n{sha(receipt)}  ./display.json\n")
    os.chmod(binary, 0o500)
    read_display(output)
    print(f"DISPLAY_COMPONENT_COMPLETE {sha(data)} {output}")


if __name__ == "__main__":
    try:
        require(len(sys.argv) == 3, "usage: astra-display.py MAILBOX_INPUTS NEW_OUTPUT_DIRECTORY")
        main(*sys.argv[1:])
    except (OSError, ValueError, RuntimeError, struct.error, subprocess.CalledProcessError) as exc:
        raise SystemExit(str(exc)) from exc
