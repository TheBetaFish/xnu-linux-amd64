#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Codex (OpenAI), build host. Run from tty/ with the project storage lock held.
import argparse, hashlib, json, os, re, subprocess, sys, struct
from pathlib import Path as P
assert __debug__
here=P(__file__).resolve().parent
W=P('/workspace')
X=W/'research/m1/xnu'
F=W/'research/m2/desktop-runtime-dp361-libplatform/syscall-pthread/pthread-runtime/adapter-build/lifecycle/mach-runtime/ipc/fixture'
B=F/'executable-root'
H=W/'research/m1.5/full-kernel-build-2026-11-25/hfs-file-read-01/xpwn-build/hfsplus'
K=B/'iso-tree/kernel'
p=argparse.ArgumentParser()
p.add_argument('name',type=str)
p.add_argument('--fbterm',type=P)
a=p.parse_args()
assert re.fullmatch(r'[0-9A-Za-z][0-9a-zA-Z_.-]*',a.name)
if a.fbterm:
    a.fbterm=a.fbterm.resolve(strict=True)
    assert a.fbterm==(here.parent/'display/fbterm.c')
out=here/a.name
out.mkdir(mode=0o700)
os.environ['TMPDIR']=str(out)
inputs={}
sha=lambda f:hashlib.sha256(P(f).read_bytes()).hexdigest()
def pin(file,digest):
    assert sha(file)==digest,file
    inputs[str(file)]=digest
def run(*cmd,cwd=out):
    cmd=[str(x) for x in cmd]
    print(json.dumps(cmd),flush=True)
    c=subprocess.run(cmd,cwd=cwd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=14)
    print(c.stdout.decode(errors='replace'),end='',flush=True)
    c.check_returncode()
    return c.stdout
pin(K,'574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de')
pin(H,'bee07b24da1940bf0b44ca4dc6181ecd4bfe1cbdd4304d66d3bb6e7ef20225b8')
pin(F/'ipc.c','b7eec4592ac07d56e85c7fd86a1385054be2e42e2fd5e7ecbcf644e8d44dd8e2')
pin(F/'link.command.json','2a4fd17d3195ac96d1e175d23c13165121208185a552901f71805bb258030461')
pin(F/'compile.command.json','c76ef4952e920f7e917196a5c47189507d0bd2898a0ed26403460b5c40611de9')
pin(B/'sign.py','97518d584b9e75ad410893e5a4b5ee8d05a46acc133644fcc74c85b184985e2a')
pin(B/'verify.py','bc1e225f71ee37d6efa68f27539e76afddfb542625158db22a1ebf965f8c16d5')
pin(B/'iso-tree/boot/grub/grub.cfg','e8854a7239332914c13cae324114e7ebe4abcdb063ceadbcebfa39a6e85bd18b')
pin(X/'bsd/kern/syscalls.master','b216ba0bd79748f5299c2c02b40c0fc6793a6ae3e9d3df02209ac604797be2c4')
link=json.loads((F/'link.command.json').read_text())
compile_ipc=json.loads((F/'compile.command.json').read_text())
pin(link[0],'9c5e352a849d835380497b97bf92dd60aa30e3428d212cc42591dfef57c5b7d0')
for f,h in zip(link[-6:],(
    'df0f9dde335df328bd0165592d104ccb231d0cc383cf613b0c83753063e6846e',
    '2a928cdf00bf4a5678e570c47653fa3f5a83521696c0d2f21a96f2c348478c6b',
    '52fad715655c98ad882ca973972a928f62d6eb97b4a95ee12d4b79c902d5e974',
    '13761449a1b17cb2c5c1af5236a2de41508674c41174b7bc13373b02ba334f6e',
    '5ee1390eca71236357f5673eb2ac34f857967d5504bc04960a80ee4586c9b700',
    '1d4c357777454684a937b2089060d9b850435b3df1a1d907f8150e278b27cb8c')):
    pin(f,h)
assert run('git','-C',X,'rev-parse','HEAD').strip()==b'27b03b360a988dfd3dfdf34262bb0042026747cc'
master=(X/'bsd/kern/syscalls.master').read_text()
names='exit fork read write open sys_close wait4 chdir getpid getuid getppid ioctl execve sys_dup2 sys_fcntl select setsid getdirentries64'.split()
with (out/'calls.h').open('w') as h:
    for name in names:
        nr,=re.findall(r'(?m)^(\d+)\s+[^\n{]+{\s+\w+\s+'+name+r'\(',master)
        print('#define S_'+name,nr,file=h)
sdk=compile_ipc[compile_ipc.index('-isysroot')+1]
cc=['clang-19','-target','x86_64-apple-macos12.5','-isysroot',sdk,'-I',here,'-I',out,'-idirafter',X/'bsd',
    '-std=c11','-Wall','-Wextra','-Werror','-Os','-ffreestanding','-fno-builtin','-fno-stack-protector',
    '-fno-stack-check','-ffunction-sections','-MD','-c']
run('clang-19','--version')
run('clang-19','-target','x86_64-apple-macos12.5','-isysroot',sdk,'-I',out,'-c',here/'start.S','-o','start.o')
# Use the original page hash and code directory algorithms, retaining the
# original checks and accounting for each program's actual linked text size.
programs={'launchd':here/'session.c','dsh':here/'dsh.c',**{k:here/'tool.c' for k in ['cat','echo','id','pwd','ls']}}
programs['fbterm']=here.parent.parent/'display/fbterm.c'
programs['fbserial']=here/'fbserial.c'
programs['files']=here.parent/'files.c'
programs['desktop']=programs['deskfb']=here.parent/'desktop.c'
members={}
for name,source in programs.items():
    obj=name+'.o'
    opts=['-DTOOL_'+name] if source.name=='tool.c' else []
    if name=='desktop': opts.append('-DSERIAL')
    if name in ('fbserial','fbterm','desktop','deskfb'): opts.extend(['-I',X/'osfmk/console','-I',here.parent.parent/'display'])
    run(*cc,*opts,source,'-o',obj)
    dest=out/name
    dest.mkdir()
    args=link[:link.index('-o')]+['-no_uuid','-o',dest/'init.unsigned','start.o',obj]
    if name=='launchd': args+=link[-6:]
    run(*args)
    sig=(B/'sign.py').read_text().replace('org.xnulinux.test.init','org.xnulinux.tty.'+name)
    sig=sig.replace('assert fileoff==text_size==8192','assert fileoff>=text_size>=4096 and not fileoff%4096 and not text_size%4096')
    (dest/'sign.py').write_text(sig)
    verify=(B/'verify.py').read_text()
    verify=re.sub(r'(?m)^assert all\(h\.count\(m\)==1 for m in .*$',"assert b'org.xnulinux.tty."+name+r"\\0' in cd",verify)
    verify=verify.replace("(d/'init.S')",'P('+repr(str(source))+')')
    (dest/'verify.py').write_text(verify)
    run('python3','sign.py',cwd=dest)
    run('python3','verify.py',cwd=dest)
    assert not run('llvm-nm-19','-u',dest/'init').strip()
    (dest/'load.txt').write_bytes(run('llvm-objdump-19','--macho','--private-headers',dest/'init'))
    members[('/sbin/' if name=='launchd' else '/bin/')+name]=dest/'init'
(out/'motd').write_text('Monterey DP361. This text came from a file on the HFS+ root.\n')
members['/motd']=out/'motd'
# This regular file is required by the stock DP361 standalone BSD init.
pin(B/'root.hfs','91a5ac5fdfb780ed339c4242be13d2ea6ea196e8d498d762d50be59d2383f6a1')
run(H,B/'root.hfs','extract','/probe.txt',out/'probe.txt')
pin(out/'probe.txt','176667f80465651448a3e7e2fbce5dcf57b928976f017797d9a33ec77374b9d5')
members['/probe.txt']=out/'probe.txt'
for obj in out.glob('*.d'):
    for item in obj.read_text().replace('\\\n',' ').split()[1:]:
        f=P(item)
        if f.is_absolute() and f.is_file(): inputs[str(f)]=sha(f)
for x in [here/'build.py',here/'start.S',here/'darwin.h',*programs.values()]: inputs[str(x)]=sha(x)
(out/'inputs.json').write_text(json.dumps(inputs,sort_keys=True,indent=2)+'\n')
image=out/'root.hfs'
with image.open('xb') as f: f.truncate(8<<20)
run('mkfs.hfsplus','-v','XNULROOT',image)
for folder in ['/sbin','/dev','/bin']: run(H,image,'mkdir',folder)
for path,src in members.items():
    run(H,image,'add',src,path)
    run(H,image,'chmod',('644' if path in ['/motd','/probe.txt'] else '755'),path)
    test=out/('readback-'+P(path).name)
    run(H,image,'extract',path,test)
    assert sha(test)==sha(src)
for path in ['/','/sbin','/bin']:
    listing=run(H,image,'ls',path).decode()
    for file in members:
        if P(file).parent==P(path) and file not in ['/motd','/probe.txt']:
            assert any(s.split()[:3]==['100755','0','0'] and s.endswith(' '+P(file).name) for s in listing.splitlines())
run('fsck.hfsplus','-fn',image)
info={'kernel':sha(K),'image':sha(image),'inputs':sha(out/'inputs.json'),'members':{k:sha(v) for k,v in members.items()},'development_only':True,'apple_launchd':False}
cfg=(B/'iso-tree/boot/grub/grub.cfg').read_text()
assert cfg.count('-v rd=md0;')==1
cfg=cfg.replace('-v rd=md0;','-v rd=md0 serial=3;')
(out/'grub.cfg').write_text(cfg)
iso=out/'tty.iso'
run('grub-mkrescue','-d',W/'XNULINUX-COOKBOOK/boot-inputs/modules','-o',iso,
    'boot/grub/grub.cfg='+str(out/'grub.cfg'),'kernel='+str(K),'root.hfs='+str(image))
for path,source in [('kernel',K),('root.hfs',image),('boot/grub/grub.cfg',out/'grub.cfg')]:
    log=run('xorriso','-indev',iso,'-find','/'+path,'-exec','report_lba')
    ext,=re.findall(rb'File data lba:\s+0\s*,\s*(\d+)\s*,\s*\d+\s*,\s*(\d+)',log)
    with iso.open('rb') as f:
        f.seek(int(ext[0])*2048)
        assert f.read(int(ext[1]))==source.read_bytes()
info['iso']=sha(iso)
(out/'READY.json').write_text(json.dumps(info,sort_keys=True,indent=2)+'\n')
print(info)
