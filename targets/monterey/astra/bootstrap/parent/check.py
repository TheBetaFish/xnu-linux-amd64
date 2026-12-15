#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Offline checks for the historical terminal parent. No images or modules."""
from pathlib import Path as P
import hashlib,runpy,json,sys
here=P(__file__).resolve().parent
root=here.parents[1]
def need(v,why):
    if not v:raise SystemExit(why)
def sha(b):return hashlib.sha256(b).hexdigest()
def read(p):return (here/p).read_bytes()
need(__debug__,'Use normal Python checks')
need(sha(read('ipc/inputs.json'))=='0c61343773e7c5d158570f2d67d25358105aaf78651f3ff475504f95ab2fc8a2','IPC plan')
media=runpy.run_path(str(root/'fusion/recipes/make-astra-media.py'))
prof=runpy.run_path(str(root/'fusion/recipes/r112_profile.py'))
console=(root/'fusion/controller/console.py').read_bytes()
term=prof['stamp_controller'](read('controller/terminal.py'),'development',sha(console))
prof['check_args'](term,'rd=md0 serial=3')
init=prof['stamp_init'](read('boot/init'),term)
need(sha(term)==media['PARENT_TERMINAL'],'terminal stamp')
need(sha(init)==media['PARENT_INIT'],'init stamp')
need(sha(read('boot/grub.cfg'))==media['PARENT']['boot/grub/grub.cfg'],'GRUB')
raw=read('runtime-inputs.json')
need(sha(raw)=='63ea86a8b814b5d860fed10ba04bd7bb9ac2e387ccd28d13e162b35bbdb0ed64','parent inputs')
members=json.loads(raw)
members['opt/xnulinux/console.py']['sha256']=sha(console)
members['opt/xnulinux/terminal.py']['sha256']=sha(term)
members['lib/firmware/xnu/kernel-x86_64.macho']['sha256']='b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90'
now=sha((json.dumps(members,indent=2)+'\n').encode())
need(now=='341c59a9cf55a0ce0c42a272c3f2d1e2d68a12dc930414d8b05d238c67fc4700','ordered runtime contract')
print('Parent controller, init and GRUB match. Reconstructed 90-member contract',now)
plan=json.loads(read('ipc/inputs.json'))
for name,h in plan['commands'].items():
    data=read('ipc/'+name).replace(b'@ROOT@/',b'/' + b'workspace/').replace(b'@CLANG19@/',b'/usr/lib/llvm-19/lib/clang/19/include/')
    need(sha(data)==h,name)
entries=plan['headers_and_sources']
for row in plan['units']:
    need(entries[row['primary']]['file'] and row['primary'] in row['dependencies'],row['primary'])
external=[]
for name,entry in entries.items():
    if not entry['file']:
        external.append(name)
        continue
    f=root/entry['file']
    need(f.resolve().is_relative_to(root) and not f.is_symlink() and sha(f.read_bytes())==entry['sha256'],name)
print('IPC compile inputs',len(entries),'local',len(entries)-len(external),'external',len(external))
if '--list-external' in sys.argv:print(*external,sep='\n')
print('Source check only. No IPC objects, runtime archive, ISO or boot verified.')
