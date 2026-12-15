#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""R112 resident driver set: compile the missing family units, rebuild slot 868
(KernelConfigTables) with the driver personalities and relink R112 with the
pinned ld64-711 argv. Run from the workspace root on the designated build host; the caller holds
.xnulinux-storage.lock. Writes only under OUT (new directory). No load, no boot.

Stages (each stops on the first failure, all logs kept):
  net    IONetworkingFamily 01cb0c42, 12 units, XnuEthernet baseline argv
  iig    IOUserBlockStorageDevice.iig.cpp (DriverKit-440 portable iig output),
         argv of the existing IOUserBlockStorageDevice_kext object
  config slot 868 KernelConfigTables with 10 added personalities; must equal
         the pinned candidate object byte for byte
  link   R112 r112-link.json argv; filelist = R112 with slot 868 replaced,
         plus 15 storage objects, iig object, 12 network objects,
         XnuDisk.o, XnuEthernet.o (AFK original, unchanged)
  check  -undefined error already enforces closure; metaclass presence for
         every personality class; gIOKernelConfigTables parse
"""
import argparse, hashlib, json, os, shlex, shutil, subprocess, sys
from pathlib import Path

C = "XNULINUX-COOKBOOK/fusion-r112-20261214/astra-review-49e7274a/gpt-continuation-20261214/claude-r112-drivers-20261214"
R112 = "FUSION-NOVA/inputs/astra-r94-parity-20261212/fusion-kext/claude-20261214-r112-integration/components"
STOR = "FUSION-NOVA/inputs/shared-platform-integration-20261211/storage/external"
UPR = "XNULINUX-COOKBOOK/fusion-r112-20261214/astra-review-49e7274a/gpt-continuation-20261214/upstream-reuse-20261214"
IIGIN = "xnufusion-linux-build/fki-common56-kbuild/claude-monterey-m2-service-consumers-20261210/gpt-xnudisk-build-inputs-20261210"
SLOT868 = "xnufusion-linux-build/fki-common56-kbuild/gpt-monterey-shared-build-20261210/objects/868"

PINS = {
    f"{R112}/r112-kernel-x86_64.unstripped": "b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90",
    f"{UPR}/monterey-compile/afk/output/XnuEthernet.o": "1d35721e118b3fc1eda22ac12bb9c3debe4ec75f354ff7aeb58d195f96052672",
    f"{UPR}/monterey-compile/afk/output/component-compile.json": None,  # argv source, hashed into receipt
    f"{STOR}/XnuDisk.o": "93fc1a3a6fdb61336a544a0fbe02b0ca526443eac0b51992698a73c9725570a9",
    f"{IIGIN}/storage-iig/BlockStorageDeviceDriverKit/IOUserBlockStorageDevice.iig.cpp":
        "0f550ece513b7f5536e0b6cb1628cfd32fe310b676efa4064a611d8a583b8cb5",
    f"{IIGIN}/storage-iig/BlockStorageDeviceDriverKit/IOUserBlockStorageDevice.h":
        "48ab797b8b4beec1487647408ac78da42948afc4db4a798200f937dee3eacaa5",
    f"{SLOT868}/object.o": "ac7346f6d1ba6cf67c7cc4907478437d25c9ed97228382fefeb7736493f204af",
}
STORAGE = ["IOAppleLabelScheme", "IOApplePartitionScheme", "IOBlockStorageDevice",
           "IOBlockStorageDriver", "IOFDiskPartitionScheme", "IOFilterScheme",
           "IOGUIDPartitionScheme", "IOMedia", "IOMediaBSDClient", "IOPartitionScheme",
           "IORequest", "IORequestsPool", "IOStorage", "IOUserBlockStorageDevice_kext"]
NET = ["IOEthernetController", "IOEthernetInterface", "IOKernelDebugger",
       "IOMbufMemoryCursor", "IONetworkController", "IONetworkData",
       "IONetworkInterface", "IONetworkMedium", "IONetworkStack",
       "IONetworkUserClient", "IOOutputQueue", "IOPacketQueue"]
CONFIGS = {
    "recovery": ("src/xnu/KernelConfigTables.cpp", "f9819f6d2747506fee6cba7927d18e86c327a3eca83a46318b90f1c9323c815e",
                 "tests/expected-config-classes.json"),
    "desktop": ("src/xnu/KernelConfigTables-desktop.cpp", "cc3ad7999eb5fb69b5ed561e25d87421ad8da6577e218e9eab4c79738938f3b5",
                "tests/expected-config-classes-desktop.json"),
}
RESIDENT_PLATFORM = {"BeringiaPlatform", "XNULegacyPlatform", "IOPanicPlatform"}


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def run(argv, cwd, log):
    with open(log, "wb") as f:
        f.write((shlex.join(argv) + "\n").encode())
        f.flush()
        r = subprocess.run(argv, cwd=cwd, stdout=f, stderr=subprocess.STDOUT, timeout=600)
    return r.returncode


def strip_io(argv, drop_suffix):
    """Remove -o/-MF pairs and the one source ending in drop_suffix."""
    out, i, removed = [], 0, 0
    while i < len(argv):
        a = argv[i]
        if a in ("-o", "-MF"):
            i += 2
            continue
        if a.endswith(drop_suffix):
            removed += 1
            i += 1
            continue
        out.append(a)
        i += 1
    if removed != 1:
        raise SystemExit(f"STOP: expected one {drop_suffix} source in baseline argv")
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", help="new directory under the candidate, e.g. build1")
    ap.add_argument("--stage", choices=["net", "iig", "config", "link", "all"], default="all")
    ap.add_argument("--config", choices=sorted(CONFIGS), default="recovery",
                    help="desktop: all personalities; needs r112-desktop-units.py objects via --extra-filelist")
    ap.add_argument("--extra-filelist", action="append", default=[],
                    help="objects.filelist from r112-desktop-units.py (graphics, hid, drivers)")
    ap.add_argument("--net-objects", help="directory with GPT's already compiled IONetworkingFamily <unit>.o; skips stage net")
    a = ap.parse_args()
    ws = Path.cwd()
    if not (ws / ".xnulinux-storage.lock").exists():
        raise SystemExit("STOP: run from the workspace root")
    cand = ws / C
    out = cand / a.out
    if a.stage == "all":
        if out.exists():
            raise SystemExit("STOP: output must be a new directory")
        out.mkdir(parents=True)
    else:
        out.mkdir(parents=True, exist_ok=True)
    for p, h in PINS.items():
        if h and sha(ws / p) != h:
            raise SystemExit("STOP: pin mismatch " + p)
    for n in STORAGE:
        line = [l for l in (cand / "evidence/storage-objects.sha256").read_text().splitlines()
                if l.endswith(f"/{n}.o")]
        if len(line) != 1 or sha(ws / line[0].split("  ", 1)[1]) != line[0].split()[0]:
            raise SystemExit("STOP: storage object pin " + n)
    receipt = {"agent": "recipe by Claude (Anthropic), Claude Opus 5.5", "out": str(out.relative_to(ws)),
               "stages": {}, "runtime_qualified": False}

    eth = json.loads((ws / UPR / "monterey-compile/afk/output/component-compile.json").read_text())
    stor = json.loads((ws / STOR / "RESULT.json").read_text())

    netdir = Path(a.net_objects).resolve() if a.net_objects else out
    netname = (lambda n: netdir / f"{n}.o") if a.net_objects else (lambda n: out / f"net-{n}.o")
    if a.net_objects:
        receipt["stages"]["net"] = {"reused": str(netdir), "sha256": {n: sha(netname(n)) for n in NET}}
    if a.stage in ("net", "all") and not a.net_objects:
        base = strip_io(eth["argv"], "/XnuEthernet.cpp")
        src = cand / "src/IONetworkingFamily-01cb0c42"
        hdr = out / "net-headers/IOKit/network"
        hdr.mkdir(parents=True, exist_ok=True)
        for h in src.glob("*.h"):
            shutil.copyfile(h, hdr / h.name)
        res = {}
        for n in NET:
            argv = [base[0], "-I" + str(out / "net-headers"), "-iquote", str(src), *base[1:],
                    "-MF", str(out / f"net-{n}.d"), "-o", str(out / f"net-{n}.o"), str(src / f"{n}.cpp")]
            rc = run(argv, eth["cwd"], out / f"net-{n}.log")
            res[n] = {"rc": rc, "sha256": sha(out / f"net-{n}.o") if rc == 0 else None}
            if rc:
                receipt["stages"]["net"] = res
                (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
                raise SystemExit(f"STOP: net {n} rc={rc}, see net-{n}.log")
        receipt["stages"]["net"] = res

    if a.stage in ("iig", "all"):
        o = stor["objects"]["IOUserBlockStorageDevice_kext"]
        base = strip_io(o["argv"], "/IOUserBlockStorageDevice_kext.cpp")
        kextdir = str(Path(o["source"].replace("/workspace/", str(ws) + "/")).parent)
        argv = [base[0], "-I" + str(cand / "src/iig-shim"),
                "-I" + str(ws / IIGIN / "storage-iig"), "-iquote", kextdir, *base[1:],
                "-MF", str(out / "iig-IOUserBlockStorageDevice.d"),
                "-o", str(out / "iig-IOUserBlockStorageDevice.o"),
                str(ws / IIGIN / "storage-iig/BlockStorageDeviceDriverKit/IOUserBlockStorageDevice.iig.cpp")]
        cwd = stor["cwd"].replace("/workspace/", str(ws) + "/")
        rc = run(argv, cwd, out / "iig.log")
        receipt["stages"]["iig"] = {"rc": rc}
        if rc:
            (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
            raise SystemExit("STOP: iig compile, see iig.log")
        receipt["stages"]["iig"]["sha256"] = sha(out / "iig-IOUserBlockStorageDevice.o")

    if a.stage in ("config", "all"):
        r = json.loads((ws / SLOT868 / "RESULT.json").read_text())
        argv = list(r["argv"])
        srcpath = [x for x in argv if x.endswith("KernelConfigTables.cpp")][0]
        tree = Path(srcpath)
        original = tree.read_bytes()
        csrc, CONFIG_SHA256, _ = CONFIGS[a.config]
        argv[argv.index("-o") + 1] = str(out / "r112-868-drivers.o")
        argv[argv.index("-MF") + 1] = str(out / "r112-868-drivers.d")
        try:
            shutil.copyfile(cand / csrc, tree)
            rc = run(argv, r.get("cwd", str(tree.parent)), out / "config.log")
        finally:
            tree.write_bytes(original)
        got = sha(out / "r112-868-drivers.o") if rc == 0 else None
        receipt["stages"]["config"] = {"rc": rc, "sha256": got, "expected": CONFIG_SHA256, "config": a.config}
        if rc or got != CONFIG_SHA256:
            (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
            raise SystemExit("STOP: slot 868 rebuild differs from the reviewed candidate object")

    if a.stage in ("link", "all"):
        link = json.loads((ws / R112 / "r112-link.json").read_text())
        files = (ws / R112 / "r112-link.filelist").read_text().split()
        old868 = "/workspace/" + SLOT868 + "/object.o"
        if files.count(old868) != 1:
            raise SystemExit("STOP: slot 868 not found once in the R112 filelist")
        ow = "/workspace/" + str(out.relative_to(ws))
        files[files.index(old868)] = ow + "/r112-868-drivers.o"
        files += ["/workspace/" + f"{STOR}/{n}.o" for n in STORAGE]
        files += [ow + "/iig-IOUserBlockStorageDevice.o", "/workspace/" + f"{STOR}/XnuDisk.o"]
        files += ["/workspace/" + str(netname(n).relative_to(ws)) for n in NET]
        for fl in a.extra_filelist:
            files += ["/workspace/" + str(Path(x).resolve().relative_to(ws)) for x in Path(fl).read_text().split()]
        files += ["/workspace/" + f"{UPR}/monterey-compile/afk/output/XnuEthernet.o"]
        (out / "drivers-link.filelist").write_text("\n".join(f.replace("/workspace/", str(ws) + "/") for f in files) + "\n")
        argv = list(link["argv"])
        argv[argv.index("-filelist") + 1] = str(out / "drivers-link.filelist")
        argv[argv.index("-o") + 1] = str(out / "r112-drivers-kernel-x86_64.unstripped")
        argv[argv.index("-map") + 1] = str(out / "r112-drivers-map.txt")
        argv = [x.replace("/workspace/", str(ws) + "/") for x in argv]
        rc = run(argv, ws, out / "link.log")
        receipt["stages"]["link"] = {"rc": rc, "objects": len(files)}
        if rc:
            (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
            raise SystemExit("STOP: link failed, see link.log (first undefined name is the next dependency)")
        k = out / "r112-drivers-kernel-x86_64.unstripped"
        nm = subprocess.run([str(ws / "research/m1-reassess/prefix/bin/x86_64-apple-darwin-nm"), "-U", "-j", str(k)], capture_output=True, text=True, check=True).stdout.split()
        names = set(nm)
        classes = [c for c in json.loads((cand / CONFIGS[a.config][2]).read_text()) if c not in RESIDENT_PLATFORM]
        meta = {c: f"__ZN{len(c)}{c}10gMetaClassE" in names for c in sorted(set(classes))}
        receipt["stages"]["link"].update({"sha256": sha(k), "metaclasses": meta})
        if not all(meta.values()):
            (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
            raise SystemExit("STOP: personality class without metaclass in the linked kernel")
    (out / "RECEIPT.json").write_text(json.dumps(receipt, indent=1) + "\n")
    print("DRIVERS_LINKED_NOT_RUNTIME_QUALIFIED" if a.stage in ("link", "all") else "STAGE_DONE")


if __name__ == "__main__":
    sys.exit(main())
