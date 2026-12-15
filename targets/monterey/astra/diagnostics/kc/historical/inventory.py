#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Read the pinned private 21G83 KC metadata. No executable output or payload changes."""
from pathlib import Path
import hashlib
import json
import os
import plistlib
import resource
import runpy
import struct
import subprocess

HERE=Path(__file__).resolve().parent
NOVA=HERE.parents[3]
SOURCE=NOVA/'inputs/shared-critical-path-20261211/build/recovery-compatibility.py'
MEDIA=NOVA.parent/'XNU Fusion/Monterey-Recovery/com.apple.recovery.boot'
IMAGE=MEDIA/'BaseSystem.dmg'
CHUNKS=MEDIA/'BaseSystem.chunklist'
PIN_IMAGE='79314d33b881c896c1afbcff929ff798b33489c6c4362dc1b20aaed1b6831119'
PIN_CHUNKS='7ff09b6da279e30bba9971ad2f3a98431213b508bf8be860ef53126824c38908'
ROOT='macOS Base System/System/Library/KernelCollections/'
FILES={
    'boot':('BootKernelExtensions.kc',68157440,'9e3b8caa17f4dda48e39ad972db0395e375aee54d88868e43f8dbb0fe86e3c0e'),
    'pageable':('BaseSystemKernelExtensions.kc',40960000,'ff05801473ed428dbdabaacef05e321777321a7436dbf938ce0a0e37316096e1'),
    'manifest':('BaseSystemKernelExtensions.kc.bundles',4866,'c55458de935e60a1167114fbce4008615530bf3568adb783d6a6378aeda96535')
}
KERNEL='com.apple.kernel'
def check(ok,reason):
    if not ok:
        raise ValueError(reason)

def pin(file,expected):
    with file.open('rb') as stream:
        check(hashlib.file_digest(stream,'sha256').hexdigest()==expected,'pin mismatch: '+file.name)

pin(SOURCE,'a85a7d8ffd88fb81993ef43dec6e2cf47ac8d8339c418395bf5989e1c70556e7')
mach=runpy.run_path(str(SOURCE))
commands=mach['commands']

def state():
    return [(s.st_dev,s.st_ino,s.st_size,s.st_mtime_ns,s.st_ctime_ns) for s in (IMAGE.stat(),CHUNKS.stat())]

def verify_inputs():
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))
    before=state()
    pin(IMAGE,PIN_IMAGE)
    pin(CHUNKS,PIN_CHUNKS)
    check(state()==before,'media changed')
    return before

def member(role):
    name,size,pinned=FILES[role]
    data=subprocess.check_output(['7z','x','-so','-spd',str(IMAGE),ROOT+name],timeout=30)
    check(len(data)==size and hashlib.sha256(data).hexdigest()==pinned,'wrong '+role+' collection input')
    return data

def arch(d,k,default=None):
    # Monterey OSKext::getPropertyForHostArch picks one dictionary, without merging.
    return d.get(k+'_x86_64',d.get(k,default)) if k.startswith(('OS','IO')) else d.get(k,default)

def prelink(data,role):
    check(struct.unpack_from('<4I',data)==(0xfeedfacf,0x1000007,3,12),'expected x86_64 fileset')
    uuid=mach['uuid'](data,0)
    entries={}
    info=None
    fixups=0
    for c,lc in commands(data):
        if c==0x19:
            segment,va,vs,fo,fs,mp,ip,ns,_=struct.unpack_from('<16s4Q4I',lc,8)
            check(len(lc)==72+80*ns and fo<=len(data) and fs<=len(data)-fo,'invalid segment')
            if segment.rstrip(b'\0')==b'__PRELINK_INFO':
                check(info is None and ns==1,'prelink section count')
                sect,sg,addr,length,offset=struct.unpack_from('<16s16sQQI',lc,72)
                check(sect.rstrip(b'\0')==b'__info' and sg==segment and addr==va and offset==fo and 0<length<=fs,'prelink bounds')
                info=plistlib.loads(data[offset:offset+length].rstrip(b'\0'))
        elif c==0x80000035:
            va,fo,key,reserved=struct.unpack_from('<QQII',lc,8)
            check(key>=32 and fo<=len(data)-32 and not reserved,'invalid fileset record')
            ident=mach['string'](lc,key)
            check(ident not in entries,'duplicate entry '+ident)
            kind=struct.unpack_from('<I',data,fo+12)[0]
            check(kind==(2 if ident==KERNEL else 11),'inner filetype')
            entries[ident]=(fo,va,mach['uuid'](data,fo))
        elif c==0x80000034:
            fixups+=1
    check(info and fixups==1,'missing prelink metadata or fixups')
    check(info['_PrelinkKCID'].hex()==uuid,'KCID disagrees with LC_UUID')
    check((KERNEL in entries)==(role=='boot'),'wrong kernel membership')
    check(('_BootKCID' in info)==(role=='pageable'),'wrong boot identity link')
    rows={}
    for d in info['_PrelinkInfoDictionary']:
        ident=d['CFBundleIdentifier']
        check(ident not in rows,'duplicate bundle '+ident)
        present=ident in entries
        check(present==('_PrelinkExecutableSize' in d),'fileset vs prelink mismatch '+ident)
        off=None
        if present:
            off,addr,uid=entries[ident]
            check(addr==d['_PrelinkExecutableLoadAddr']&((1<<64)-1),'load address disagreement '+ident)
            check(uid==d['OSBundleUUID'].hex(),'UUID disagreement '+ident)
        row=dict(collection=role,fileoff=off,CFBundleVersion=d['CFBundleVersion'],
                 OSBundleCompatibleVersion=arch(d,'OSBundleCompatibleVersion'),
                 OSBundleRequired=arch(d,'OSBundleRequired'),
                 OSBundleLibraries=arch(d,'OSBundleLibraries',{}),
                 x86_override='OSBundleLibraries_x86_64' in d,
                 OSKernelResource=bool(arch(d,'OSKernelResource',False)))
        rows[ident]=row
    check(not set(entries)-set(rows)-{KERNEL},'unindexed executable')
    name,size,digest=FILES[role]
    summary=dict(name=name,bytes=size,sha256=digest,fileset_entries=len(entries),bundles=len(rows),
                 uuid=uuid,boot_uuid=info.get('_BootKCID',b'').hex() or None)
    if role=='boot':
        inner=mach['kernel'](data,True)
        summary.update(kernel_header=entries[KERNEL][0],kernel_uuid=entries[KERNEL][2],
                       darwin_release=inner['darwin_release'],xnu_revision=inner['xnu_revision'])
        check(inner['darwin_release']=='21.6.0' and inner['xnu_revision']=='8020.141.5','unexpected XNU identity')
    return summary,rows

def paired(boot,pageable):
    check(boot['uuid']==pageable['boot_uuid'] and boot['uuid']!=pageable['uuid'],'cross-KC ID mismatch')

def inspect():
    before=verify_inputs()
    boot,b=prelink(member('boot'),'boot')
    pg,p=prelink(member('pageable'),'pageable')
    paired(boot,pg)
    check(not set(b)&set(p),'overlapping bundles')
    check(state()==before,'media changed')
    return dict(build='21G83',image_sha256=PIN_IMAGE,chunklist_sha256=PIN_CHUNKS,boot=boot,pageable=pg,
                bundles={**b,**p},execution=False)

if __name__=='__main__':
    print(json.dumps(inspect(),sort_keys=True,indent=2))

