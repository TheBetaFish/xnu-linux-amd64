#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Stage only pinned IPC inputs. No compilation or link."""
import argparse,hashlib,json,sys,subprocess
from pathlib import Path as P
here=P(__file__).resolve().parent
root=here.parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--out',type=P,help='Fresh staging directory, outside the checkout')
p.add_argument('--clang',type=P,help='Clang 19 resource include directory')
p.add_argument('--extra',type=P,help='Local headers arranged by original path below @ROOT@')
args=p.parse_args()
subprocess.run([sys.executable,'-IB',str(here.parent/'check.py')],check=True)
plan=json.loads((here/'inputs.json').read_bytes())
jobs={}
absent=[]
for name,entry in plan['headers_and_sources'].items():
    prefix,rel=name.split('/',1)
    if prefix not in ('@ROOT@','@CLANG19@') or '..' in P(rel).parts or P(rel).is_absolute():raise SystemExit(name)
    src=root/entry['file'] if entry['file'] else None
    if src is None:
        external=args.clang if prefix=='@CLANG19@' else args.extra
        if not external:
            absent.append(name)
            continue
        src=external/rel
    data=src.read_bytes()
    if hashlib.sha256(data).hexdigest()!=entry['sha256']:raise SystemExit(name)
    jobs[name]=data
print('Verified',len(jobs),'of',len(plan['headers_and_sources']),'inputs for',len(plan['units']),'IPC units')
if absent:
    print('Still required',*absent,sep='\n')
    if args.out:raise SystemExit('Incomplete input set. No stage created.')
if args.out:
    out=args.out.resolve()
    if out.is_relative_to(root):raise SystemExit('Use a separate staging directory')
    out.mkdir(mode=0o700)
    for name,data in jobs.items():
        f=out/name
        f.parent.mkdir(parents=True,exist_ok=True)
        with f.open('xb') as s:s.write(data)
        if f.read_bytes()!=data:raise SystemExit('Readback '+name)
    print('Staged source tree below',out)
