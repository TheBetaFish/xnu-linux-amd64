#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Measure capacities, permissions and header conditions without emitting VM addresses."""
import json
import re
import inventory as inv
from chains import kb,HERE
from kcselect import KERNEL,R95
check=inv.check

def summary(segments):
    return {s['name']:dict(bytes=s['vmsize'],file_bytes=s['filesize'],initprot=s['initprot'])
            for s in segments if s['vmsize']}

def profile(boot,path,pin):
    inv.pin(path,pin)
    kernel=kb.Mach(path.read_bytes())
    plan=kb.Placement(boot,kernel,False)
    mismatch=plan.check()
    slots={s['name'] for s in plan.slots}
    top=kb.Mach(boot.d)
    candidates=[s for s in top.segs if s['name'] in slots]
    slots_by_type=summary(candidates)
    actual=summary(kernel.segs)
    executable=max((s['vmsize'] for s in candidates if s['initprot']==5),default=0)
    text=actual['__TEXT']
    check(text['initprot']==5,'unexpected source-built text permission')
    result={'sha256':pin,'external_fileset_member_flag':bool(kernel.flags&kb.MH_DYLIB_IN_CACHE),
            'placement_mismatches':len(mismatch),'slots_by_name':slots_by_type,
            'source_built_segments':actual,'text_excess_over_largest_rx_slot_bytes':max(0,text['bytes']-executable),
            'segments_with_initial_wx':[k for k,v in actual.items() if v['initprot']&6==6],
            'boot_segments_with_initial_wx':[s['name'] for s in top.segs if s['initprot']&6==6],
            'segments_outside_slots':[p['seg']['name'] for p in plan.plan if p['mode']=='slot' and not p.get('slot')]}
    table=(path.parent/'map.txt').read_bytes().decode('latin1')
    result['map_anchors']={key:bool(re.search(r'\]\s+\S*'+key+r'\S*$',table,re.M)) for key in
                           ['validateKCFileSetUUID','validateKCUUIDfromPrelinkInfo','_kernelcache_uuid_valid',
                            '_pageablekc_uuid_valid','_PE_set_kc_header','_i386_init']}
    return result

def main():
    before=inv.verify_inputs()
    boot=kb.KC(inv.member('boot'))
    r95=profile(boot,KERNEL,R95)
    linked=profile(boot,HERE.parent/'build/run-recovery/kernel-x86_64.unstripped',
        'b8255d4f8f95a5592130d517951fac9c31f89e0f1a1df4d372f5403d2edf7ae8')
    check(inv.state()==before,'changed source')
    check(linked['segments_outside_slots']==r95['segments_outside_slots'] and len(linked['segments_outside_slots'])==8,'placement')
    check(not linked['external_fileset_member_flag'] and not linked['segments_with_initial_wx'],'open kernel flags')
    return dict(r95=r95,integrated=linked,execution=False)
if __name__=='__main__':
    print(json.dumps(main(),indent=2,sort_keys=True))

