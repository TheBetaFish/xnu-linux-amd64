# SPDX-License-Identifier: GPL-2.0-only
# OpenAI Codex GPT-6. Single private P01 initramfs layer for the Nova GRUB entry.
# Do not run against unreviewed artifacts. No kernel or module build.
from pathlib import Path as P
import re,hashlib,gzip,sys,json,os,stat,subprocess
here=P(__file__).resolve().parent; n=here.parent; nova=n.parents[3]
gen=nova/'testing/kbuild-shared-runtime/p01/cloud/run/out/usr/gen_init_cpio'
iso=nova/'iso-builder'
bb=iso/'root/usr/bin/busybox'; micro=iso/'platform-updates/early-microcode.cpio'
def sha(b):return hashlib.sha256(b).hexdigest()
def pin(f):return sha(f.read_bytes())
def require(ok,msg):
    if not ok:raise SystemExit(str(msg))
def read(*a):
    return subprocess.check_output(list(map(str,a)),timeout=18,text=True)
def store(f,b):
    with f.open('xb') as out:out.write(b)
def write(f,s):store(f,s.encode())
def check(data,members):
    at=0; seen=set(); layout=[]
    while True:
        h=data[at:at+110]; at+=110
        require(h[:6]==b'070701','newc format')
        ino,mode,uid,gid,links,mt,size,dm,dn,major,minor,nl,ck=[int(h[i:i+8],16) for i in range(6,110,8)]
        name=data[at:at+nl-1].decode()
        require(data[at+nl-1]==0 and not uid and not gid and not mt and not ck,name)
        at=(at+nl+3)&~3; body=data[at:at+size]; at=(at+size+3)&~3
        layout.append((name,ino,mode,uid,gid,links,mt,dm,dn,major,minor,nl,ck))
        if name=='TRAILER!!!':
            require(size==0 and not any(data[at:]),'archive tail');break
        require(name not in seen and name in members,name)
        m=members[name]
        require(mode==m['mode'] and len(body)==size and sha(body)==m['sha256'] and [major,minor]==m['dev'],name)
        seen.add(name)
    require(seen==set(members),'missing members')
    return layout
def pack(dst,files,nodes=False):
    dirs={str(a) for k in files for a in P(k).parents if str(a)!='.'}
    if nodes:dirs.update(['dev','sys','proc','run','tmp'])
    members={}; lines=[]
    for k in sorted(dirs):
        lines.append(f'dir /{k} 0755 0 0')
        members[k]=dict(mode=stat.S_IFDIR|0o755,sha256=sha(b''),dev=[0,0])
    if nodes:
        for s in (iso/'initramfs-nodes.list').read_text().splitlines():
            kind,name,mode,uid,gid,dev,major,minor=s.split()
            require(kind=='nod' and name in ['/dev/console','/dev/null'] and dev=='c',s)
            lines.append(s)
            members[name[1:]]=dict(mode=stat.S_IFCHR|int(mode,8),sha256=sha(b''),dev=[int(major),int(minor)])
    for k,(f,mode) in sorted(files.items()):
        require(f.is_file() and not P(k).is_absolute() and '..' not in P(k).parts and not re.search(r'[\s$]',str(f)+k),k)
        lines.append(f'file /{k} {f} {mode:04o} 0 0')
        members[k]=dict(mode=stat.S_IFREG|mode,sha256=pin(f),dev=[0,0])
    spec='\n'.join(lines)+'\n'
    raw=subprocess.run([gen,'-t','0','-'],input=spec.encode(),stdout=subprocess.PIPE,check=True,timeout=22).stdout
    check(raw,members)
    gz=gzip.compress(raw,compresslevel=3,mtime=0)
    store(dst,gz); check(gzip.decompress(dst.read_bytes()),members)
    write(P(str(dst)+'.spec'),spec);write(P(str(dst)+'.json'),json.dumps(members,indent=2)+'\n')
    print(dst.name,'members',len(members),'bytes',len(gz),'sha256',sha(gz))
# Kaby integration. Keep the five previously selected userspace files
# together and require the selected Monterey at staging and owner verification.
inputs={
    "opt/xnulinux/console.py": "e65226ac1cd9d0714287bbea85c3bccea2f6209c782be27ad4fee6cb4e93c5c7",
    "opt/xnulinux/md0.so": "8b3152b050df5db736e3a917c61fe1bbb41286ae8cefff7cfaf07d5233bf5304",
    "opt/xnulinux/root.hfs": "0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2",
    "opt/xnulinux/rootd": "e7e6da84e2d45c3d392a4aa08cbec8a809425e3602558ef135a440ab3d901ef5",
    "opt/xnulinux/terminal.py": "02596f6fcfd03b8ee78150131153bf750de1add32e8c712a421832a68ed07df5",
    "lib/firmware/xnu/kernel-x86_64.macho": "d61f3015493f3c9d08f85308986092c7b8557e579efc9b2ffd9ee51a0f422084"
}
def verify_inputs():
    sources={str(f.relative_to(n/'inputs')):f for f in (n/'inputs').rglob('*') if f.is_file() or f.is_symlink()}
    require(set(inputs)==set(sources),'input selection')
    for k,f in sources.items():
        require(not f.is_symlink() and pin(f)==inputs[k],k)
def verify_runtime(archive):
    # Match the closure and every newc member's metadata to the retained owner image.
    firmware='lib/firmware/xnu/kernel-x86_64.macho'
    evidence=n/'evidence/owner-linux/build.Og6GwoE2/media'
    parent=evidence/'readback/boot/runtime.cpio.gz'
    require(pin(parent)=='72ff90abb1a9cbd024f1452fe4e1bee75dba3ea9a43632063e0d25b41a37c78d','parent runtime')
    table=evidence/'runtime.cpio.gz.json'
    require(pin(table)=='b3903813af621395c582a62e6aa322496e59e941f18b815a58d787465bd109d5','parent runtime member table')
    members=json.loads(table.read_bytes())
    require(members[firmware]['sha256']=='d61f3015493f3c9d08f85308986092c7b8557e579efc9b2ffd9ee51a0f422084','parent firmware')
    previous=check(gzip.decompress(parent.read_bytes()),members)
    require(members[firmware]['sha256']==inputs[firmware],'unchanged firmware')
    current=check(gzip.decompress(archive.read_bytes()),members)
    require(current==previous,'runtime member order or newc metadata changed')
    print('Verified runtime',pin(archive),'Mach-O',inputs[firmware],'members',len(members))

def runtime(dst):
    verify_inputs()
    files={'bin/busybox':(bb,0o500),'sbin/insmod':(P('/usr/sbin/insmod').resolve(),0o500),
           'usr/bin/python3':(P('/usr/bin/python3').resolve(),0o500)}
    for f in (n/'inputs').rglob('*'):
        if f.is_file():
            require(not f.is_symlink(),f)
            files[str(f.relative_to(n/'inputs'))]=(f,f.stat().st_mode&0o777)
    require(len(files)==9,'unexpected input count')
    script="""import sys,os
from pathlib import Path
for p in sys.argv[1:]:
    exec(compile(Path(p).read_bytes(),p,'exec'),{'__name__':'imports_only','__file__':p})
import encodings.ascii,encodings.latin_1,encodings.utf_8,encodings.aliases,ctypes._endian
for p in sorted({getattr(m,'__file__','') for m in sys.modules.values()}):
    if p.startswith('/usr/lib/python'):print(p)
"""
    pyfiles=read('/usr/bin/python3','-ISB','-c',script,here/'init',n/'inputs/opt/xnulinux/terminal.py',n/'inputs/opt/xnulinux/console.py').splitlines()
    for k in pyfiles:
        require(k.startswith('/usr/lib/python3.13/'),k)
        files[k[1:]]=(P(k),0o444)
    for k,(f,mode) in list(files.items()):
        if not (k in ('usr/bin/python3','sbin/insmod','opt/xnulinux/rootd') or k.endswith('.so')):continue
        out=read('ldd',f)
        require('not found' not in out,k)
        for dep in re.findall(r'(/(?:usr/)?lib[^ \t\n]+)\s+\(0x',out):
            files[dep[1:]]=(P(dep).resolve(),0o555)
    require('lib64/ld-linux-x86-64.so.2' in files,'interpreter')
    require(all(any(x.endswith('/'+p) for x in files) for p in ['tty.py','os.py','encodings/utf_8.py','libcrypto.so.3','libc.so.6']), 'runtime closure')
    pack(dst,files,True)
    verify_runtime(dst)
def owner(ev,expected):
    # Only package the owner's exact reviewed receipt. No installation or boot.
    require(ev.parent==n/'evidence/owner-linux' and re.fullmatch(r'build\.[A-Za-z0-9]{8}',ev.name),ev)
    require(pin(ev/'terminal.json')==expected and (ev/'wrapper.rc').read_text()=='0\n','owner receipt')
    a=json.loads((ev/'terminal.json').read_text())
    verify_inputs()
    tree=json.loads((n/'selection.json').read_text())['tree']
    require(re.fullmatch('[0-9a-f]{64}',tree) and a['provider_tree']==tree and not a['runtime'] and a['autostart']==0,'provider')
    require(a['release']=='7.3.5-lqx2-p01-dev' and a['firmware']=='xnu/kernel-x86_64.macho' and a['bootargs']=='rd=md0 serial=3','loader')
    require(a['monterey_sha256']==pin(n/'inputs/lib/firmware/xnu/kernel-x86_64.macho'),'Mach-O')
    for name,h in a['files'].items():require(pin(ev/'private'/name)==h,name)
    for f in (n/'inputs').rglob('*'):
        if f.is_file():require(a['files'][str(f.relative_to(n/'inputs'))]==pin(f),f)
    require(len(a['files'])==8,'expected six runtime inputs, one module, one Linux')
    require((ev/'modpost.status').read_text()=='PASSED\n' and (ev/'vermagic.status').read_text()=='VERIFIED\n','module')
    subprocess.run(['sha256sum','--quiet','--strict','-c','SHA256SUMS'],cwd=here,check=True)
    ko=ev/'private/lib/modules/7.3.5-lqx2-p01-dev/extra/xnu.ko'
    image=ev/'private/boot/vmlinuz-7.3.5-lqx2-p01-dev'
    require(pin(ko)==pin(ev/'xnu.ko') and pin(image)==pin(nova/'testing/kbuild-shared-runtime/p01/cloud/run/out/arch/x86/boot/bzImage'),'pair')
    ids=[a['linux_build_id'],a['xnu_module_build_id'],a['monterey_sha256'],pin(ko)]
    require([len(i) for i in ids]==[40,40,64,64] and all(re.fullmatch('[0-9a-f]+',i) for i in ids),'ids')
    output=ev/'media'; boot=output/'stage/boot'
    (boot/'grub').mkdir(parents=True)
    write(output/'owner.ids','\n'.join(ids)+'\n')
    pack(boot/'owner.cpio.gz',{'init':(here/'init',0o500),'xnu.ko':(ko,0o400),'owner.ids':(output/'owner.ids',0o400)})
    for extra in ['spec','json']:(boot/('owner.cpio.gz.'+extra)).rename(output/('owner.cpio.gz.'+extra))
    runtime(boot/'runtime.cpio.gz')
    for extra in ['spec','json']:(boot/('runtime.cpio.gz.'+extra)).rename(output/('runtime.cpio.gz.'+extra))
    for src,rel in [(image,'vmlinuz'),(micro,'early-microcode.cpio'),(here/'grub.cfg','grub/grub.cfg')]:
        store(boot/rel,src.read_bytes())
        require(pin(src)==pin(boot/rel),rel)
    files=sorted(f for f in boot.rglob('*') if f.is_file())
    require(len(files)==5,'GRUB members')
    write(output/'stage.sha256',''.join(pin(f)+'  '+str(f.relative_to(output))+'\n' for f in files))
    print('Prepared private GRUB input directory only',output)
if __name__=='__main__':
    require(pin(gen)=='b7fecd25c9c75bb7ec21e82fd28c1e0ae5cf7b11915991e666bd4bb510b00cc5',gen)
    require(pin(bb)=='7ae95c260622412ceba6eb9f45d68f616cdc091a1d71d6c0a08b5875bb2c31dd',bb)
    require(pin(micro)=='58cee14c07bbebe6e7d08346fc7b29b0bf40166847d815c09959d877e2aed0b7',micro)
    subprocess.run(['grub-script-check',here/'grub.cfg'],check=True)
    if sys.argv[1:]==['runtime']:runtime(here/'runtime.cpio.gz')
    elif len(sys.argv)==3 and sys.argv[1]=='verify-runtime':verify_runtime(P(sys.argv[2]))
    elif len(sys.argv)==4 and sys.argv[1]=='owner':owner(P(sys.argv[2]).resolve(),sys.argv[3])
    else:raise SystemExit('runtime, verify-runtime ARCHIVE or owner RECEIPT_DIR TERMINAL_JSON_SHA256')
