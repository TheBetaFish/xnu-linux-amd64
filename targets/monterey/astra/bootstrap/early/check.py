#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Check historical link orders and the primary inputs for the 132 later object records."""
import argparse,json,hashlib,subprocess,tempfile
from pathlib import Path as P
here=P(__file__).resolve().parent
root=here.parents[1]
def need(ok,reason):
    if not ok:raise SystemExit(str(reason))
def read(p):return json.loads(p.read_bytes())
def digest(b):return hashlib.sha256(b).hexdigest()
def get(base,key):
    p=base/key
    need(p.resolve().is_relative_to(base) and not p.is_symlink(),p)
    return p.read_bytes()
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--tree',required=True,type=P)
tree=ap.parse_args().tree.resolve(strict=True)
links=read(here/'links.json')
rows=read(here/'objects.json')
stock=read(root/'cookbook/INPUTS.json')
units=read(root/'compile/recipes.json')['units']
need(len(links)==25 and len(rows)==1125,'history size')
seen=set()
for i,link in enumerate(links,1):
    indexes=set(link['order'])
    need(link['image']==i and len(link['order'])==link['inputs'] and indexes-seen==set(link['new']),i)
    seen.update(indexes)
need(seen==set(range(len(rows))),'object records')
mapped=0
checked=0
for i,row in enumerate(rows):
    if 'standalone_slot' in row:
        need(stock[row['standalone_slot']]['sha256']==row['sha256'],i)
    for slot in row.get('r112_matches',[]):
        need(units[slot]['object_sha256']==row['sha256'],i)
    if i in links[0]['order']:
        mapped+=int('standalone_slot' in row or bool(row.get('r112_matches')))
        continue
    x=row['compile']
    if x['status']=='mapped source':
        space,key=x['input'].split('/',1)
        content=get({'repo':root,'tree':tree}[space],key)
    elif x['status']=='project source':
        content=get(here,x['file'])
    else:
        content=get(root/'upstream',x['base'])
        need(digest(content)==x['base_sha256'],i)
        if x['status']=='delta':
            with tempfile.TemporaryDirectory() as tmp:
                base=P(tmp)/'source'
                base.write_bytes(content)
                content=subprocess.run(['patch','-s','--batch','--fuzz=0','-o','-',str(base)],input=get(here,x['file']),capture_output=True,check=True,cwd=tmp).stdout
        else:need(x['status']=='upstream',i)
    need(digest(content)==x['source_sha256'],i)
    checked+=1
need(mapped==950 and checked==132,'early source coverage')
print('25 historical links, 950/993 matching first-image slots, 132 later primary sources verified.')

