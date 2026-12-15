#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-only
"""XNU Fusion Astra 1 ISO from the build.100UHhXH ISO and a new bzImage.

Claude (Anthropic), Astra 1 candidate. Owner tool, regular files only; it
does not boot, write a disk, load a module or touch firmware.

  make-astra-media.py PARENT_ISO ASTRA_BZIMAGE NEW_OUTPUT_DIR [--pair MODULE_OUT_DIR --display DISPLAY_OUT_DIR]
  make-astra-media.py --preflight-parent PARENT_ISO
  make-astra-media.py --preflight PARENT_ISO     (parent and Diagnostics menu)

Without --pair: the Diagnostics medium (boot/grub.cfg, ALLOWED_MODES
("diagnostics",)), owner layer as before. With --pair (Claude, Astra 1 rev3):
MODULE_OUT_DIR holds xnu-pair/ and xnu-pair.sha256 from astra-xnu-module.sh
for the same Astra owner build; the medium then carries the Recovery menu
(boot/grub-recovery.cfg), ALLOWED_MODES ("recovery", "development", "diagnostics"), and an
owner layer whose xnu.ko, owner.ids and init are replaced together. The pair
must name this bzImage, its owner.ids must read back from xnu.ko, and its
Monterey digest must be the kernel in the runtime layer. Use --pair only
after GPT reviewed that pair. Recovery also requires --display: the real
owner-built xnu-display-fb and its source/tool receipt. A pair without the
combined reader cannot qualify a Recovery menu.

PARENT_ISO must be build.100UHhXH/media/terminal.iso (pinned). Everything
the parent runtime and owner archives contain is kept byte for byte except:
  runtime.cpio.gz  opt/xnulinux/root.hfs     separate darwin.cpio.gz (private console only)
                   opt/xnulinux/terminal.py  replaced (candidate, stamped)
                   opt/xnulinux/platform.py  added (candidate, 0400 like terminal.py)
                   opt/xnulinux/xnu-display-fb added for Recovery, with a derived pin
  owner.cpio.gz    init                      replaced (candidate, stamped)
  boot/vmlinuz     the Astra 1 bzImage (release 7.3.5-lqx2-xnufusion-astra1)
  boot/grub/grub.cfg  the Astra 1 menu
The ISO volume id is XNUFUSION_A1 (init finds the boot USB by it).

Without --pair, xnu.ko and owner.ids remain bound to the parent Linux build
and the output carries only Diagnostics.
"""
import argparse, ast, gzip, hashlib, json, os, re, runpy, shutil, struct, subprocess, sys
from pathlib import Path

CAND = Path(__file__).resolve().parent.parent
PARENT_ISO = "5c6e54baadb90fe1accd2c495ca64efc94f85d415bde7a4a5aecc25439f09adb"
PARENT = {   # members of the parent ISO (build.100UHhXH readback)
    "boot/grub/grub.cfg": "16c7369a475aee984bd47f36cc7ed890d650c6252169bf53b875e1d6eb0cebc0",
    "boot/vmlinuz": "fe4c4cf53a57b1f43f829634964e7c2ebaae3df18b746093c8ec464e74581b2e",
    "boot/early-microcode.cpio": "58cee14c07bbebe6e7d08346fc7b29b0bf40166847d815c09959d877e2aed0b7",
    "boot/runtime.cpio.gz": "a90663a644c5ab5660bbdc72eba8aa1d1ef78bb8c035822967d4e146ce789211",
    "boot/owner.cpio.gz": "691ef581ed3a8f8e0e70ce2ef9d213d61381b03f5412b936f08c6090741ef873",
}
PARENT_TERMINAL = "39bd7bbb886d81ae634530e3c8742a128b375731c61273bb91878733813059db"
PARENT_INIT = "f90a4def2fdd3c6745d906a91bc76b0cabf7b675a7ff584dbab51bda5bb5966f"
RELEASE = "7.3.5-lqx2-xnufusion-astra1"
VOLID = "XNUFUSION_A1"
ISO_NAME = "xnu-fusion-astra1-monterey-x86_64.iso"


def fail(msg):
    raise SystemExit(f"make-astra-media: {msg}")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sha_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def cpio_entries(data):
    """newc entries as (header, name, body, raw) in order. The trailer's raw
    bytes include the zero padding after it, so an unchanged archive is
    reproduced exactly."""
    out, at = [], 0
    while True:
        h = data[at:at + 110]
        if len(h) != 110 or h[:6] != b"070701" or not re.fullmatch(rb"[0-9a-fA-F]{104}", h[6:]):
            fail(f"newc header at {at}")
        size, nlen = int(h[54:62], 16), int(h[94:102], 16)
        raw_name = data[at + 110:at + 110 + nlen]
        if nlen < 2 or len(raw_name) != nlen or raw_name[-1] or b"\x00" in raw_name[:-1]:
            fail(f"newc name at {at}")
        name = raw_name[:-1].decode()
        body = (at + 110 + nlen + 3) & ~3
        end = (body + size + 3) & ~3
        if end > len(data):
            fail(f"truncated newc member {name}")
        if name == "TRAILER!!!":
            if size or any(data[end:]):
                fail("data in or after the cpio trailer")
            out.append((h, name, b"", data[at:]))
            return out
        out.append((h, name, data[body:body + size], data[at:end]))
        at = end


def newc(header, name, data, ino=None):
    h = bytearray(header)
    if ino is not None:
        h[6:14] = b"%08x" % ino
    h[54:62] = b"%08x" % len(data)
    h[94:102] = b"%08x" % (len(name) + 1)
    rec = bytes(h) + name.encode() + b"\0"
    rec += bytes(-len(rec) % 4) + data
    return rec + bytes(-len(rec) % 4)


def rewrite(data, replace, add=None, omit=()):
    """Same entries, order and metadata; replaced bodies; `add` (name, data,
    model entry) inserted before the trailer with a new inode number."""
    entries = cpio_entries(data)
    names = [n for _, n, _, _ in entries]
    for n in (*replace, *omit):
        if names.count(n) != 1:
            fail(f"member {n}")
    out = bytearray()
    for h, n, body, raw in entries:
        if n in omit:
            continue
        if n == "TRAILER!!!" and add:
            name, body2, model = add
            if name in names:
                fail(f"{name} already present")
            model_h = next(h2 for h2, n2, _, _ in entries if n2 == model)
            ino = max(int(h2[6:14], 16) for h2, _, _, _ in entries) + 1
            out += newc(model_h, name, body2, ino)
        out += newc(h, n, replace[n]) if n in replace else raw
    return bytes(out + bytes(-len(out) % 512))


def extract(iso, member, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["xorriso", "-osirrox", "on", "-indev", str(iso), "-extract", "/" + member, str(dest)],
                   check=True, capture_output=True)
    os.chmod(dest, 0o644)


def bzimage_release(path):
    """The release string of a bzImage (setup header kernel_version)."""
    d = Path(path).read_bytes()
    if d[0x202:0x206] != b"HdrS":
        fail("not a bzImage")
    off = int.from_bytes(d[0x20e:0x210], "little") + 0x200
    return d[off:d.index(b"\0", off)].decode().split()[0]


# One selection decides the menu file, the menu entries, the modes init
# accepts and whether the owner layer carries a new pair.
MENUS = {("diagnostics",): "boot/grub.cfg", ("recovery", "development", "diagnostics"): "boot/grub-recovery.cfg"}


def check_menu(data, modes=("diagnostics",)):
    if modes not in MENUS:
        fail(f"unknown mode selection {modes!r}")
    cfg = "\n".join(line.split("#", 1)[0] for line in data.decode().splitlines())
    entries = re.findall(r"(?m)^\s*menuentry\s+(.+)", cfg)
    if re.findall(r"xnufusion\.iso=([^\s\x22\x27]+)", cfg) != [VOLID]:
        fail("unexpected GRUB volume id")
    found = re.findall(r"xnufusion\.mode=([^\s\x22\x27]+)", cfg)
    calls = re.findall(r"(?m)^\s*fusion_load\s+(\S+)", cfg)
    if found != ["$1"] or tuple(calls) != modes:
        fail("unexpected Linux boot modes")
    if modes == ("diagnostics",):
        if len(entries)!=1 or 'Diagnostics' not in entries[0]:
            fail("diagnostics menu")
    else:
        if entries != ['"XNULINUX | XNU Fusion - Monterey Recovery / Live" {', '"Install XNULINUX to SSD/NVMe [unavailable in this build]" {', '"Darwin console (framebuffer)" {', '"Continue macOS installation [unavailable in this build]" {', '"Boot installed XNULINUX desktop [unavailable in this build]" {', '"Linux maintenance console" {', '"Advanced options / About and credits" {']:
            fail("unexpected choices")
        if cfg.count('xnufusion.tty=$3 ') != 1 or cfg.count('set default=0') != 1:
            fail("wrong terminal selector or default")
        loads=re.findall(r"(?m)^\s*(?:if ! |elif )initrd ([^;]+); then",cfg)
        common="/boot/early-microcode.cpio /boot/runtime.cpio.gz /boot/owner.cpio.gz"
        if loads!=[common+" /boot/darwin.cpio.gz",common] or 'if [ "$1" = development ]; then\n            if ! initrd' not in cfg:
            fail("Darwin archive must be exclusive to the console")
        parts=cfg.split('menuentry ')[1:]
        routes={0:'recovery "loglevel=7" ttyS0', 2:'development "loglevel=4" tty1',
                5:'diagnostics "loglevel=4" tty1'}
        for index,part in enumerate(parts):
            if index in routes:
                if part.count('fusion_load '+routes[index])!=1:
                    fail('wrong console or mode')
            elif any(line.strip() and not (index==6 and line.strip()=='fusion_banner') and not line.strip().startswith(('echo ', 'sleep ', '}'))
                     for line in part.splitlines()[1:]):
                fail("information entry contains executable boot action")
        if 'set timeout_style=menu' not in cfg or 'set timeout=10' not in cfg:
            fail("require visible boot menu")
    if re.findall(r"xnufusion\.data=(\S+)", cfg) != ["$fusion_data"] or \
            "probe --set=fusion_data --part-uuid" not in cfg:
        fail("the menu must pass the boot USB data partition GUID")
    return data


def check_catalog(report, iso_bytes):
    """Keep the parent's two boot platforms. This is not a firmware test."""
    found = set()
    indexes = set()
    for line in report.splitlines():
        tag, _, record = line.partition(":")
        if tag.strip() != "El Torito boot img":
            continue
        fields = record.split()
        if len(fields) != 8 or fields[2:4] != ["y", "none"]:
            fail("unexpected El Torito boot record")
        index, platform = fields[:2]
        if not all(n.isascii() and n.isdecimal() for n in (index, *fields[-2:])):
            fail("malformed El Torito boot record")
        sectors, lba = map(int, fields[-2:])
        if (int(index) < 1 or int(index) in indexes or platform in found or
                not sectors or lba < 1 or lba * 2048 + sectors * 512 > iso_bytes):
            fail("duplicate or out-of-range El Torito entry")
        found.add(platform)
        indexes.add(int(index))
    if found != {"BIOS", "UEFI"}:
        fail("expected both BIOS and UEFI entries like build.100UHhXH")


def boot_catalog(iso):
    result = subprocess.run(["xorriso", "-indev", str(iso), "-report_el_torito", "plain"],
                            env=dict(os.environ, LC_ALL="C"), capture_output=True, text=True, check=True)
    check_catalog(result.stdout, iso.stat().st_size)
    return result.stdout


def preflight_parent(parent_iso):
    """The parent ISO only. The module recipe calls this; it must not depend
    on which menu the next medium will carry."""
    if not parent_iso.is_file() or sha_file(parent_iso) != PARENT_ISO:
        fail("the parent ISO is not build.100UHhXH/media/terminal.iso")


def preflight(parent_iso, modes=("diagnostics",)):
    preflight_parent(parent_iso)
    return check_menu((CAND / MENUS.get(modes, "boot/grub.cfg")).read_bytes(), modes)


def elf_sections(data):
    """{name: bytes} of an x86-64 ELF64 little-endian file."""
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1 or struct.unpack_from("<H", data, 18)[0] != 62:
        fail("xnu.ko is not an x86-64 ELF64 file")
    shoff, = struct.unpack_from("<Q", data, 0x28)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x3a)
    if shentsize != 64 or not shnum or shstrndx >= shnum or shoff + shnum * 64 > len(data):
        fail("xnu.ko section table")
    heads = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * 64) for i in range(shnum)]
    strtab = heads[shstrndx]
    names = data[strtab[4]:strtab[4] + strtab[5]]
    out = {}
    for h in heads:
        name = names[h[0]:names.index(b"\0", h[0])].decode()
        if h[1] != 8:                       # SHT_NOBITS has no file bytes
            if h[4] + h[5] > len(data):
                fail(f"xnu.ko section {name} beyond the file")
            if name in out:
                fail(f"xnu.ko has two {name} sections")
            out[name] = data[h[4]:h[4] + h[5]]
    return out


def build_id(note):
    namesz, descsz, typ = struct.unpack_from("<III", note, 0)
    name = note[12:12 + namesz]
    desc = note[12 + ((namesz + 3) & ~3):][:descsz]
    if typ != 3 or name != b"GNU\0" or len(desc) != 20:
        fail("xnu.ko build ID note")
    return desc.hex()


def read_pair(root, bzimage):
    # Keep the original module provenance and add a separate FKI relink receipt.
    base = CAND.parent.parent
    parent = base / "owner-wsl/runs/build-20261214T185848.049538Z/build/kbuild"
    boot = "arch/x86/boot/bzImage"
    pair = read_original_pair(root, parent / boot)
    review=json.loads((CAND/"reviewed-pair.json").read_text())
    if not re.fullmatch(r"fki-run\.[a-zA-Z0-9]{8}",review["fki"]) or not re.fullmatch(r"module-run\.[a-zA-Z0-9]{8}",review["module"]):
        fail("unexpected owner attempt name")
    if Path(root).resolve()!=CAND.parent/review["module"] or sha_file(Path(root)/"xnu-pair.sha256")!=review["pair_sha256"]:
        fail("unreviewed module")
    k = CAND.parent / review["fki"] / "build/kbuild"
    receipt = k.parent / "fki-relink.json"
    if Path(bzimage).resolve() != k / boot or sha_file(receipt) != review["receipt_sha256"]:
        fail("wrong FKI build")
    r = json.loads(receipt.read_bytes())
    binding=CAND.parent/"components/r112-binding.json"
    if r.get("binding_sha256")!=sha_file(binding) or (r.get("idle"),r.get("halt"))!=("0x724de8","0xaf4ce9"):
        fail("wrong HFS gate binding")
    if set(r["files"])!={"drivers/fki/x86_64/exec/cpu.o","arch/x86/boot/bzImage","vmlinux",".config","Module.symvers"}:
        fail("wrong FKI receipt members")
    orig = pair["record"]
    if r["kernel"] != orig["monterey_sha256"] or r["reused"] != 2410:
        fail("FKI relink provenance")
    for name,digest in r["files"].items():
        if sha_file(k/name) != digest:
            fail("relink file mismatch: "+name)
    for name in (".config","Module.symvers","include/generated/utsrelease.h","include/config/kernel.release"):
        if (parent/name).read_bytes() != (k/name).read_bytes():
            fail("module compatibility: "+name)
    linux = k/"vmlinux"
    ids = re.findall(r"Build ID: ([a-f0-9]{40})",subprocess.check_output(["readelf","-n",linux],text=True))
    if ids != [r["linux_id"]] or ids[0] == orig["linux_build_id"]:
        fail("relink Linux ID")
    exports = set(re.findall(r" __ksymtab_(fki_\w+)$",subprocess.check_output(["nm",linux],text=True),re.M))
    imports = (Path(root)/"xnu-pair/fki-imports").read_text().splitlines()
    if len(imports)!=6 or exports!=set(imports):
        fail("FKI exports")
    def records(path):
        s=path.read_text()
        def rows(label):
            part=s.split(label+"[] = {")[1].split("};")[0]
            return [[int(x,0) for x in re.findall("0x[0-9a-fA-F]+|[48](?=,)",l)] for l in part.splitlines() if "0x" in l]
        spans,fix=rows("xnu_vector_spans"),rows("xnu_vector_fixups")
        if len(spans)!=69 or len(fix)!=66:
            fail("vector table count")
        return b"".join(struct.pack("<II32B",*v) for v in spans),b"".join(struct.pack("<IIQ",*v) for v in fix)
    spans,fix=records(CAND.parent/"components/r112-xnu_vector_input.h")
    old,_=records(base/"run/source/src/drivers/fki/x86_64/exec/xnu_vector_input.h")
    b=Path(bzimage).read_bytes()
    off,size=struct.unpack_from("<II",b,0x248)
    off+=512*((b[497] or 4)+1)
    payload=gzip.decompress(b[off:off+size])
    prior,_=records(base/"sidt-review/components/r112-xnu_vector_input.h")
    for data in (linux.read_bytes(),payload):
        hits=[data.count(struct.pack("<Q",0xffffff8000000000+offset)) for offset in
              (0x724de8,0xaf4ce9,0xaf4ca9,0xaf46e9)]
        if hits!=[1,2,0,0] or prior in data:
            fail("wrong return gates or stale SIDT vectors")
        if data.count(spans)!=1 or data.count(fix)!=1 or old in data:
            fail("embedded FKI vectors")
    newids=ids[0].encode()+b"\n"+pair["ids"].split(b"\n",1)[1]
    record=dict(orig,format="astra1-xnu-pair-fki-relink-1",module_parent=orig,
        fki_receipt_sha256=sha_file(receipt),linux_build_id=ids[0],owner_ids_sha256=sha(newids),
        bzimage_sha256=sha(b),vmlinux_sha256=r["files"]["vmlinux"])
    print("Verified embedded FKI: 69 spans, 66 fixups, 6 exports, Linux",ids[0])
    return dict(ko=pair["ko"],ids=newids,record=record)

def read_original_pair(root, bzimage):
    """Bind the pair to the completed owner build and reviewed R112 object.

    Linux and module IDs come from their ELF files. Monterey is pinned here
    and checked against the actual runtime bytes in prepare_archives(). A
    consistent manifest does not replace review of the real owner-built pair.
    """
    parent_api = runpy.run_path(str(CAND / "recipes/verify-module-parent.py"))
    regular = parent_api["regular_file"]
    root = Path(root)
    if root.is_symlink() or not root.is_dir():
        fail("pair directory must be a real directory")
    root = root.resolve()
    if not (root / "xnu-pair.sha256").is_file():
        fail("no xnu-pair.sha256 in the pair directory")
    with regular(root, "xnu-pair.sha256") as f:
        manifest = f.read(16385)
    if len(manifest) > 16384:
        fail("pair manifest is too large")
    need = {"xnu-pair/" + name for name in (
        "pair.json", "parent.sha256", "mo/xnu.o", "fki-imports", "module.info",
        "loader.log", "modpost.log", "module.log", "xnu.ko", "owner.ids", "fki-versions")}
    listed = {}
    for line in manifest.decode("ascii").splitlines():
        m = re.fullmatch(r"([0-9a-f]{64})  (xnu-pair/[A-Za-z0-9_./-]+)", line)
        if not m or m[2] not in need or m[2] in listed:
            fail("malformed, unsafe, duplicate or unexpected pair manifest path")
        digest, name = m.groups()
        listed[name] = digest
    if set(listed) != need:
        fail("pair manifest must name all 11 owner-recipe files")
    for name, digest in listed.items():
        h = hashlib.sha256()
        with regular(root, name) as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
        if h.hexdigest() != digest:
            fail(f"pair file {name} does not match xnu-pair.sha256")

    def pair_bytes(name):
        with regular(root, "xnu-pair/" + name) as f:
            return f.read()

    record = json.loads(pair_bytes("pair.json"))
    ko, ids = pair_bytes("xnu.ko"), pair_bytes("owner.ids")
    if record.get("format") != "astra1-xnu-pair-1" or record.get("release") != RELEASE:
        fail("pair record format or release")

    # A loose bzImage cannot prove which owner output supplied its module.
    # The pinned complete manifest names T's 18 files; verify reads only the
    # fourteen consumed inputs, never the large ISO/USB image records.
    bzimage = Path(bzimage)
    if tuple(bzimage.parts[-5:]) != ("kbuild", "arch", "x86", "boot", "bzImage"):
        fail("pair packaging needs bzImage from its complete owner build directory")
    work = bzimage.parents[4]
    try:
        receipt = parent_api["verify"](work)
    except (OSError, ValueError, UnicodeError) as exc:
        fail("pair parent: " + str(exc))
    if pair_bytes("parent.sha256") != receipt.encode("ascii"):
        fail("pair parent receipt does not match all 14 verified owner inputs")
    parent = {name: digest for digest, name in
              (line.split("  ", 1) for line in receipt.splitlines())}
    expected = {
        "astra_owner_sha256": parent_api["PARENT_MANIFEST_SHA256"],
        "bzimage_sha256": parent["kbuild/arch/x86/boot/bzImage"],
        "vmlinux_sha256": parent["kbuild/vmlinux"],
        "module_symvers_sha256": parent["kbuild/Module.symvers"],
        "xnu_o_sha256": "54001b1982ed7f04716cadcba085efe3f31bd3eae6bb0e7a65c20e85f8c88ea2",
        "monterey_sha256": "e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e",
    }
    for key, digest in expected.items():
        if record.get(key) != digest:
            fail("pair record differs from its reviewed input: " + key)
    if listed["xnu-pair/mo/xnu.o"] != expected["xnu_o_sha256"]:
        fail("pair xnu.o is not the reviewed R112 object")
    elf = subprocess.run(["readelf", "-n", str(work / "kbuild/vmlinux")],
                         env=dict(os.environ, LC_ALL="C"), capture_output=True, text=True)
    linux_ids = re.findall(r"Build ID: ([0-9a-f]{40})\b", elf.stdout)
    if elf.returncode or len(linux_ids) != 1:
        fail("cannot derive one Linux build ID from the verified vmlinux")
    linux_id = linux_ids[0]
    with regular(work, "astra-owner.build-id") as f:
        if f.read() != f"linux build id {linux_id}\n".encode("ascii"):
            fail("Linux build ID differs from the verified owner receipt")
    if record.get("linux_build_id") != linux_id:
        fail("pair Linux build ID differs from the verified vmlinux")

    sec = elf_sections(ko)
    if struct.unpack_from("<H", ko, 16)[0] != 1:  # ET_REL, a kernel module
        fail("xnu.ko is not a relocatable ELF module")
    module_id = build_id(sec.get(".note.gnu.build-id", b""))
    lines = ids.decode("ascii").split("\n")
    want = [linux_id, module_id, expected["monterey_sha256"], sha(ko), ""]
    if lines != want or record.get("xnu_ko_sha256") != sha(ko) or record.get("owner_ids_sha256") != sha(ids):
        fail("owner.ids is not Linux ID, module ID, Monterey, xnu.ko in this order")
    if module_id != record.get("module_build_id"):
        fail("xnu.ko build ID differs from the pair")
    info = sec.get(".modinfo", b"").split(b"\0")
    if f"vermagic={RELEASE} SMP preempt ".encode() not in info or b"name=xnu" not in info:
        fail("xnu.ko vermagic or name")
    if any(k in sec for k in ("__versions", "__version_ext_crcs", "__version_ext_names")):
        fail("xnu.ko carries symbol version CRCs")
    for k in ("linux_build_id", "module_build_id"):
        if not re.fullmatch("[0-9a-f]{40}", record[k]):
            fail(k)
    return dict(ko=ko, ids=ids, record=record)


def prepare_archives(parent, pair=None, display=None):
    if bool(pair) != bool(display):
        fail("Recovery requires both the reviewed kernel/module pair and the built display reader")
    profile = runpy.run_path(str(CAND / "recipes/r112_profile.py"))
    # Stamped controller, platform console and init (one profile: development).
    console = (CAND / "controller/console.py").read_bytes()
    term = profile["stamp_controller"]((CAND / "controller/terminal.py").read_bytes(), "development", sha(console))
    display_api = runpy.run_path(str(CAND / "recipes/astra-display.py")) if display else None
    if display:
        term = display_api["stamp_display"](term, display)
    plat = (CAND / "controller/platform.py").read_bytes()
    init = profile["stamp_init"]((CAND / "boot/init").read_bytes(), term)
    init = init.decode()
    if init.count("PLATFORM_SHA256=None\n") != 1:
        fail("init does not take the platform console digest")
    init = init.replace("PLATFORM_SHA256=None\n", f'PLATFORM_SHA256="{sha(plat)}"\n')
    modes = ("recovery", "development", "diagnostics") if pair else ("diagnostics",)
    if init.count("ALLOWED_MODES=None\n") != 1:
        fail("init does not take the allowed modes")
    init = init.replace("ALLOWED_MODES=None\n", f"ALLOWED_MODES={modes!r}\n").encode()
    runtime = gzip.decompress((parent / "boot/runtime.cpio.gz").read_bytes())
    owner = gzip.decompress((parent / "boot/owner.cpio.gz").read_bytes())
    for name in ("runtime", "owner"):
        key = f"boot/{name}.cpio.gz"
        if sha_file(parent / key) != PARENT[key]:
            fail(f"parent archive {key}")
    old = {n: b for _, n, b, _ in cpio_entries(runtime)}
    if sha(old["opt/xnulinux/console.py"]) != sha(console) or sha(old["opt/xnulinux/terminal.py"]) != PARENT_TERMINAL:
        fail("parent runtime controller")
    if sha({n: b for _, n, b, _ in cpio_entries(owner)}["init"]) != PARENT_INIT:
        fail("parent owner init")
    changes = {"opt/xnulinux/terminal.py": term}
    if pair:
        fw = "lib/firmware/xnu/kernel-x86_64.macho"
        if sha(old[fw]) != "b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90":
            fail("wrong original R112 firmware")
        changes[fw] = (CAND.parent / "components/r112-kernel-x86_64.unstripped").read_bytes()
        if sha(changes[fw]) != pair["record"]["monterey_sha256"]:
            fail("wrong HFS firmware")
    new_runtime = rewrite(runtime, changes,
                          ("opt/xnulinux/platform.py", plat, "opt/xnulinux/terminal.py"),
                          omit=("opt/xnulinux/root.hfs",))
    added = {"opt/xnulinux/platform.py"}
    if display:
        new_runtime = rewrite(new_runtime, {},
                              ("opt/xnulinux/xnu-display-fb", display["binary"], "opt/xnulinux/rootd"))
        added.add("opt/xnulinux/xnu-display-fb")
        packed_runtime = {n: (int(h[14:22], 16), b) for h, n, b, _ in cpio_entries(new_runtime)
                          if n != "TRAILER!!!"}
        display_api["validate_runtime"](display, packed_runtime)
    owner_changes = {"init": init}
    if pair:
        firmware = {n: b for _, n, b, _ in cpio_entries(new_runtime)}.get("lib/firmware/xnu/kernel-x86_64.macho")
        if firmware is None or sha(firmware) != pair["record"]["monterey_sha256"]:
            fail("the pair names another Monterey kernel than the runtime layer carries")
        owner_changes.update({"xnu.ko": pair["ko"], "owner.ids": pair["ids"]})
    new_owner = rewrite(owner, owner_changes)
    # Member list check: exactly the declared differences.
    a = {n: sha(b) for _, n, b, _ in cpio_entries(runtime)}
    b = {n: sha(x) for _, n, x, _ in cpio_entries(new_runtime)}
    if set(b) - set(a) != added or set(a) - set(b) != {"opt/xnulinux/root.hfs"} or \
            {n for n in a.keys() & b.keys() if a[n] != b[n]} != set(changes):
        fail("runtime member list")
    a = {n: sha(x) for _, n, x, _ in cpio_entries(owner)}
    b = {n: sha(x) for _, n, x, _ in cpio_entries(new_owner)}
    if set(a) != set(b) or {n for n in a if a[n] != b[n]} != set(owner_changes):
        fail("owner member list")
    # Check the actual packed members and pins, not just the source bytes.
    valid = runpy.run_path(str(CAND / "tests/boot-chain-test.py"))["validate_package"]
    # These newc layers are unpacked into the same filesystem by Linux.
    # Require an unambiguous final init and no overlay of the runtime package.
    names = set()
    for layer in (new_runtime, new_owner):
        for h, name, body, _ in cpio_entries(layer):
            if name == "TRAILER!!!":
                continue
            if name in names or name.startswith("/") or any(x in ("", ".", "..") for x in name.split("/")):
                fail(f"ambiguous archive path: {name!r}")
            names.add(name)
            if name in ("init", "opt/xnulinux/terminal.py", "opt/xnulinux/platform.py", "opt/xnulinux/console.py",
                        "opt/xnulinux/xnu-display-fb"):
                mode = int(h[14:22], 16)
                if int(h[22:30],16) or mode & 0o170000 != 0o100000 or mode & 0o022:
                    fail(f"wrong member metadata: {name}")
                if name in ("init", "opt/xnulinux/xnu-display-fb") and not mode & 0o100:
                    fail(name + " is not executable")
    packed_init = {n: body for _, n, body, _ in cpio_entries(new_owner)}["init"]
    valid(gzip.compress(new_runtime, compresslevel=1, mtime=0), packed_init, CAND)
    packed = {n: body for _, n, body, _ in cpio_entries(new_owner)}
    if pair and (packed["xnu.ko"] != pair["ko"] or packed["owner.ids"] != pair["ids"]):
        fail("packed pair differs from the reviewed pair")
    if "opt/xnulinux/root.hfs" in names:
        fail("development root in diagnostic archive")
    if pair:
        runpy.run_path(str(CAND / "tests/monterey-root.py"))["check"](new_runtime, new_owner)
    return new_runtime, new_owner, term, plat, console, init


def darwin_layer(parent):
    # The parent HFS carries wm1/dsh. Keep it out of the Recovery initramfs.
    path=parent/"boot/runtime.cpio.gz"
    if sha_file(path)!=PARENT["boot/runtime.cpio.gz"]:
        fail("wrong parent runtime for Darwin")
    rows=cpio_entries(gzip.decompress(path.read_bytes()))
    name="opt/xnulinux/root.hfs"
    selected=[row for row in rows if row[1] in (name,"TRAILER!!!")]
    if [r[1] for r in selected]!=[name,"TRAILER!!!"]:
        fail("Darwin member selection")
    h,_,data,_=selected[0]
    if int(h[14:22],16)!=0o100400 or int(h[22:38],16) or int(h[38:46],16)!=1 or sha(data)!="0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2":
        fail("Darwin console root pin or metadata")
    layer=b"".join(row[3] for row in selected)
    layer+=bytes(-len(layer)%512)
    if [(n,sha(b)) for _,n,b,_ in cpio_entries(layer)]!=[(name,sha(data)),("TRAILER!!!",sha(b""))]:
        fail("Darwin archive readback")
    return gzip.compress(layer,compresslevel=3,mtime=0)


def main(parent_iso, bzimage, outdir, pair_dir=None, display_dir=None):
    if bool(pair_dir) != bool(display_dir):
        fail("Recovery requires --pair and --display together")
    parent_iso, bzimage = Path(parent_iso).resolve(), Path(bzimage).resolve()
    out = Path(outdir).absolute()
    if out.exists() or out.is_symlink():
        fail(f"{out} exists; give a new directory")
    modes = ("recovery", "development", "diagnostics") if pair_dir else ("diagnostics",)
    menu = preflight(parent_iso, modes)
    if not bzimage.is_file():
        fail("expected a regular bzImage file")
    if bzimage_release(bzimage) != RELEASE:
        fail(f"bzImage release {bzimage_release(bzimage)!r}, expected {RELEASE}")
    pair = read_pair(pair_dir, bzimage) if pair_dir else None
    display = runpy.run_path(str(CAND / "recipes/astra-display.py"))["read_display"](display_dir) if display_dir else None
    out.mkdir()
    parent, stage = out / "parent", out / "stage"
    for m, pin in PARENT.items():
        extract(parent_iso, m, parent / m)
        if pin and sha_file(parent / m) != pin:
            fail(f"parent member {m}")
    new_runtime, new_owner, term, plat, console, init = prepare_archives(parent, pair, display)
    files = {
        "boot/grub/grub.cfg": menu,
        "boot/vmlinuz": Path(bzimage).read_bytes(),
        "boot/early-microcode.cpio": (parent / "boot/early-microcode.cpio").read_bytes(),
        "boot/runtime.cpio.gz": gzip.compress(new_runtime, compresslevel=3, mtime=0),
        "boot/owner.cpio.gz": gzip.compress(new_owner, compresslevel=9, mtime=0),
    }
    if pair:
        files["boot/darwin.cpio.gz"]=darwin_layer(parent)
    if pair and sha(files["boot/vmlinuz"]) != pair["record"]["bzimage_sha256"]:
        fail("packed Linux image changed")
    for m, data in files.items():
        p = stage / m
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    subprocess.run(["grub-script-check", str(stage / "boot/grub/grub.cfg")], check=True)
    iso = out / ISO_NAME
    with open(out / "grub-mkrescue.log", "wb") as log:
        subprocess.run(["grub-mkrescue", "-o", str(iso), "-volid", VOLID, str(stage)],
                       check=True, stdout=log, stderr=subprocess.STDOUT, env=dict(os.environ, TMPDIR=str(out)))
    with iso.open("rb") as f:
        f.seek(32768)
        pvd = f.read(2048)
        if pvd[:6] != b"\x01CD001" or pvd[40:72].rstrip() != VOLID.encode():
            fail("ISO volume label readback")
    catalog = out / "el-torito.txt"
    catalog.write_text(boot_catalog(iso))
    back = out / "readback"
    for m in files:
        extract(iso, m, back / m)
        if sha_file(back / m) != sha(files[m]):
            fail(f"readback {m}")
    members = {"opt/xnulinux/terminal.py": sha(term), "opt/xnulinux/platform.py": sha(plat),
               "opt/xnulinux/console.py": sha(console), "init": sha(init), "modes": list(modes)}
    # Resource expectations come from the same sealed init that performs
    # insmod and controller readback, never from a successful-looking log.
    definitions = [n for n in ast.parse(init).body if isinstance(n, ast.Assign) and
                   any(isinstance(t, ast.Name) and t.id == "RESOURCES" for t in n.targets)]
    if len(definitions) != 1:
        fail("init resource definition")
    resources = ast.literal_eval(definitions[0].value)
    members["boot_resources"] = {m: dict(linux_cpu=int(resources[m][0]), ram_mb=int(resources[m][1]))
                                  for m in modes if m in resources}
    if pair:
        members.update({"xnu.ko": sha(pair["ko"]), "owner.ids": sha(pair["ids"]),
                        "pair.json": pair["record"]})
    if display:
        members.update({"opt/xnulinux/xnu-display-fb": display["sha256"], "display.json": display["record"]})
        members["darwin_console"] = dict(mode="raw", tty="tty1", bootargs="rd=md0 serial=3",
                                          archive_sha256=sha(files["boot/darwin.cpio.gz"]))
        members["md0"] = dict(mode="recovery-cow", bootargs="rd=md0 xnucow=1 serial=3",
                              source="21G83", persistent=False, limit_bytes=67108864)
    record = out / "astra-members.json"
    record.write_text(json.dumps(members, indent=2, sort_keys=True) + "\n")
    sums = [(sha(files[m]), f"{d}/{m}") for d in ("stage", "readback") for m in files]
    sums += [(sha_file(catalog), catalog.name), (sha_file(record), record.name), (sha_file(iso), ISO_NAME)]
    (out / "astra-media.sha256").write_text("".join(f"{h}  {n}\n" for h, n in sums))
    subprocess.run(["sha256sum", "--strict", "--quiet", "-c", "astra-media.sha256"], cwd=out, check=True)
    shutil.rmtree(parent)
    print((out / "astra-media.sha256").read_text(), end="")
    print(f"ASTRA ISO READY  {iso}")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--preflight":
        preflight(Path(sys.argv[2]).resolve())
        raise SystemExit(0)
    if len(sys.argv) == 3 and sys.argv[1] == "--preflight-parent":
        preflight_parent(Path(sys.argv[2]).resolve())
        raise SystemExit(0)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("parent_iso")
    parser.add_argument("bzimage")
    parser.add_argument("outdir")
    parser.add_argument("--pair", dest="pair_dir")
    parser.add_argument("--display", dest="display_dir")
    main(**vars(parser.parse_args()))
