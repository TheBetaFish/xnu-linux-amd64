#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Check inputs or replay one recorded Astra translation unit. Owner builds only."""
from pathlib import Path
import argparse, json, os, hashlib, re, shutil, struct, subprocess as sp

here = Path(__file__).resolve().parent
def read(name):
    return json.loads((here/name).read_bytes())
def need(ok, why):
    if not ok:
        raise SystemExit(str(why))
def exact(p, h):
    need(p.is_file() and not p.is_symlink() and hashlib.sha256(p.read_bytes()).hexdigest() == h, p)
    return p
def safe(name):
    p = Path(name)
    need(p.parts and not p.is_absolute() and '..' not in p.parts, name)
    return p

def adjust(obj, work, record):
    transform = record['post_compile']
    raw_sha256 = hashlib.sha256(obj.read_bytes()).hexdigest()
    # From replay-staged.py. Only the pinned Mach-O objects with the recorded section layout.
    assert transform["kind"] == "historical_macho_section_segment_names"
    assert raw_sha256 == transform["raw_sha256"]
    raw = obj.read_bytes()
    assert struct.unpack_from("<II", raw) == (0xfeedfacf, 0x1000007)
    assert struct.unpack_from("<I", raw, 12)[0] == 1
    sections = {}
    offset = 32
    for _ in range(struct.unpack_from("<I", raw, 16)[0]):
        cmd, size = struct.unpack_from("<II", raw, offset)
        assert size >= 8 and offset + size <= len(raw)
        if cmd == 0x19:
            for k in range(struct.unpack_from("<I", raw, offset + 64)[0]):
                pos = offset + 72 + 80*k
                assert pos + 80 <= offset + size
                section, segment = struct.unpack_from("<16s16s", raw, pos)
                sections[pos+16] = (section.rstrip(b"\0").decode(), segment.rstrip(b"\0").decode(), struct.unpack_from("<I", raw, pos+64)[0])
        offset += size
    data = bytearray(raw)
    for edit in transform["edits"]:
        pos = edit["offset"]
        assert sections[pos] == (edit["section"], edit["old"], edit["flags"])
        name = edit["new"].encode()
        assert len(name) <= 16
        data[pos:pos+16] = name.ljust(16, b"\0")
    assert hashlib.sha256(data).hexdigest() == record["object_sha256"]
    (work / "object.raw.o").write_bytes(raw)
    obj.write_bytes(data)

def main():
    need(__debug__, 'Optimized Python is unsupported')
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--tree', required=True, type=Path)
    group = ap.add_mutually_exclusive_group(required=True)
    group.add_argument('--check',action='store_true')
    group.add_argument('--slot', type=int)
    for name in ['output','compiler-bin','cctools-as','llvm19','llvm19-lib']:
        ap.add_argument('--'+name,type=Path)
    args = ap.parse_args()
    tree = args.tree.resolve(strict=True)
    sources = read('sources.json')['inputs']
    plan = read('compile/recipes.json')
    tools = read('compile/tools.json')
    need(len(sources)==len(plan['units'])==1118,'Slot count')
    import runpy
    paths=runpy.run_path(str(here/'compile-layout.py'))
    layout=paths['layout']()
    materials = []
    held = set()
    for h,p in plan['headers']:
        safe(p)
        if p.startswith('hold/'):
            materials.append(None)
        else:
            materials.append(exact((tree if p.startswith('base/') else here)/p,h))
    for i,(s,u) in enumerate(zip(sources,plan['units'])):
        need(s['slot']==u['slot']==i,i)
        exact(tree/safe(s['source']),s['sha256'])
        need(Path(u['source_name']).name==u['source_name'],i)
        roots,raw,maps,relative=layout['layouts'][i]
        need(len(roots)==u['includes']+2 and len(raw)==u['includes'],i)
        for key in roots+raw+maps+([] if relative is None else [relative]):
            need(type(key)==int and 0<=key<len(layout['strings']),i)
        flags = plan['flags'][u['flags']]
        need(flags.count('@SRC')==1 and flags.count('-o')==1 and ('-E' in flags)==('assembler' in u),i)
        need(u['tool'] in ('clang','clang++','clang-24'),i)
        for arg in flags:
            for k in re.findall(r'@I(\d+)',arg):
                need(int(k)<u['includes'],arg)
        files = {}
        for loc in plan['sets'][u['materials']]:
            p,j = plan['locations'][loc]
            safe(p)
            need(p not in files, (i,p))
            files[p]=materials[j]
            if materials[j] is None:
                held.add(i)
        if args.slot==i:
            selected = s,u,flags,files
    print('Recipe coverage:',len(sources),'slots.',len(materials)-materials.count(None),'dependency contents checked. Blocked slots:',sorted(held),flush=True)
    if args.check:
        print('Inventory only. Compilation, link, binding and media are unverified.')
        return
    i=args.slot
    need(0<=i<len(sources) and i not in held,'Unknown slot or held source')
    need(args.output and args.compiler_bin,'Supply --compiler-bin and a new --output')
    s,u,flags,files = selected
    compiler = args.compiler_bin.absolute()/u['tool']
    exact(compiler.resolve(),tools['compiler_sha256'])
    work=args.output.absolute()
    work.mkdir(mode=0o700)
    cwd,command=paths['stage'](i,work,u,flags,tree/s['source'],files,spec=layout)
    obj=work/'object.o'
    raw=work/'preprocessed.s'
    cmd=[compiler,*command]
    env={'PATH':'/usr/bin:/bin','LC_ALL':'C','TMPDIR':str(work)}
    sp.run(cmd,check=True,cwd=cwd,env=env)
    if u.get('assembler')=='cctools':
        need(args.cctools_as,'Supply --cctools-as')
        asm=exact(args.cctools_as.resolve(),tools['cctools_sha256'])
        sp.run([asm,'-arch','x86_64','-o',obj,raw],check=True,cwd=work,env=env)
    elif u.get('assembler')=='llvm19':
        need(args.llvm19 and args.llvm19_lib,'Supply --llvm19 and --llvm19-lib')
        lib=args.llvm19_lib.resolve()
        h=tools['llvm19_hashes']
        asm=exact(args.llvm19.resolve(),h['clang'])
        for k in ['libLLVM','libclang-cpp']:
            exact((lib/(k+'.so.19.1')).resolve(),h[k])
        sp.run([asm,'-target','x86_64-apple-macosx10.4.0','-march=core2','-c','-x','assembler','-o',obj,raw],
               check=True,cwd=work,env=dict(env,LD_LIBRARY_PATH=str(lib)))
    if 'post_compile' in u:
        adjust(obj,work,u)
    exact(obj,u['object_sha256'])
    print('Recorded object matches',i)

if __name__=='__main__':
    main()
