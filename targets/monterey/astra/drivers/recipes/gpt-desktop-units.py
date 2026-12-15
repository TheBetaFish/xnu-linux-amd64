#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Compile census for the desktop driver set of R112 (designated build host, workspace root,
caller holds .xnulinux-storage.lock). Every unit is compiled with an existing
pinned baseline argv; failures do not stop the census, each unit keeps its log.
Writes only under the candidate OUT directory. No link, load or boot.

Sets (run in this order):
  graphics  IOGraphicsFamily 05f72983, 12 units, display/oss/IOGraphics
  hid-iig   IOHIDFamily f9edab5e .iig -> HIDDriverKit headers/impl, portable iig
  hid       IOHIDFamily f9edab5e kernel units (86 + IOHIDEventServiceFastPathUserClient
            from IOHIDFamily-1633.40.25, the last Apple publication of that file, + 3 iig impl)
  drivers   XnuChan, XnuSysCfg, XnuInput (AFK), XnuCpuMetal (port),
            XnuDisplay.cpp + XnuProvider.cpp (project Monterey adaptation)
Output: OUT/<set>/<unit>.{o,d,log}, OUT/<set>/CENSUS.json, OUT/<set>/objects.filelist
"""
import argparse, hashlib, json, shlex, subprocess, sys
from pathlib import Path

C = "XNULINUX-COOKBOOK/fusion-r112-20261214/astra-review-49e7274a/gpt-continuation-20261214/gpt-r112-driver-integration-rev2-20261214"
DISP = "FUSION-NOVA/inputs/shared-monterey-entry-mailbox-20261211/recovery-integration/display"
IIGIN = "xnufusion-linux-build/fki-common56-kbuild/claude-monterey-m2-service-consumers-20261210/gpt-xnudisk-build-inputs-20261210"
UPR = "XNULINUX-COOKBOOK/fusion-r112-20261214/astra-review-49e7274a/gpt-continuation-20261214/upstream-reuse-20261214"
LINUX64_ROOT = "xnufusion-linux-build/fki-common56-kbuild/gpt-monterey-shared-build-20261210/objects/1114/tree/research/m1/xnu/EXTERNAL_HEADERS"
BASE_DISPLAY_SHA = "a1bccb8ca3b415b8cd1844a6e87cb48f3c3cc1fc821745d0cba72fa381ab604e"


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def display_baseline(ws):
    cmd = ws / DISP / "evidence/repro1/driver/XnuDisplay.cmd"
    if sha(cmd) != BASE_DISPLAY_SHA:
        raise SystemExit("STOP: display baseline command changed")
    a = shlex.split(cmd.read_text())
    if a[0] != "cd" or a[2] != "&&":
        raise SystemExit("STOP: unexpected baseline form")
    cwd, argv, out, i = a[1], a[3:], [], 0
    while i < len(argv):
        x = argv[i]
        if x in ("-o", "-MF"):
            i += 2; continue
        if x.endswith("/display/XnuDisplay.cpp") or (x.startswith("-I") and "/recovery-integration/display" in x and "oss/" not in x):
            i += 1; continue
        out.append(x); i += 1
    rel = lambda s: s.replace("/workspace/", str(ws) + "/")
    return rel(cwd), [rel(x) for x in out]


def compile_set(name, units, extra, ws, out, cwd, base):
    d = out / name
    d.mkdir(parents=True, exist_ok=True)
    census, objs = {}, []
    for unit, src in units:
        o = d / f"{unit}.o"
        argv = [base[0], *extra, *base[1:], "-MD", "-MP", "-MF", str(d / f"{unit}.d"), "-o", str(o), str(src)]
        if str(src).endswith(".c"):
            argv = [x for x in argv if x not in ("-std=gnu++1z", "-fsized-deallocation", "-fapple-kext",
                                                 "-fno-c++-static-destructors")]
            argv.insert(1, "-xc")
        with open(d / f"{unit}.log", "wb") as f:
            f.write((shlex.join(argv) + "\n").encode()); f.flush()
            r = subprocess.run(argv, cwd=cwd, stdout=f, stderr=subprocess.STDOUT, timeout=600)
        census[unit] = {"rc": r.returncode, "source": str(Path(src).relative_to(ws)) if str(src).startswith(str(ws)) else str(src)}
        if r.returncode == 0:
            census[unit]["sha256"] = sha(o)
            objs.append(str(o))
    (d / "objects.filelist").write_text("".join(x + "\n" for x in objs))
    ok = sum(1 for v in census.values() if v["rc"] == 0)
    (d / "CENSUS.json").write_text(json.dumps({"set": name, "compiled": ok, "total": len(census),
                                               "runtime_qualified": False, "units": census}, indent=1) + "\n")
    print(f"{name}: {ok}/{len(census)} compiled")
    return ok == len(census)


def find(tree, basename):
    hits = [p for p in tree.rglob(basename) if ".xcodeproj" not in str(p)]
    return hits[0] if len(hits) == 1 else (sorted(hits, key=lambda p: len(p.parts))[0] if hits else None)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("set", choices=["graphics", "hid-iig", "hid", "drivers"])
    a = ap.parse_args()
    ws = Path.cwd()
    if not (ws / ".xnulinux-storage.lock").exists():
        raise SystemExit("STOP: run from the workspace root")
    cand = ws / C
    out = cand / a.out
    out.mkdir(parents=True, exist_ok=True)
    units = json.loads((cand / "src/desktop-units.json").read_text())
    # Complete pinned family sources ship in the candidate (display/oss holds only a subset);
    # their bytes are covered by the candidate SHA256SUMS.
    iog = cand / "src/IOGraphics-05f72983"
    hid = cand / "src/IOHIDFamily-f9edab5e"
    fast = cand / "src/IOHIDFamily-1633.40.25-fastpath"
    cwd, base = display_baseline(ws)
    gfx_inc = ["-I" + str(iog / "GTrace/Kernel"), "-I" + str(iog / "IOGraphicsFamily/IOKit/graphics/tl"), "-I" + str(ws / DISP / "oss/IOGraphics/IONDRVSupport"), "-I" + str(ws / DISP / "oss/IOPCIFamily"), "-I" + str(ws / DISP / "evidence/repro1/driver/headers"), "-I" + str(iog / "IOGraphicsFamily"), "-I" + str(iog / "GTrace"), "-I" + str(iog / "GMetric"),
               "-iquote", str(iog / "IOGraphicsFamily"), "-iquote", str(iog / "GTrace"), "-iquote", str(iog / "GMetric")]
    hid_inc = ["-I" + str(ws / DISP / "evidence/repro1/driver/headers"), "-I" + str(out / "hid-iig"), "-I" + str(hid), "-I" + str(hid / "IOHIDFamily"), "-I" + str(hid / "IOHIDSystem"),
               "-iquote", str(hid / "IOHIDFamily"), "-iquote", str(hid / "IOHIDSystem"),
               "-iquote", str(hid / "IOHIDSystem/IOHIDDescriptorParser"), "-iquote", str(fast)]
    if a.set in ("hid-iig","hid","drivers"):
        hp = out / "hid-iig/IOKit/hid"
        hp.mkdir(parents=True,exist_ok=True)
        for header in sorted((hid/"IOHIDFamily").glob("*.h")):
            (hp/header.name).write_bytes(header.read_bytes())
    if a.set == "graphics":
        us = [(Path(u).stem, find(iog, Path(u).name)) for u in units["IOGraphicsFamily"]]
        return 0 if compile_set("graphics", us, gfx_inc, ws, out, cwd, base) else 1
    if a.set == "hid-iig":
        r = ws / "research/m1.5/full-kernel-build-2026-11-25"
        tmpl = shlex.split((r / "iig-port-direction-probe-01/IOService.command").read_text())
        tail = tmpl[tmpl.index("--") + 1:]
        tail[tail.index("--target=x86_64-apple-macos12.5")] = "--target=x86_64-apple-driverkit21.0"
        gen = tmpl[0]
        d = out / "hid-iig/HIDDriverKit"; d.mkdir(parents=True, exist_ok=True)
        (d / "IOHIDDeviceTypes.h").write_bytes((hid / "IOHIDFamily/IOHIDDeviceTypes.h").read_bytes())
        (out / "hid-iig/TargetConditionals.h").write_bytes((ws / DISP / "evidence/repro1/driver/headers/TargetConditionals.h").read_bytes())
        tail += ["-I"+str(out/"hid-iig"), "-DPLATFORM_DriverKit=1", "-include", "HIDDriverKit/IOHIDDeviceTypes.h"]
        res = {}
        for u in units["IOHIDFamily-iig"]:
            src = find(hid, u); stem = Path(u).stem
            argv = [gen, "--def", str(src), "--header", str(d / f"{stem}.h"), "--impl", str(d / f"{stem}.iig.cpp"),
                    "--framework-name", "HIDDriverKit", "--", *tail, "-I" + str(hid), "-I" + str(hid / "IOHIDFamily")]
            with open(d / f"{stem}.iig.log", "wb") as f:
                f.write((shlex.join(argv) + "\n").encode()); f.flush()
                r = subprocess.run(argv, cwd=ws, stdout=f, stderr=subprocess.STDOUT, timeout=600)
            res[stem] = {"rc": r.returncode}
        (out / "hid-iig/CENSUS.json").write_text(json.dumps(res, indent=1) + "\n")
        print("hid-iig:", res)
        return 0 if all(v["rc"] == 0 for v in res.values()) else 1
    if a.set == "hid":
        us = []
        for u in units["IOHIDFamily"]:
            p = find(hid, Path(u).name)
            if p is None and Path(u).name in units["IOHIDFamily-absent-from-open-source"]:
                p = fast / Path(u).name   # last Apple publication, IOHIDFamily-1633.40.25
            if p is None:
                raise SystemExit("STOP: unit source missing: " + u)
            us.append((Path(u).stem, p))
        for u in units["IOHIDFamily-iig"]:
            us.append((Path(u).stem + ".iig", out / "hid-iig/HIDDriverKit" / (Path(u).stem + ".iig.cpp")))
        return 0 if compile_set("hid", us, hid_inc, ws, out, cwd, base) else 1
    if a.set == "drivers":
        up = cand / "src/upstream"
        us = [("XnuChan", up / "afk-ed27e1a3/kexts/XnuChan/XnuChan.cpp"),
              ("XnuSysCfg", up / "afk-ed27e1a3/kexts/XnuSysCfg/XnuSysCfg.cpp"),
              ("XnuInput", up / "afk-ed27e1a3/kexts/XnuInput/XnuInput.cpp"),
              ("XnuCpuMetal", up / "port-7cff022c/kexts/XnuCpuMetal/XnuCpuMetal.cpp"),
              ("XnuDisplay", ws / DISP / "XnuDisplay.cpp"),
              ("XnuProvider", ws / DISP / "XnuProvider.cpp")]
        extra = ["-I" + str(ws / LINUX64_ROOT), "-I" + str(up / "afk-ed27e1a3/kexts/include"),
                 "-I" + str(ws / DISP), "-I" + str(ws / DISP / "../../system-integration/display"), *gfx_inc, *hid_inc]
        return 0 if compile_set("drivers", us, extra, ws, out, cwd, base) else 1


if __name__ == "__main__":
    sys.exit(main())
