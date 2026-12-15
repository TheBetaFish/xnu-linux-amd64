#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Historical boot inputs, source checks only."""
import hashlib, json, re
from pathlib import Path
base=Path(__file__).resolve().parent
def read(name):return (base/name).read_bytes()
def sha(data):return hashlib.sha256(data).hexdigest()
def need(ok,reason):
    if not ok:raise SystemExit(reason)
manifest=read('standalone/sources.json')
need(sha(manifest)=='52f2b838ee0db63b3985382d941201e60cda7349ffbb7fb49b45bda161e52858','source index')
for p,h in json.loads(manifest).items():
    need(sha(read(p))==h,p)
grub=json.loads(read('boot-inputs/FILES.json'))
recipe=read('boot-inputs/historical-grub-recipe.json')
need(sha(recipe.replace(b'@ROOT@/',b'/' + b'workspace/'))==grub['historical-grub-recipe.json'],'DP083 recipe')
recipe=json.loads(recipe)
need(sum(k.startswith('modules/') for k in grub)==304,'module inventory')
for key,h in recipe['replacement_hashes'].items():
    need(grub['modules/'+key]==h,key)
seed=read('executable-root/iso-tree/boot/grub/grub.cfg')
need(sha(seed)==recipe['source_config_sha256'],'DP081 seed')
need(seed.replace(b'-v rd=md0;',b'-v rd=md0 serial=3;')==read('standalone/grub.cfg'),'DP361 GRUB')
old={}
for m,count in zip(json.loads(read('standalone/members.json')),[10,11,14],strict=True):
    need(m['kernel']=='574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de','DP361 kernel')
    need(len(m['members'])==count and old.items()<=m['members'].items(),'preserve root files')
    old=m['members']
need(m['iso'].encode() in read('graphics/interactive.SHA256'),'desktop ISO pin')
need(sha(read('probe.txt'))==old['/probe.txt'],'probe contents')
for name in ['darwin.h','start.S','dsh.c','session.c','tool.c']:
    need(read('tty/'+name)==read('graphics/wm1/'+name),name)
for line in read('graphics/interactive.SHA256').decode().splitlines():
    pin,path=line.split()
    if path.endswith('.py'):need(sha(read('graphics/'+path))==pin,path)
fb=read('display/fbterm.c').decode()
t=fb.replace('int main(void)','static int fb_serial(void)').replace('D2(open,XFB_PATH,RDWR_NOCTTY)','D2(sys_dup2,0,3)').replace('CTL(fd,XFB_','transport(fd,XFB_')
t=t.replace('static void newline(void)',read('graphics/transport.c').decode()+'\nstatic void newline(void)')
need(t.encode()==read('graphics/wm1/fbserial.c'),'serial renderer')
for p in ['terminal','parity','fusion']:
    need(sha(read('../media/'+p+'/boot/grub.cfg'))=='0f4bb45751f075c6f9508b677f0f77817c57bdb30fe116d407a5acbb393041d1',p)
need(b'console=ttyS1' in read('../parent/boot/grub.cfg'),'separate Linux log')
menu=read('../../fusion/boot/grub-recovery.cfg')
need(sha(menu)=='e9600753534cf8d19dbb8b3dfa1aab01928db4d865668640dccb352c89e48757','Astra menu')
items=re.findall(rb'(?m)^menuentry "([^"]+)"',menu)
need(len(items)==7 and sum(b'unavailable' in x for x in items)==3,'menu count')
print('GRUB sources verified. DP361 root records 10, 11, 14. Astra menu follows.')
for title in items:print(title.decode())
print('No media, guest execution or installed system verified.')
