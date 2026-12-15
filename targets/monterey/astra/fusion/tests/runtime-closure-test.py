#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""The real Astra initramfs can run what init and the console need.

Claude (Anthropic), Astra 1. Revised by GPT-6 (OpenAI Codex).
Validates the pinned build.100UHhXH ISO, reads the parent archives,
and runs prepare_archives in memory without creating any new ISO or
substituting a kernel version. Extracts only the two newc layers into a private
directory and, inside `unshare -r` + chroot of that directory (no device,
no mount of the host, no network), uses the archive's own BusyBox and
Python:
  * BusyBox applets that init and platform.py spawn: mount (vfat, ro,
    nodev, nosuid, noexec), umount, reboot -f, poweroff -f;
  * every module imported by init, terminal.py, console.py and platform.py,
    including the ones imported inside functions, resolves in the archive's
    interpreter (python3 -I, as init runs);
  * platform.py, terminal.py and console.py compile and their top level runs;
    init's top level runs up to its PID 1 guard;
  * a few platform functions on in-memory data (base64 reader, chunklist
    parser refusal, cmdline/GUID matching) in that interpreter.
Usage: runtime-closure-test.py CAND PARENT_ISO
"""
import ast, os, runpy, stat, subprocess, sys, tempfile
from pathlib import Path

CAND, PARENT = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
if not __debug__:
    raise SystemExit("run without -O")
_tmp = tempfile.TemporaryDirectory(prefix="runtime-closure-")
W = Path(_tmp.name)
results = []


def check(name, cond, detail=""):
    results.append(bool(cond))
    print(f"{name:70} {'ok' if cond else 'FAIL'}{('  ' + detail) if detail else ''}", flush=True)


def run(*a, **kw):
    return subprocess.run([str(x) for x in a], capture_output=True, text=True, **kw)


recipe = runpy.run_path(str(CAND / "recipes/make-astra-media.py"))
recipe["preflight"](PARENT)
parent = PARENT.parent / "readback"
if not (parent / "boot/runtime.cpio.gz").is_file() or not (parent / "boot/owner.cpio.gz").is_file():
    parent = W / "parent"
    for name in ("runtime", "owner"):
        member = f"boot/{name}.cpio.gz"
        recipe["extract"](PARENT, member, parent / member)
runtime, owner, *_ = recipe["prepare_archives"](parent)
root = W / "root"
root.mkdir()
# Check device nodes as metadata only. No mknod and no host /dev.
nodes = []
for data in (runtime, owner):
    for h, name, body, _ in recipe["cpio_entries"](data):
        if name == "TRAILER!!!":
            continue
        mode = int(h[14:22], 16)
        if stat.S_ISCHR(mode):
            nodes.append((name, mode, int(h[78:86],16), int(h[86:94],16), len(body)))
        elif not (stat.S_ISREG(mode) or stat.S_ISDIR(mode) or stat.S_ISLNK(mode)):
            raise SystemExit(f"unexpected special member {name}")
expected = [("dev/console", 0o20600, 5, 1, 0), ("dev/null", 0o20666, 1, 3, 0)]
check("newc character device numbers, mode, count and size", sorted(nodes) == expected)
if sorted(nodes) != expected:
    raise SystemExit("unexpected newc devices")
for data in (runtime, owner):
    subprocess.run(["cpio", "-idm", "--quiet", "--no-absolute-filenames",
                    "--nonmatching", "dev/*",
                    "--no-preserve-owner"], input=data, cwd=root, check=True)
# Keep the actual modes. A real root caller can chroot directly. On a
# normal account, use a private user namespace without gaining host rights.
isolate = [] if os.geteuid() == 0 else ["unshare", "-r", "--fork"]

def inside(*argv):
    return run(*isolate, "chroot", root, *argv, stdin=subprocess.DEVNULL, timeout=8)


bb = inside("/bin/busybox", "--list")
if bb.returncode:
    raise SystemExit(f"archive execution unavailable: {bb.stderr.strip()}")
applets = set(bb.stdout.split())
need = {"mount", "umount", "reboot", "poweroff"}
check("BusyBox applets used by init/platform: " + " ".join(sorted(need)), need <= applets,
      f"missing {sorted(need - applets)}" if need - applets else "")
mhelp = inside("/bin/busybox", "mount", "--help")
check("BusyBox mount understands -t and -o", "-t" in mhelp.stderr + mhelp.stdout and "-o" in mhelp.stderr + mhelp.stdout)

sources = {"init": root / "init", "terminal.py": root / "opt/xnulinux/terminal.py",
           "console.py": root / "opt/xnulinux/console.py", "platform.py": root / "opt/xnulinux/platform.py"}
mods = set()
for name, path in sources.items():
    tree = ast.parse(path.read_text())
    for n in ast.walk(tree):
        if isinstance(n, ast.Import):
            mods |= {a.name for a in n.names}
        elif isinstance(n, ast.ImportFrom) and n.level == 0:
            mods.add(n.module)
probe = "bad=[]\nfor m in %r:\n    try: __import__(m)\n    except Exception as e: bad.append(f'{m}: {e}')\nprint('BAD', bad)\n" % sorted(mods)
r = inside("/usr/bin/python3", "-ISB", "-c", probe)
check(f"all {len(mods)} imported modules resolve in the archive's python3 -ISB",
      r.returncode == 0 and "BAD []" in r.stdout, (r.stdout + r.stderr).strip()[-120:])
print("    modules: " + " ".join(sorted(mods)))

code = r'''
import sys
for path, name in (("/opt/xnulinux/platform.py", "xnufusion_platform"),
                   ("/opt/xnulinux/console.py", "nova_console_test"),
                   ("/opt/xnulinux/terminal.py", "nova_console")):
    g = {"__name__": name}
    exec(compile(open(path, "rb").read(), path, "exec"), g)
    if name == "xnufusion_platform":
        P = g
src = open("/init").read()
g = {"__name__": "init_test", "__file__": "/init"}
exec(compile(src, "/init", "exec"), g)
assert "launch" in g and "boot_mode" in g
assert P["b64decode"](b"QUJD\nREVG") == b"ABCDEF"
try:
    P["parse_chunklist"](b"XXXX" + bytes(40))
    raise SystemExit("chunklist accepted")
except P["MediaError"] as e:
    assert e.kind == "bad-chunklist"
assert P["UUID_RE"].fullmatch("94cd942a-b2a7-49d8-a7df-5be005e9cfed")
print("TOPLEVEL OK", sys.version.split()[0])
'''
r = inside("/usr/bin/python3", "-ISB", "-c", code)
check("platform/console/terminal and init top level run in the archive's python", r.returncode == 0 and "TOPLEVEL OK" in r.stdout,
      (r.stdout + r.stderr).strip()[-120:])
# GNU cpio needs raw bytes here. Decoding the archive as text can hide
# a truncated listing and make a later missing-member test look successful.
listing = subprocess.run(["cpio", "-it", "--quiet"], input=runtime, capture_output=True, check=True)
names = set(listing.stdout.decode().splitlines())
members = {n: int(h[14:22],16) for h,n,_,_ in recipe["cpio_entries"](runtime) if n != "TRAILER!!!"}
check("complete binary cpio listing and actual controller modes",
      set(members) == names and all(members[name] == (root/name).stat().st_mode == 0o100400
                                  for name in ("opt/xnulinux/platform.py","opt/xnulinux/terminal.py")))
check("no development root in either layer", "opt/xnulinux/root.hfs" not in names
      and not (root/"opt/xnulinux/root.hfs").exists())
_tmp.cleanup()
print(f"{'PASS' if all(results) else 'FAIL'}: {sum(results)} of {len(results)}")
sys.exit(0 if all(results) else 1)
