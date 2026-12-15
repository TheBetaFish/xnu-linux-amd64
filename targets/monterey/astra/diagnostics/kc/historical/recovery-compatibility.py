#!/usr/bin/env python3
"""Measure original Recovery startup signatures, kernel identity and static service inputs."""
import argparse
import hashlib
import importlib.util
import json
import plistlib
import re
import struct
from pathlib import Path

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def commands(data, base=0):
    require(0 <= base <= len(data)-32, "truncated Mach-O header")
    magic, cpu, _, _, count, size, _, _ = struct.unpack_from("<8I", data, base)
    require(magic == 0xfeedfacf and cpu == 0x1000007, "expected x86_64 Mach-O")
    at = base+32
    end = at+size
    require(end <= len(data) and count <= size//8, "invalid load command table")
    for _ in range(count):
        require(at <= end-8, "missing load command")
        cmd, length = struct.unpack_from("<II", data, at)
        require(8 <= length <= end-at and length % 8 == 0, "invalid load command")
        yield cmd, data[at:at+length]
        at += length
    require(at == end, "incomplete load command table")

def string(lc, start):
    end = lc.find(b"\0", start)
    require(0 <= start < end, "invalid string offset")
    return lc[start:end].decode()

def uuid(data, base):
    matches = [lc for cmd, lc in commands(data, base) if cmd == 0x1b]
    require(len(matches) == 1 and len(matches[0]) == 24, "expected one UUID")
    return matches[0][8:].hex()

def kernel(data, collection=False):
    require(len(data) >= 32, "missing kernel header")
    kind = struct.unpack_from("<I", data, 12)[0]
    base = 0
    result = {"sha256":digest(data), "bytes":len(data), "uuid_hex":uuid(data, 0)}
    if collection:
        require(kind == 12, "expected MH_FILESET")
        entries = {}
        for cmd, lc in commands(data):
            if cmd != 0x80000035:
                continue
            require(len(lc) >= 32, "truncated fileset entry")
            _, off, idat = struct.unpack_from("<QQI", lc, 8)
            require(idat >= 32 and off < len(data)-32, "invalid fileset entry")
            name = string(lc, idat)
            require(name not in entries, "duplicate fileset entry")
            entries[name] = off
        base = entries["com.apple.kernel"]
        names = ["com.apple.kernel", "com.apple.driver.AppleMobileFileIntegrity", "com.apple.security.sandbox"]
        result["fileset_entries"] = {name:{"header_offset":entries[name],"uuid_hex":uuid(data, entries[name])}
                                      for name in names if name in entries}
    require(struct.unpack_from("<I", data, base+12)[0] == 2, "expected kernel MH_EXECUTE")
    matches = []
    for cmd, lc in commands(data, base):
        if cmd != 0x19:
            continue
        require(len(lc) >= 72, "short segment")
        count = struct.unpack_from("<I", lc, 64)[0]
        require(len(lc) == 72+count*80, "invalid sections table")
        for i in range(count):
            name, seg, _, length, offset = struct.unpack_from("<16s16sQQI",lc,72+80*i)
            if name.rstrip(b"\0") == b"__const" and seg.rstrip(b"\0") == b"__TEXT":
                require(offset > 0 and length <= len(data)-offset, "invalid kernel constant section")
                matches += re.findall(rb"Darwin Kernel Version [0-9]+\.[0-9]+\.[0-9]+: [^\0\n]{1,300}", data[offset:offset+length])
    require(len(set(matches)) == 1, "kernel version ambiguous")
    banner = matches[0].decode()
    version = re.fullmatch(r"Darwin Kernel Version ([0-9.]+): .*?xnu-([0-9.]+)(?:~([0-9]+))?\]?/RELEASE_X86_64", banner)
    require(version, "unrecognized Monterey kernel version")
    result.update(banner=banner, darwin_release=version[1], xnu_revision=version[2], xnu_build=version[3])
    return result

def verify_signature(image):
    cs = [lc for cmd,lc in commands(image) if cmd == 0x1d]
    require(len(cs) == 1 and len(cs[0]) == 16, "expected one LC_CODE_SIGNATURE")
    offset, length = struct.unpack_from("<II", cs[0], 8)
    require(offset >= 32 + struct.unpack_from("<I",image,20)[0] and length >= 12 and offset+length == len(image),
            "invalid signature extent")
    blob = image[offset:offset+length]
    magic, n, count = struct.unpack_from(">III",blob)
    require(magic == 0xfade0cc0 and 12 <= n <= length and count <= (n-12)//8 and not any(blob[n:]),
            "invalid signature envelope")
    blobs = {}
    ranges = []
    for i in range(count):
        slot, at = struct.unpack_from(">II", blob, 12+i*8)
        require(slot not in blobs and 12+count*8 <= at <= n-8, "invalid or duplicate signature slot")
        magic, size = struct.unpack_from(">II", blob, at)
        require(8 <= size <= n-at, "signature slot exceeds envelope")
        ranges.append((at,at+size))
        blobs[slot] = (magic,blob[at:at+size])
    ranges.sort()
    require(all(a[1] <= b[0] for a,b in zip(ranges,ranges[1:])), "overlapping signature slots")
    require(0 in blobs and blobs[0][0] == 0xfade0c02, "missing primary CodeDirectory")
    cd = blobs[0][1]
    require(len(cd) >= 88, "short CodeDirectory")
    version, flags, table, ident, special, pages, limit = struct.unpack_from(">7I", cd, 8)
    width, kind, _, bits = struct.unpack_from(">4B",cd,36)
    scatter = struct.unpack_from(">I",cd,44)[0]
    limit64 = struct.unpack_from(">Q",cd,56)[0]
    require(version == 0x20400 and width == 32 and kind == 2 and bits == 12 and scatter == 0 and limit64 == 0,
            "unsupported Monterey CodeDirectory profile")
    require(limit == offset and pages == (limit+4095)//4096 and table+pages*width == len(cd)
            and special <= (table-88)//width and 88 <= ident < table-special*width, "invalid signature hash coverage")
    identifier = string(cd[:table-special*width],ident)
    for p in range(pages):
        require(hashlib.sha256(image[p*4096:min((p+1)*4096,limit)]).digest() ==
                cd[table+p*width:table+(p+1)*width], "code page digest mismatch")
    embedded = {}
    for slot, expected in [(2,0xfade0c01), (5,0xfade7171), (7,0xfade7172)]:
        field = cd[table-slot*width:table-(slot-1)*width] if slot <= special else bytes(width)
        if slot not in blobs:
            require(not any(field), "missing signed embedded slot")
            continue
        magic, data = blobs[slot]
        require(magic == expected and hashlib.sha256(data).digest() == field, "embedded special slot mismatch")
        embedded[str(slot)] = {"bytes":len(data), "sha256":digest(data)}
        if slot == 5:
            info = plistlib.loads(data[8:])
            require(isinstance(info,dict), "XML entitlements not a dictionary")
            embedded[str(slot)]["entitlement_keys"] = sorted(info)
    return {"file_sha256":digest(image), "identifier":identifier, "code_limit":limit, "pages_verified":pages,
            "cdhash":digest(cd)[:40], "hash_type":"SHA-256", "flags_hex":hex(flags),
            "embedded_special_slots":embedded, "cms_envelope_present":blobs.get(0x10000,(None,))[0] == 0xfade0b01}

def inspect(image, shared, accepted, receipt, inspector):
    spec = importlib.util.spec_from_file_location("recovery_input", inspector)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    origin = json.loads(accepted.read_bytes())
    root = json.loads(receipt.read_bytes())
    pinned = origin["inputs"]["BaseSystem.dmg"]
    require(origin["status"] == "PASS_PINNED_PRIVATE_RECOVERY_INPUT_INTEGRITY" and origin["image_chunks"] == "PASS_ALL"
            and root["source_dmg_sha256"] == pinned["sha256"] and root["source_member"] == "5.hfs", "unaccepted input")
    before = image.stat()
    with image.open("rb") as f:
        require(before.st_size == pinned["bytes"] and hashlib.file_digest(f,"sha256").hexdigest() == pinned["sha256"],
                "Recovery input differs from accepted receipt")
    catalog = module.archive_records(image)
    def member(path, limit=64*1024*1024):
        return module.read_member(image, catalog, module.VOLUME+path, limit)
    signatures = {}
    for key,path in [("launchd",module.ROOT),("dyld",module.DYLD),("libSystem",module.SYSTEM)]:
        data = member(path)
        require(digest(data) == root[key]["sha256"], "startup input differs from accepted root")
        signatures[key] = verify_signature(data)
    system = plistlib.loads(member("/System/Library/CoreServices/SystemVersion.plist"))
    require(system["ProductBuildVersion"] == root["product_build"] == origin["system_build"] and
            system["ProductVersion"] == root["product_version"] == origin["system_version"], "build identity mismatch")
    k = kernel(shared.read_bytes())
    kc = kernel(member("/System/Library/KernelCollections/BootKernelExtensions.kc",128*1024*1024), True)
    jobs = {}
    for name in ["com.apple.notifyd","com.apple.bsd.dirhelper","com.apple.configd"]:
        data = member("/System/Library/LaunchDaemons/"+name+".plist")
        job = plistlib.loads(data)
        exe = job.get("Program") or job["ProgramArguments"][0]
        jobs[name] = {"label":job["Label"], "plist_sha256":digest(data), "program":exe,
                      "program_present":module.VOLUME+exe in catalog,"run_at_load":job.get("RunAtLoad",False),
                      "keep_alive":job.get("KeepAlive",False), "mach_services":sorted(job.get("MachServices",{}))}
    scripts = {}
    for path, actions in {
        "/private/etc/rc.cdrom.sh": ("mount -u -o ro /", "/usr/libexec/rc.prelogindata", "touch /var/run/rc.cdrom.done"),
        "/usr/libexec/rc.prelogindata": ('/private/var/db/diagnostics', '/private/var/db/uuidtext'),
    }.items():
        data = member(path)
        lines = data.decode().splitlines()
        found = {}
        for text in actions:
            indices = [i for i,line in enumerate(lines,1) if text in line and not line.lstrip().startswith("#")]
            require(len(indices) == 1, "unrecognized Recovery initialization script")
            found[text] = indices[0]
        scripts[path] = {"sha256":digest(data),"line_references":found}
    after = image.stat()
    require((before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns) ==
            (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns),"Recovery changed during inspection")
    return {"schema":"xnufusion-recovery-compatibility-v1","recovery_build":root["product_build"],
            "recovery_product":root["product_version"],"source_dmg_sha256":pinned["sha256"],
            "root_sha256":root["sha256"], "root_bytes":root["bytes"],"shared_kernel":k,"recovery_kernel":kc,
            "darwin_release_match":k["darwin_release"] == kc["darwin_release"],
            "xnu_revision_match":k["xnu_revision"] == kc["xnu_revision"], "policy_abi":"unverified",
            "startup_signatures":signatures, "recovery_scripts":scripts, "sampled_launchd_jobs":jobs, "cms_trust":"not_verified",
            "activation":"not_run","normal_installed_userspace":"not_supplied_by_recovery"}

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    for name in ["image","shared","accepted","receipt","inspector"]:
        ap.add_argument(name,type=Path)
    print(json.dumps(inspect(**vars(ap.parse_args())),indent=2))
