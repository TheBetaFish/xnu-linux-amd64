#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Find the role, stage and consumers of a file. Use --all for TSV output."""
from pathlib import Path
import argparse, collections, json, re
root=Path(__file__).resolve().parent
def read(p):
    return json.loads((root/p).read_bytes())
roles=read('guide/roles.json')
def numbers(index):
    result=[]
    for i in sorted(set(index)):
        if result and result[-1][1]+1==i:
            result[-1][1]=i
        else:
            result.append([i,i])
    return ','.join(str(a) if a==b else f'{a}-{b}' for a,b in result)
def inventory():
    primary=collections.defaultdict(list)
    included=collections.defaultdict(list)
    recipes=read('compile/recipes.json')
    for x in read('sources.json')['inputs']:
        p=x['source']
        if not p.startswith('extra/'):p='upstream/'+p
        primary[p].append(x['slot'])
    for u in recipes['units']:
        for j in set(recipes['locations'][i][1] for i in recipes['sets'][u['materials']]):
            p=recipes['headers'][j][1]
            if p.startswith('base/'):p='upstream/xnu/'+p[5:]
            if p.startswith('hold/'):p='bootstrap/iig/unqualified/'+p[5:]
            included[p].append(u['slot'])
    for f in sorted(root.rglob('*')):
        if not f.is_file() or f.is_symlink():continue
        p=f.relative_to(root).as_posix()
        if '__pycache__' in p or '.git' in f.parts:continue
        group=p.split('/')[0]
        role=roles['files'].get(p) or roles['names'].get(f.name)
        if p.startswith('bootstrap/kernels/variants/'):
            i=p.split('/')[3]
            role=f'Historical primary for slot {i}. Export with bootstrap/kernels/catalog.py and compare slots.tsv before editing.'
        if p.startswith('bootstrap/fki-history/') and p.endswith('.patch'):
            role='Historical FKI or loader delta. See bootstrap/fki-history/README.md for the transition and replay.py for the pinned result.'
        if group=='upstream':role=None
        if not role and p.startswith('cookbook/generator-recipes/') and p.endswith('.py'):
            label=re.sub(r'-[0-9]+(-v2|-lf)?$','',f.stem).replace('-',' ')
            role=f'Historical {label} step. Inspect its recorded input paths before reproducing the intermediate in a separate tree.'
        if not role and p.startswith('cookbook/replay-'):
            label=f.stem[7:].replace('-',' ')
            role=f'Use the matching historical manifest to reconstruct {label} in the staging area for comparison.'
        if not role and p.startswith('drivers/src/'):
            family=next((x for x in f.relative_to(root).parts if x.startswith(('Xnu','IO'))),f.parent.name)
            role=f'{family} source or interface. Check the driver matrix before selecting a variant or build recipe.'
        if not role and group=='upstream':
            part='/'.join(p.split('/')[1:3])
            role=f'Pristine {part} input. Use the restored tree for edits.'
            if p not in primary and p not in included:role+=' No direct R112 compile slot recorded.'
        if not role and p.endswith('.h'):role='Header consumed by the surrounding component. Keep its include path intact.'
        if not role:role=roles['groups'].get(group,['Source inventory','See the stage guide.'])[1]
        info=[]
        if p in primary:info.append('primary for '+numbers(primary[p])+' -> object.o per slot')
        if p in included:info.append(('HELD for ' if '/unqualified/' in p else 'included by ')+numbers(included[p]))
        stage=roles['groups'].get(group,[roles['stages'].get(p,'Guide')])[0]
        yield p,stage,role,' / '.join(info)
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('match',nargs='?',help='part of a path or filename')
    ap.add_argument('--all',action='store_true')
    a=ap.parse_args()
    if not (a.match or a.all):ap.error('supply a file name or --all')
    found=0
    for row in inventory():
        if a.all or a.match.lower() in row[0].lower():
            print(*row,sep='\t')
            found+=1
    if not found:raise SystemExit('No matching source path')

