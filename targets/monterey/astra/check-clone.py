#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Offline source acceptance from a clean checkout. Never boot or create an OS image."""
from pathlib import Path as P
import argparse,hashlib,json,os,subprocess as sp,sys,tempfile,runpy
t=P(__file__).resolve().parent
def require(ok,message):
    if not ok:raise SystemExit(str(message))
def check(p,d):
    require(p.is_file() and not p.is_symlink() and hashlib.sha256(p.read_bytes()).hexdigest()==d,p)
def call(*args,cwd=t,**kwargs):
    sp.run(args,cwd=cwd,check=True,**kwargs)
def py(p,*args):
    call(sys.executable,'-IB',p,*args)
def read(p):return json.loads((t/p).read_bytes())
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler-bin',type=P,help='Optional directory with the pinned Clang. Enables dependency scanning.')
ap.add_argument('--ready',action='store_true',help='Include the two-minute simulated md0 timing test.')
args=ap.parse_args()
require(__debug__,'Use a Python interpreter with checks enabled')
check(t/'linux-base.config','e9d690b710703e4c4739350f18ebe0a226da3e2e4de528cb06cb9282c6a5260f')
require(os.access(t/'fusion/recipes/resolve-physical-config.sh', os.X_OK),'config script mode')
call('sha256sum','--strict','--quiet','-c','SHA256SUMS',cwd=t/'fusion')
missing={}
for folder,suffix,count in [('linux-overlay','tree',54),('loader','loader-inputs',46)]:
    lines=(t/f'fusion/docs/100UHhXH-{suffix}.sha256').read_text().splitlines()
    require(len(lines)==count,folder)
    for line in lines:
        digest,path=line.split()
        p=t/folder/path
        require(p.resolve().is_relative_to(t/folder),p)
        if p.exists():check(p,digest)
        else:missing[str(p.relative_to(t))]=digest
require(missing==read('binding/required-generated.json'),'Unexpected overlay, loader or generated inputs')
print('Baseline present: Linux 52/54, loader 44/46. Four generated inputs reserved for binding.', flush=True)
holds={path[5:]:h for h,path in read('compile/recipes.json')['headers'] if path.startswith('hold/')}
require(set(holds)=={'client-bounds.h','array-bounds.h'},'Review changed provenance')
for name,h in holds.items():check(t/'bootstrap/iig/unqualified'/name,h)
print('Two candidate texts present. Their historical provenance remains open.',flush=True)
with tempfile.TemporaryDirectory() as tmp:
    d=P(tmp)
    py('restore.py','--out',d/'source','--test')
    py('link/symbolsets.py',d/'metadata')
    py('bootstrap/parent/check.py')
    py('bootstrap/parent/ipc/replay.py')
    for part in ('early/check.py','kernels/inputs.py'):
        py('bootstrap/'+part,'--tree',d/'source')
    py('bootstrap/console/check.py')
    py('bootstrap/fki-history/replay.py')
    py('bootstrap/kernels/catalog.py','--tree',d/'source','--changes')
    call('bash','diagnostics/maps/test.sh')
    with (t/'diagnostics/uret/active-stack.patch').open('rb') as patch:
        call('patch','--dry-run','--batch','--fuzz=0','-p1','-d','linux-overlay',stdin=patch)
    import ast
    for source in (t/'diagnostics/kc/historical').glob('*.py'):
        ast.parse(source.read_text(), filename=str(source))
    for source in (t/'diagnostics/kc/historical').glob('*.sh'):
        call('bash','-n',str(source))

    call('patch','--batch','--fuzz=0','-s','-o',d/'make-astra-media.py',t/'fusion/recipes/make-astra-media.py',t/'diagnostics/maps/media.patch')
    check(d/'make-astra-media.py',read('diagnostics/maps/inputs.json')['patched_packager'])
    if args.compiler_bin:
        for test in ('verify-deps.py','bootstrap/iig/verify-fixtures.py'):
            py(test,'--tree',d/'source','--compiler-bin',args.compiler_bin.resolve())
    if args.ready:call('bash','host/tests/md0-ready/run.sh','host/session')
require(read('link/ld64.json')['expected_kernel']==read('diagnostics/maps/inputs.json')['xnu'],'kernel mismatch')
print('Host checks passed. Full build, binding, media and guest boot remain unverified.')
