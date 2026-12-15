#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-only
"""Display pin and ELF closure checks using existing real host ELF bytes.

This is a host component test. /bin/true is an explicit ELF fixture, never a
Recovery reader or a claimed Debian-owner output. No media/device/VM/boot.
"""
import hashlib
from pathlib import Path
import runpy
import stat
import struct
import sys
import tempfile

CAND = Path(__file__).resolve().parent.parent
api = runpy.run_path(str(CAND / "recipes/astra-display.py"))
chain = runpy.run_path(str(CAND / "tests/boot-chain-test.py"))
results = []


def check(name, ok):
    results.append(bool(ok))
    print(f"{'PASS' if ok else 'FAIL'} {name}", flush=True)


def refused(name, fn):
    try:
        fn()
    except (OSError, ValueError, RuntimeError, struct.error):
        check(name, True)
    else:
        check(name, False)


binary = Path("/bin/true").read_bytes()
meta = api["elf"](binary)
info = dict(binary=binary, sha256=hashlib.sha256(binary).hexdigest())
check("real host ELF fixture parsed without executing it", bool(meta["needed"]) and bool(meta["interpreter"]))
refused("wrong ELF architecture refused", lambda: api["elf"](binary[:18] + b"\x03\0" + binary[20:]))
refused("truncated ELF refused", lambda: api["elf"](binary[:64]))

members, queued = {}, [meta["interpreter"]]
seen = set()
for lib in meta["needed"]:
    queued.append("/lib/x86_64-linux-gnu/" + lib)
while queued:
    name = queued.pop()
    if name in seen:
        continue
    seen.add(name)
    data = Path(name).read_bytes()
    members[name.lstrip("/")] = (stat.S_IFREG | 0o555, data)
    parsed = api["elf"](data)
    queued += ["/lib/x86_64-linux-gnu/" + n for n in parsed["needed"]]
closure = api["validate_runtime"](info, members)
check("actual ELF providers satisfy transitive GNU symbol versions", bool(closure))
missing = dict(members)
del missing[meta["interpreter"].lstrip("/")]
refused("absent interpreter refused", lambda: api["validate_runtime"](info, missing))
missing = dict(members)
del missing["lib/x86_64-linux-gnu/" + meta["needed"][0]]
refused("missing library refused", lambda: api["validate_runtime"](info, missing))
# Keep the SONAME and ELF valid, but replace one real required version name
# in the provider. Only the version contract should reject this fixture.
provider = "lib/x86_64-linux-gnu/libc.so.6"
required = next(v for v in meta["versions"]["libc.so.6"] if v not in ("GLIBC_2.2.5",))
mutated = dict(members)
mode, data = mutated[provider]
old = required.encode() + b"\0"
new = b"X" + old[1:]
if data.count(old) != 1:
    raise SystemExit("host ELF fixture has an unexpected version string layout")
mutated[provider] = (mode, data.replace(old, new))
refused("present library lacking a required symbol version refused", lambda: api["validate_runtime"](info, mutated))

source = (CAND / "controller/terminal.py").read_bytes()
stamped = api["stamp_display"](source, info)
check("reader pin derived from supplied bytes", f'RECOVERY_READER_SHA256 = "{info["sha256"]}"'.encode() in stamped)
refused("second reader stamp refused", lambda: api["stamp_display"](stamped, info))
bad = dict(info, sha256="f" * 64)
refused("arbitrary digest cannot become the reader pin", lambda: api["stamp_display"](source, bad))

# Exercise verify_bundle without sysfs, insmod, a channel or a VT. Byte
# fixtures explicitly replace all static pins in the isolated namespace.
term = {"__name__": "terminal_component_test"}
exec(compile(source, "terminal.py", "exec"), term)
with tempfile.TemporaryDirectory(prefix="display-pins-") as tmp:
    root = Path(tmp)
    pins = {}
    for name in term["PINS"]:
        data = (name + " explicit component fixture\n").encode()
        (root / name).write_bytes(data)
        (root / name).chmod(0o500 if name == "rootd" else 0o400)
        pins[name] = hashlib.sha256(data).hexdigest()
    term["PINS"] = pins
    term["verify_bundle"](root, None)
    check("development reader still uses its rootd and raw-root pins", True)
    (root / "root.hfs").unlink()
    (root / "rootd").unlink()
    refused("unstamped Recovery reader refused", lambda: term["verify_bundle"](root, {}))
    (root / "xnu-display-fb").write_bytes(binary)
    (root / "xnu-display-fb").chmod(0o500)
    term["RECOVERY_READER_SHA256"] = info["sha256"]
    term["verify_bundle"](root, {})
    check("Recovery verifies only the selected reader and needs no raw root", True)
    (root / "xnu-display-fb").chmod(0o400)
    refused("nonexecutable reader refused before module load", lambda: term["verify_bundle"](root, {}))
    (root / "xnu-display-fb").chmod(0o700)
    (root / "xnu-display-fb").write_bytes(binary + b"changed")
    (root / "xnu-display-fb").chmod(0o500)
    refused("changed reader refused before module load", lambda: term["verify_bundle"](root, {}))

for name, ok in chain["package_negatives"](CAND):
    check("archive: " + name, ok)
print(f"DISPLAY_COMPONENT_CHECKS {sum(results)}/{len(results)}")
sys.exit(0 if all(results) else 1)
