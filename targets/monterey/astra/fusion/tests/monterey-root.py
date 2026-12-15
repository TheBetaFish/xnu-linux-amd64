#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Private host check using the packed md0 library. No module, device, or child."""
import ctypes as C, errno, hashlib, os, runpy, sys, tempfile
from pathlib import Path
here = Path(__file__).resolve().parents[1]
def need(condition, msg):
    if not condition:
        raise RuntimeError(msg)
def check(runtime, owner):
    media = runpy.run_path(str(here/'recipes/make-astra-media.py'))
    def files(data):
        return {n:b for _, n, b, _ in media['cpio_entries'](data)}
    r, o = files(runtime), files(owner)
    ctrl, init = {}, {'__name__':'checked_init'}
    exec(compile(r['opt/xnulinux/terminal.py'],'terminal.py','exec'),ctrl)
    exec(compile(o['init'],'init','exec'),init)
    need(init['ALLOWED_MODES']==('recovery','development','diagnostics'), 'unexpected modes')
    args=ctrl['boot_args']({}).encode()
    mode=ctrl['RECOVERY_MODE']
    ro=ctrl['boot_args'](None).encode()
    need((mode,args,ro)==(b'recovery-cow',b'rd=md0 xnucow=1 serial=3',b'rd=md0 serial=3'),'root selector')
    so=r['opt/xnulinux/md0.so']
    need(hashlib.sha256(so).hexdigest()==ctrl['PINS']['md0.so'],'reader library')
    need(mode+b'\0' in r['opt/xnulinux/xnu-display-fb'],'mode absent')
    with tempfile.TemporaryDirectory(dir=here.parent) as temp:
        path=Path(temp)/'md0.so'
        path.write_bytes(so)
        lib=ctrl['library'](path)
        # Occupied session stops at EBUSY immediately after argument checks.
        for m,a,auto,expect in [(mode,args,0,errno.EBUSY),(mode,ro,0,errno.EINVAL),
                                (b'recovery',args,0,errno.EINVAL),(mode,args,1,errno.EINVAL)]:
            s=ctrl['Session'](os.getpid(),-1)
            rc=lib.md0_deferred_begin(s,b'/not-a-reader',m,b'/unused',b'/unused',auto,a,1)
            need(rc==-expect and s.pid==os.getpid(),'md0 admission '+repr((m,a,rc)))
        params=ctrl['params'].__globals__
        params['PARAMS']=Path(temp)
        for k,v in dict(image=ctrl['FIRMWARE'],bootargs=args.decode(),autostart='0',state='stopped',
                        linux_cpu='1',ram_mb='512',hostdisk_rw='0').items():
            (Path(temp)/k).write_text(v+'\n')
        ctrl['params'](1,512,{})
        (Path(temp)/'bootargs').write_text(ro.decode()+'\n')
        try: ctrl['params'](1,512,{})
        except RuntimeError as e: need('bootargs' in str(e),'wrong failure')
        else: raise RuntimeError('accepted stale module args')
    print('Packed init three modes, md0.so COW selector accepted to busy guard, mixed modes, autostart and stale arguments refused')
if __name__=='__main__':
    api=runpy.run_path(str(here/'tests/boot-chain-test.py'))
    checks=list(api['package_negatives'](here))
    need(checks and all(ok for name,ok in checks),str(checks))
    print('Package cases',len(checks))
    # Supply the real parent and matched artifacts for an in-memory archive check.
    m=runpy.run_path(str(here/'recipes/make-astra-media.py'))
    parent,bz,pair,reader=map(Path,sys.argv[1:])
    cfg=m['preflight'](parent, ('recovery','development','diagnostics'))
    if b'set timeout=10\n' not in cfg or b'xnufusion.tty=$3 ' not in cfg:
        raise RuntimeError('KVM automatic Recovery entry missing')
    for old,new in ((b'set default=0',b'set default=1'),(b'set timeout_style=menu',b'set timeout_style=hidden'),
                    (b' /boot/darwin.cpio.gz; then',b'; then'),(b'fusion_load development',b'fusion_load recovery'),
                    (b'loglevel=4" tty1',b'loglevel=4" ttyS0')):
        try: m['check_menu'](cfg.replace(old,new),('recovery','development','diagnostics'))
        except SystemExit: pass
        else: raise RuntimeError('accepted invalid GRUB selection '+str(old))
    print('Menu selection and isolation: five negative cases refused')
    pair=m['read_pair'](pair,bz)
    display=runpy.run_path(str(here/'recipes/astra-display.py'))['read_display'](reader)
    with tempfile.TemporaryDirectory(dir=here.parent) as tmp:
        for name in ('boot/runtime.cpio.gz','boot/owner.cpio.gz'):
            m['extract'](parent,name,Path(tmp)/name)
        layer=m['darwin_layer'](Path(tmp))
        print('Isolated Darwin HFS layer',m['sha'](layer))
        runtime,owner,*_=m['prepare_archives'](Path(tmp),pair,display)
    print('Archive payloads',m['sha'](runtime),m['sha'](owner))
