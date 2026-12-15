#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Separate the open kernel choice from private Recovery collection compatibility."""
from pathlib import Path
from collections import Counter
import argparse
import hashlib
import json
import os
import subprocess
import inventory as inv

HERE=inv.HERE
check=inv.check
BASE=HERE.parents[1]/'system-integration'
KERNEL=BASE/'build/run-system/kernel-x86_64.unstripped'
R95='455f97d361b4e07b41da6701fd3d7667db2009ed69c6354798b3db9e502e359d'
REVIEW=BASE/'evidence/owner-linux/OWNER-BUILD-GPT-REVIEW-20261212.json'
LOADER='1704f1c7186f344e5e4b633d8f08a3dee81e36e0e88b8c8d7b156cc92231f564'
RUNNER='3948c135e186c9d2a61df2686846caf449f1128fcb11e794b198138fd9af8273'
BASELINE='4c41984391a3fcbdfac38f25ad1e2186232d77a3806a8a33aa3b15daa2d8961b'
BOOT='BootKernelExtensions.kc'
PAGEABLE={'recovery':'BaseSystemKernelExtensions.kc','system':'SystemKernelExtensions.kc'}
BLOCKED='HOLD'
def names(profile,available):
    check(profile in PAGEABLE,'unknown medium type')
    pair=(BOOT,PAGEABLE[profile])
    check(all(x in available for x in pair),'missing '+profile+' pair')
    return pair

def digest(data):
    return hashlib.sha256(data).hexdigest()

def read_payload(exe,data):
    """Delegate the actual decision on a standalone payload to xnu_payload_check."""
    inv.pin(exe,RUNNER)
    p=subprocess.run([exe,str(len(data))],input=data,stdout=subprocess.PIPE,timeout=8)
    result=json.loads(p.stdout)
    check((p.returncode,result['xnu_payload_check']) in ((0,0),(1,-8),(1,-71)),'unexpected loader status')
    return result

def open_kernel(exe,kernel,expected):
    check(kernel.is_file() and not kernel.is_symlink() and kernel.stat().st_size<=80<<20,'source-built input required')
    data=kernel.read_bytes()
    check(digest(data)==expected,'wrong source-built kernel')
    verdict=read_payload(exe,data)
    check(verdict['xnu_payload_check']==0 and verdict['direct_entry_check']==0 and verdict['has_entry'],'open kernel rejected')
    check(verdict['local_relocations']>0,'missing relocation set')
    return dict(sha256=expected,bytes=len(data),kind='MH_EXECUTE',**verdict)

def order(table,roots):
    """Resolve an explicitly requested bundle closure, retaining metadata-only edges."""
    seen=set()
    active=set()
    ordered=[]
    def add(ident):
        check(ident in table,'missing dependency '+ident)
        check(ident not in active,'dependency cycle through '+ident)
        if ident in seen:
            return
        active.add(ident)
        row=table[ident]
        for dep in sorted(row['OSBundleLibraries']):
            add(dep)
            check(row['collection']=='pageable' or table[dep]['collection']=='boot','boot depends on pageable')
        active.remove(ident)
        seen.add(ident)
        ordered.append(ident)
    for key in sorted(roots):
        add(key)
    return ordered

def closure(rows,roots):
    selected=order(rows,roots)
    return dict(counts=Counter(rows[k]['collection'] for k in selected),
                embedded=sum(rows[k]['fileoff'] is not None for k in selected),
                metadata_only=sum(rows[k]['fileoff'] is None for k in selected),
                declared_dependencies_first=selected)

def inspect_graph(rows,sidecar,wanted):
    complete=order(rows,rows)
    edges=Counter(rows[k]['collection']+'_to_'+rows[n]['collection'] for k in complete for n in rows[k]['OSBundleLibraries'])
    p={k for k in complete if rows[k]['collection']=='pageable'}
    explicit=set(sidecar)
    check(explicit and len(explicit)==len(sidecar) and explicit<=p,'wrong pageable manifest')
    via=set(order(rows,explicit))
    return dict(total=len(complete),edges=edges,edges_total=sum(edges.values()),
                x86_overrides=sum(x['x86_override'] for x in rows.values()),
                manifest=dict(requested=len(explicit),indirect=sorted((via&p)-explicit),not_reached=sorted(p-via),
                              referenced_boot=len(via-p)),
                groups={k:closure(rows,[k]) for k in wanted},
                requested=closure(rows,wanted),version_assessment='See independent abi evidence')

def check_r95():
    review=json.loads(REVIEW.read_text())
    check(review['monterey_sha256']==R95 and review['resident_loader_sha256']==LOADER,'review mismatch')
    inv.pin(BASE/'build/bound-kbuild/xnu.o',LOADER)

def select(profile,exe,kernel,expected,wanted):
    check_r95()
    public=open_kernel(exe,kernel,expected)
    result=dict(profile=profile,loader_sha256=LOADER,selected_source_built_payload=public,
                execution=False,admission=BLOCKED,collection_payload=None)
    if profile=='hosted':
        check(not wanted,'Hosted requires a separate system inventory')
        result.update(root='system_disk',required_paths=['/System/Library/KernelCollections/'+n for n in (BOOT,PAGEABLE['system'])],
                      assessment='System disk unavailable here. Recovery input was not opened.')
        return result
    check(profile=='fusion','unknown profile')
    before=inv.verify_inputs()
    inv.pin(HERE/'inventory.json',BASELINE)
    catalog=json.loads((HERE/'inventory.json').read_bytes())
    listing=subprocess.check_output(['7z','l','-slt','-sccUTF-8',str(inv.IMAGE)],timeout=20).decode(errors='replace')
    files=[s[len('Path = '+inv.ROOT):] for s in listing.split('\n') if s.startswith('Path = '+inv.ROOT)]
    check(len(set(files))==len(files),'duplicate names')
    pair=names('recovery',files)
    rows={}
    reports={}
    for role,name in zip(('boot','pageable'),pair):
        check(inv.FILES[role][0]==name,'input name mismatch')
        data=inv.member(role)
        meta,bundles=inv.prelink(data,role)
        check(not set(rows)&set(bundles),'conflicting bundle identifiers')
        rows.update(bundles)
        check(meta==catalog[role],'different collection')
        verdict=read_payload(exe,data)
        check(verdict=={'xnu_payload_check':-8},'R95 must reject MH_FILESET as firmware')
        reports[role]={**meta,**verdict}
        del data
    inv.paired(reports['boot'],reports['pageable'])
    check(catalog['bundles']==rows,'catalog differs from original media')
    sidecar=inv.member('manifest').decode('ascii').split()
    graph=inspect_graph(rows,sidecar,wanted)
    check(before==inv.state(),'changed media')
    result.update(root='private_recovery',build='21G83',verified_pair=reports,
                  system_named_collection_present=PAGEABLE['system'] in files,
                  graph=graph,assessment='Inventory matched. Only the standalone source-built payload passed the parser. No collection is admitted as executable firmware.')
    return result

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('profile',choices=['hosted','fusion'])
    ap.add_argument('--bundle',action='append',default=[])
    ap.add_argument('--runner',type=Path,default=HERE/'native/read-payload')
    ap.add_argument('--kernel',type=Path)
    ap.add_argument('--sha256')
    ap.add_argument('--require-collection',action='store_true',help='Exit 3 if there is no admitted executable collection')
    args=ap.parse_args()
    check(bool(args.kernel)==bool(args.sha256),'both kernel and receipt SHA-256 required')
    x=select(args.profile,args.runner,args.kernel or KERNEL,args.sha256 or R95,args.bundle)
    print(json.dumps(x,sort_keys=True,indent=2))
    return 3 if args.require_collection and x['collection_payload'] is None else 0

if __name__=='__main__':
    raise SystemExit(main())

