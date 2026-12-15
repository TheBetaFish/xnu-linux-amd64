#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Recover the 1,114-slot cookbook inputs by content. No compiler, linker or ISO builder."""
import argparse,hashlib,json,shutil,tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
root=here.parents[1]
def need(ok,msg):
    if not ok:
        raise SystemExit(str(msg))
def read(p):
    return json.loads(p.read_bytes())
def digest(b):
    return hashlib.sha256(b).hexdigest()
def check(base,key):
    p=base/key
    need(p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(base),p)
    return p

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--tree',type=Path,required=True,help='Restored Astra source')
    ap.add_argument('--out',type=Path,help='New directory for verified content and a review index')
    a=ap.parse_args()
    tree=a.tree.resolve(strict=True)
    manifest=read(root/'cookbook/BUILD-DEPENDENCIES.json')['files']
    table=read(here/'dependencies.json')
    origins=table['origins']
    need(len(manifest)==len(origins)==7567 and len(table['content'])==3037,'inventory')
    with tempfile.TemporaryDirectory(prefix='astra-inputs-') as tmp:
        out=a.out.resolve() if a.out else Path(tmp)
        if a.out:
            need(not out.is_relative_to(root) and not out.is_relative_to(tree),'Separate destination required')
            out.mkdir(mode=0o700)
        checked={}
        held=set()
        for h,ref in table['content'].items():
            space,name=ref.split('/',1)
            base={'repo':root,'tree':tree,'syscall':tree}[space]
            data=check(base,name).read_bytes()
            if space=='syscall':
                old=b' * created from bsd.syscalls.master'
                need(data.count(old)==1,name)
                data=data.replace(old,b' * created from /workspace/research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/bsd/bsd.syscalls.master')
            need(digest(data)==h,name)
            is_held=ref.startswith('repo/bootstrap/iig/unqualified/')
            if is_held:
                held.add(h)
            rel=('hold/' if is_held else 'content/')+h[:2]+'/'+h
            checked[h]=rel
            if a.out:
                path=out/rel
                path.parent.mkdir(exist_ok=True,parents=True)
                with path.open('xb') as stream:
                    stream.write(data)
        rows=['index\tsha256\torigin\tlocal_copy\trecorded_name']
        for i,item in enumerate(manifest):
            h=item['sha256']
            need((origins[i]=='retained_bytes_pending_origin')==(h in held),i)
            rows.append('\t'.join((str(i),h,origins[i],checked[h],item['path'])))
        need(len(held)==2 and set(checked)=={x['sha256'] for x in manifest},'content or HOLD mismatch')
        if a.out:
            (out/'inputs.tsv').write_text('\n'.join(rows)+'\n')
        print('Cookbook dependency references',len(manifest),'distinct contents',len(checked),'held',len(held))
if __name__=='__main__':
    main()

