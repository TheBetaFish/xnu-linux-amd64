#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Verify historical XNU inputs. Optionally export ordered primary sources for one profile."""
from pathlib import Path
import argparse, hashlib, json, shutil

here=Path(__file__).resolve().parent
root=here.parents[1]
def read(p):
    return json.loads(p.read_bytes())
def need(ok,why):
    if not ok:
        raise SystemExit(str(why))
def safe(p):
    path=Path(p)
    need(path.parts and not path.is_absolute() and '..' not in path.parts,p)
    return path

def main():
    profiles=read(here/'profiles.json')
    hosted=read(here/'hosted.json')
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tree',required=True,type=Path,help='Tree produced by restore.py')
    parser.add_argument('--profile',choices=[*profiles,'hosted'])
    parser.add_argument('--out',type=Path,help='New directory for the selected primary inputs and index')
    parser.add_argument('--changes',action='store_true',help='Show changed object slots relative to the preceding profile')
    opt=parser.parse_args()
    need(not opt.out or opt.profile,'Select a profile to export')
    tree=opt.tree.resolve(strict=True)
    sources=read(root/'sources.json')['inputs']
    units=read(root/'compile/recipes.json')['units']
    stock=read(root/'cookbook/INPUTS.json')
    held={946,947,948}
    groups={}
    for file in (root/'cookbook').glob('STAGED-RECIPE-*.json'):
        for u in read(file)['units']:
            i=u['index']
            need(i not in groups and u['expected']==stock[i]['sha256'],(file,i))
            groups[i]=file.name
    need(len(sources)==len(units)==1118 and len(groups)==len(stock)==1114,'slot count')
    checked={}
    def check(path,h):
        where,name=path.split('/',1)
        base={'repo':root,'tree':tree}[where]
        p=base/safe(name)
        if p not in checked:
            need(p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(base),p)
            checked[p]=hashlib.sha256(p.read_bytes()).hexdigest()
        need(checked[p]==h,p)
        return p

    previous=None
    original={}
    selected=None
    need(list(profiles)==['standalone','fusion','optimized','sidt','hfs'],'unexpected chronology')
    for name,meta in profiles.items():
        rows=[]
        digests=[]
        for i in range(meta['objects']):
            s=sources[i]
            ref,h,obj=meta['overrides'].get(str(i),['tree/'+s['source'],s['sha256'],units[i]['object_sha256']])
            check(ref,h)
            if name=='standalone':
                need(obj==stock[i]['sha256'],i)
                original[i]=[ref,h,obj]
            digests.append(obj)
            rows.append([i,s['source'],ref,h,obj])
        need(hashlib.sha256(''.join(x+'\n' for x in digests).encode()).hexdigest()==meta['order_sha256'],name)
        if previous:
            diff=[i for i,d in enumerate(digests) if i>=len(previous) or previous[i]!=d]
            if opt.changes:
                print(name,'changed or added',len(diff),*diff)
        previous=digests
        print(name,len(rows),'kernel',meta['kernel'])
        if opt.profile==name:
            selected=rows
    earlier=[]
    for i in range(1119):
        ref,h,obj=hosted['overrides'].get(str(i),original.get(i))
        check(ref,h)
        target=sources[i]['source'] if i<1118 else 'extra/iokit/Kernel/XnuProvider.cpp'
        earlier.append([i,target,ref,h,obj])
    print('Hosted comparison',len(earlier),'primary inputs')
    if opt.profile=='hosted':
        selected=earlier
    if opt.out:
        dest=opt.out.resolve()
        need(not dest.is_relative_to(root) and not dest.is_relative_to(tree),'Use a separate export directory')
        dest.mkdir(mode=0o700)
        report=['slot\tprimary\tinput\tsha256\tobject_sha256\trecipe\tstatus']
        for i,name,ref,h,obj in selected:
            path=dest/safe(name)
            path.parent.mkdir(parents=True,exist_ok=True)
            need(not path.exists(),path)
            shutil.copyfile(check(ref,h),path)
            recipe=(groups[i] if i in groups and obj==stock[i]['sha256'] else
                    'compile/recipes.json' if i<len(units) and obj==units[i]['object_sha256'] else 'historical variant')
            report.append('\t'.join((str(i),name,ref,h,obj,recipe,'HOLD' if i in held else 'source')))
        (dest/'slots.tsv').write_text('\n'.join(report)+'\n')
        print('Exported primary files only. Headers, tools, binding data and runtime inputs remain separate.')
if __name__=='__main__':
    main()

