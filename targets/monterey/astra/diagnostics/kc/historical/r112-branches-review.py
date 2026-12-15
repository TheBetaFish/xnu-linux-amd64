#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Compare direct boot-kext references with both source-built kernels. No modifications or site output."""
import ctypes as C
from collections import Counter,defaultdict
import hashlib
import json
import re
import struct
from pathlib import Path
import inventory as inv
from chains import kb,HERE
from kcselect import KERNEL,R95
check=inv.check
CAP=Path('/usr/lib/x86_64-linux-gnu/libcapstone.so.5')
inv.pin(CAP,'6db7eb6c4b7899a9f7b236e63f0aec33940fb6c7029384e33d69807e4d5fc201')
DLL=C.CDLL(str(HERE/'native/branches.so'))
DLL.classify.restype=C.c_int
DLL.classify.argtypes=[C.c_char_p,C.c_size_t,C.c_void_p,C.c_void_p]
Count=C.c_uint64*3
def classify(data,total):
    marks=C.create_string_buffer(len(data))
    check(DLL.classify(data,len(data),marks,total)==0,'decoder status')
    return marks.raw

def selftest():
    # Only test markers. Bytes in a wide mov immediate must not count as a branch.
    trial=bytes.fromhex('e8 00000000 e9 00000000 0f85 00000000 48b8 000000 e8 00000000 c3')
    total=Count()
    marks=classify(trial,total)
    check(list(total)==[5,0,3] and [(i,k) for i,k in enumerate(marks) if k]==[(1,1),(6,2),(12,3)],'marker fixture')

def image(path,pin):
    inv.pin(path,pin)
    b=kb.Mach(path.read_bytes())
    return {name for name,_,kind,section in b.read_symbols() if kind==0xf and section}

def report():
    selftest()
    before=inv.verify_inputs()
    boot=kb.KC(inv.member('boot'))
    legacy=image(KERNEL,R95)
    names=image(Path('/workspace/FUSION-NOVA/inputs/astra-r94-parity-20261212/fusion-kext/claude-20261214-r112-integration/components/r112-kernel-x86_64.unstripped'), 'b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90')
    check(bool(names),'empty R112 external symbols')
    total=Count()
    counts=Counter()
    matches=Counter()
    missing=Counter()
    clients=defaultdict(set)
    candidates=Counter()
    exact=set()
    sections=0
    for ident,entry in boot.kext_entries():
        for sec in kb.Mach(boot.d,entry['fileoff']).sections():
            if not sec['flags']&0x80000400 or not sec['size']:
                continue
            sections+=1
            start=boot.fileoff(sec['va'])
            check(start is not None and boot.fileoff(sec['va']+sec['size']-1)==start+sec['size']-1,'text span')
            data=boot.d[start:start+sec['size']]
            marks=classify(data,total)
            for match in re.finditer(rb'[\x01-\x03]',marks):
                pos=match.start()
                target=sec['va']+pos+4+struct.unpack_from('<i',data,pos)[0]
                if not boot.in_kernel(target):
                    continue
                typ={1:'call',2:'jump',3:'conditional_jump'}[marks[pos]]
                counts[typ]+=1
                refs=[n for n,external in boot.by_addr.get(target,()) if external]
                if any(sym in names for sym in refs):
                    matches['external_name_present']+=1
                    exact.add(target)
                elif refs:
                    matches['external_name_absent']+=1
                    for sym in refs:
                        missing[sym]+=1
                        clients[sym].add(ident)
                else:
                    matches['no_exact_external_name']+=1
            # Raw byte coincidences at other positions are not counted as decoded calls.
            for match in re.finditer(rb'[\xe8\xe9]',data):
                pos=match.start()+1
                if pos+4>len(data) or marks[pos]:
                    continue
                target=sec['va']+pos+4+struct.unpack_from('<i',data,pos)[0]
                if target not in boot.by_addr or not boot.in_kernel(target):
                    continue
                exists=any(sym in names and ext for sym,ext in boot.by_addr[target])
                candidates['exact_name_present' if exists else 'unresolved']+=1
    check(inv.state()==before and counts and sum(counts.values())==sum(matches.values()),'failed accounting')
    return dict(boot_kexts=len(boot.kext_entries()),sections=sections,
            decoded=total[0],skipped_bytes=total[1],direct_in_sections=total[2],
            decoded_to_kernel=counts,reference_classes=matches,
            distinct_matched_targets=len(exact),missing_symbols=missing,consumers={k:sorted(v) for k,v in clients.items()},
            additional_byte_candidates_unproven=candidates,external_sets_identical=names==legacy,
            candidate_external_names=len(names), absent_from_candidate=sorted(legacy-names), added_to_candidate=sorted(names-legacy),
            capstone_sha256=hashlib.sha256(CAP.read_bytes()).hexdigest(),execution=False)
if __name__=='__main__':
    print(json.dumps(report(),sort_keys=True,indent=2))

