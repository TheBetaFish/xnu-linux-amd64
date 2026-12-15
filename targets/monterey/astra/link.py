#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Strict replay of the recorded ld64 file list, using verified local objects only."""
from pathlib import Path
import argparse,hashlib,json,subprocess
root=Path(__file__).resolve().parent
def read(name):
    return json.loads((root/name).read_bytes())
def exact(p,digest):
    if p.is_symlink() or not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!=digest:
        raise SystemExit('Input or output mismatch: '+str(p))
    return p
plan=read('link/ld64.json')
rec=read('compile/recipes.json')
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--check',action='store_true')
for name in ('objects','out','linker','symbolsets'):
    ap.add_argument('--'+name,type=Path)
args=ap.parse_args()
if [x['slot'] for x in rec['units']]!=list(range(1118)):
    raise SystemExit('Link order')
names=['x86_64-apple-darwin-ld','r112-map.txt','life-late.symbols','all-alias.exp','symbolsets.plist','r112-link.filelist','r112-kernel-x86_64.unstripped']
if sorted(x[1:] for x in plan['argv'] if x.startswith('@'))!=sorted(names):
    raise SystemExit('Unexpected ld64 inputs')
for name in names[2:4]:
    exact(root/'link'/name,plan['auxiliary'][name])
if args.check:
    print('Link plan: 1118 slots and two text inputs. No ld64 invocation.')
    raise SystemExit(0)
if any(p.startswith('hold/') for _,p in rec['headers']):
    raise SystemExit('Source provenance HOLD. Link unavailable.')
if not all((args.objects,args.out,args.linker,args.symbolsets)):
    raise SystemExit('Supply --objects --out --linker --symbolsets')
out=args.out.absolute()
paths={n:out/n for n in names}
paths[names[0]]=exact(args.linker.resolve(),plan['linker_sha256'])
paths[names[4]]=exact(args.symbolsets.resolve(),plan['symbolsets_sha256'])
for n in names[2:4]:
    paths[n]=root/'link'/n
objects=[exact(args.objects.absolute()/str(u['slot'])/'object.o',u['object_sha256']) for u in rec['units']]
if any('\n' in str(p) or '\r' in str(p) for p in objects):
    raise SystemExit('Invalid object path')
out.mkdir(mode=0o700)
paths[names[5]].write_text(''.join(str(p)+'\n' for p in objects))
subprocess.run([paths[x[1:]] if x.startswith('@') else x for x in plan['argv']],check=True,cwd=out)
exact(paths[names[6]],plan['expected_kernel'])
print('Recorded kernel digest matched. No binding or load performed.')
