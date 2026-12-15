#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Classify real 21G83 format 11 chains at rest. Only counts and symbol names leave this process."""
from pathlib import Path
import bisect
import collections
import hashlib
import json
import struct
import sys
import inventory as inv

HERE=inv.HERE
check=inv.check
ROOT=HERE.parent/'upstream/port/tools/x86'
inv.pin(ROOT/'kcbuild.py','c23cbd7f9216d0faba4539bf633ae7fcb5e4710fae7cf4cd4a0d593974a0ca22')
inv.pin(ROOT/'kcpageable.py','6b499476028198e155f6ab6263d9bd5c628807a7258f28289a51f1e48dddfd2d')
sys.path.insert(0,str(ROOT))
import kcbuild as kb
import kcpageable as kp
sys.path.pop(0)
check(Path(kb.__file__)==ROOT/'kcbuild.py' and Path(kp.__file__)==ROOT/'kcpageable.py','reference module paths')
M64=(1<<64)-1
Counter=collections.Counter

def walk(data,segments,fix,image_base):
    """Bounded read-only counterpart of the two upstream chain walkers for the observed Monterey format."""
    pos,size=fix
    end=pos+size
    check(28<=size and end<=len(data),'chained fixups extent')
    version,starts,_,_,n,form,sym=struct.unpack_from('<7I',data,pos)
    check((version,n,form,sym)==(0,0,1,0) and 28<=starts<=size-4,'unsupported chained header')
    index=pos+starts
    count=struct.unpack_from('<I',data,index)[0]
    check(count<=(end-index-4)//4,'chained table count')
    keys=[x[0] for x in segments]
    for i,rel in enumerate(struct.unpack_from('<%dI'%count,data,index+4)):
        if not rel:
            continue
        q=index+rel
        check(rel>=4+count*4 and q<=end-22,'starts_in_segment range')
        record,page,fmt,delta,maximum,pages=struct.unpack_from('<IHHQIH',data,q)
        check(page==4096 and fmt==11 and not maximum and 22+pages*2<=record<=end-q,'unsupported page table')
        for number,first in enumerate(struct.unpack_from('<%dH'%pages,data,q+22)):
            if first==0xffff:
                continue
            check(first<page,'unsupported multi-start or overlong page offset')
            start=(image_base+delta+number*page)&M64
            addr=start+first
            while True:
                check(start<=addr<start+page,'chain start outside page')
                slot=bisect.bisect_right(keys,addr)-1
                check(slot>=0,'slot below file-backed segments')
                address,span,base=segments[slot]
                check(addr+8<=address+span,'slot outside mapped bytes')
                fo=base+addr-address
                word=struct.unpack_from('<Q',data,fo)[0]
                check(not (word>>32&0x7ffff or word>>63),'unsupported pointer field')
                yield addr,fo,word
                advance=(word>>51)&0xfff
                if not advance:
                    break
                addr+=advance

def fingerprint(dst,record):
    dst.update(struct.pack('<QQQ',*record))

def owners(kc):
    items=kb.segment_owners(kc)
    starts=[x[0] for x in items]
    def get(addr):
        r=kb.owner_of(items,starts,addr)
        return r[2] if r else None
    return get

def classify(boot,role,source,new,compare):
    segs,tabs=kp.tables(source)
    ordered=sorted(s for s in segs if s[1])
    check(all(a+span<=b for (a,span,_),(b,_,_) in zip(ordered,ordered[1:])),'ambiguous segment mapping')
    origin=owners(boot)
    levels=Counter()
    target_class=Counter()
    targets=Counter()
    missing=Counter()
    requesters=collections.defaultdict(set)
    name_counts=Counter()
    seen=set()
    total=0
    pages=hashlib.sha256()
    for name,fix,base in tabs:
        if role=='boot':
            check(name=='<top>' and len(tabs)==1,'unexpected separate boot fixups')
            # The segment offset starts at the first file-backed header, the pointer target at lowest VA.
            base=boot.chain_base
        for addr,fo,word in walk(source,ordered,fix,base):
            check(fo not in seen,'overlapping fixup tables')
            seen.add(fo)
            total+=1
            fingerprint(pages,(addr,fo,word))
            level=(word>>30)&3
            levels[level]+=1
            check(level in ((0,) if role=='boot' else (0,1)),'unexpected cache level')
            if level==1:
                target_class['pageable_local']+=1
                continue
            src=origin(addr) if role=='boot' else name
            if not src:
                target_class['unassigned_source']+=1
                continue
            if src==inv.KERNEL:
                target_class['kernel_origin']+=1
                continue
            target=boot.base+(word&0x3fffffff)
            if not boot.in_kernel_seg(target):
                target_class['boot_other']+=1
                continue
            target_class['boot_kernel']+=1
            targets[target]+=1
            names=boot.by_addr.get(target,[])
            if not names:
                name_counts['no_exact_name']+=1
            elif any(n in new and new[n][1] for n,isext in names if isext):
                name_counts['exact_external_name']+=1
            elif any(isext for _,isext in names):
                name_counts['missing_external_name']+=1
                for symbol,isext in names:
                    if isext:
                        missing[symbol]+=1
                        requesters[symbol].add(src)
            else:
                name_counts['no_external_name']+=1
    if compare:
        reference=hashlib.sha256()
        if role=='boot':
            for _,addr,fo,raw in kb.walk_chains(boot):
                fingerprint(reference,(addr,fo,raw))
        else:
            for name,fix,base in tabs:
                for record in kp.walk(source,segs,fix,base):
                    fingerprint(reference,record)
        check(reference.digest()==pages.digest(),'independent and reference chains differ')
    check(sum(target_class.values())==total and sum(name_counts.values())==sum(targets.values()),'accounting')
    return dict(tables=len(tabs),pointers=total,levels=levels,locations_unique=len(seen),classes=target_class,
            unique_kernel_targets=len(targets),references=name_counts,unresolved_names=missing,
            requesters={k:sorted(v) for k,v in requesters.items()},reference_verified=compare,
            location_fingerprint_sha256=pages.hexdigest())

def analyze(bootdata,pgdata,kernel,compare=True):
    boot=kb.KC(bootdata)
    public=kb.Mach(kernel)
    check(public.ftype==2,'expected bare source-built Monterey')
    new={n:(0,True) for n,_,kind,sect in public.read_symbols() if sect and kind&0xfe==0x0e and kind&1}
    place=kb.Placement(boot,public,False)
    failures=place.check()
    usable=[p['seg']['name'] for p in place.plan if p.get('slot')]
    missing=[p['seg']['name'] for p in place.plan if p['mode']=='slot' and not p.get('slot')]
    result=dict(slot_matches=usable,segments_outside_slots=missing,placement_failures=len(failures),open_external_names=len(new),
                boot=classify(boot,'boot',bootdata,new,compare),pageable=classify(boot,'pageable',pgdata,new,compare))
    return result

if __name__=='__main__':
    before=inv.verify_inputs()
    path=HERE.parents[1]/'system-integration/build/run-system/kernel-x86_64.unstripped'
    inv.pin(path,'455f97d361b4e07b41da6701fd3d7667db2009ed69c6354798b3db9e502e359d')
    x=analyze(inv.member('boot'),inv.member('pageable'),path.read_bytes())
    check(before==inv.state(),'changed media')
    print(json.dumps(x,sort_keys=True,indent=2))

