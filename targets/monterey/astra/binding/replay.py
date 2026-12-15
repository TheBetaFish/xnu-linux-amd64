# Private owner-only incremental Kbuild replay. Paths inside the read-only toolroot.
from pathlib import Path as P
import os,sys,subprocess as sp,hashlib,re,struct,json,gzip
def need(ok,msg):
    if not ok: raise SystemExit(msg)
def sha(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
def capture(*a):return sp.check_output(a,text=True).strip()
def table(p):
    body=P(p).read_text().split('xnu_vector_spans[] = {')[1].split('};')[0]
    r=[struct.pack('<II32B',*[int(i,16) for i in re.findall('0x[0-9a-f]+',line)]) for line in body.splitlines() if '0x' in line]
    need(len(r)==69,'span count')
    return b''.join(r)
def gates(data,halt):
    def count(off):return data.count(struct.pack('<Q',0xffffff8000000000+off))
    need(count(0x724de8)==1 and count(halt)==2 and all(count(x)==0 for x in
         (0xaf46e9,0xaf4ca9,0xaf4ce9) if x!=halt),'BSP return identity mismatch')
def confirm(p,want,other):
    data=P(p).read_bytes()
    need(data.count(want)==1 and other not in data,'wrong FKI table '+str(p))
cpu='drivers/fki/x86_64/exec/cpu.o'
boot='arch/x86/boot/'
z=boot+'compressed/'
bz=boot+'bzImage'
src=P('/source')/P(cpu).parent
comp=P('/work/components')
mode=sys.argv[1]
need(mode in ('--check','--relink'),'mode')
need(P.cwd()==P('/work/build/kbuild'),'wrong workdir')
old=table('/work/old.h')
new=table(comp/'r112-xnu_vector_input.h')
need(old!=new and table(src/'xnu_vector_input.h')==new,'vector overlay')
need(sha(src/'bsp_identity.h')==sha(comp/'r112-bsp_identity.h'),'BSP overlay')
need(sha('vmlinux')=='72c6e6b3aa9c5e3dd8f7de8c8f4b70e8f0035f172a1641931a7cf1b5858c01ca' and sha(bz)=='d7478d083d297198cd1810a3632a43af33b073f7359d09c20301ac415982bb0a','parent mismatch')
confirm(cpu,old,new);confirm('vmlinux',old,new)
gates(P(cpu).read_bytes(),0xaf46e9)
binding=json.loads((comp/'r112-binding.json').read_bytes())
need(binding['halt']=='0xaf4ce9' and binding['idle']=='0x724de8' and
     binding['kernel']==sha(comp/'r112-kernel-x86_64.unstripped'),'HFS gate provenance')
members=capture('ar','t','vmlinux.a').splitlines()
need(len(members)==2411 and members.count(cpu)==1 and all(P(x).is_file() for x in members),'archive incomplete')
saved={n:sha(n) for n in members+['Module.symvers','.config','init/version-timestamp.o','vmlinux.a']}
need(sha('.config')==sha('../resolved.config'),'config mismatch')
cmds={}
order=[cpu,'vmlinux.o','vmlinux.unstripped','vmlinux',boot+'voffset.h',z+'misc.o',z+'vmlinux.bin',z+'vmlinux.relocs',z+'vmlinux.bin.gz',z+'piggy.S',z+'piggy.o',z+'vmlinux',boot+'vmlinux.bin',boot+'zoffset.h',boot+'header.o',boot+'setup.elf',boot+'setup.bin',bz]
for name in order:
    p=P(name)
    line=(p.parent/('.'+p.name+'.cmd')).read_text().splitlines()[0]
    key,c=line.split(' := ',1)
    need(os.path.normpath(key[9:])==name and key.startswith('savedcmd_'),key)
    c=c.replace('$(pound)','#').replace('$$','$').removesuffix(';  true')
    need('$(' not in c and not c.startswith('make '),c)
    sp.run(['bash','-n','-c',c],check=True)
    cmds[name]=c
need('CONFIG_X86_KERNEL_IBT=y' in P('.config').read_text(),'link profile')
need('init/version-timestamp.o' in P('/source/scripts/link-vmlinux.sh').read_text(),'link script')
print('Verified original Linux, 2411 members, both FKI overlays and 18 saved command lines',flush=True)
if mode=='--check':sys.exit(0)
os.environ.update(SRCARCH='x86',ARCH='x86_64',srctree='/source',objtree='.',KBUILD_LDS='arch/x86/kernel/vmlinux.lds',NM='nm',CC='gcc',CONFIG_SHELL='/bin/bash',MAKE='/bin/bash /work/reuse-version.sh',KBUILD_AFLAGS='-m64 -D__ASSEMBLY__')
for n,c in cmds.items():
    if n==z+'misc.o' and sha(boot+'voffset.h')==sha('/work/parent/kbuild/'+boot+'voffset.h'):continue
    print('REPLAY',n,flush=True)
    sp.run(['bash','-e','-o','pipefail','-c',c],check=True)
    need(P(n).stat().st_size>0,n)
    if n in (cpu,'vmlinux.o','vmlinux'):confirm(n,new,old)
need([n for n,h in saved.items() if sha(n)!=h]==[cpu],'unexpected object change')
need(gzip.decompress(P(z+'vmlinux.bin.gz').read_bytes())==P(z+'vmlinux.bin').read_bytes()+P(z+'vmlinux.relocs').read_bytes(),'gzip mismatch')
need(P(bz).read_bytes().count(P(z+'vmlinux.bin.gz').read_bytes())==1,'payload mismatch')
ids=re.findall(r'Build ID: ([0-9a-f]{40})',capture('readelf','-n','vmlinux'))
need(len(ids)==1 and ids[0]!='cf216c60b4d78f26306422350839b5817538b005','build ID')
need(ids[0]!='a11ad14c41ce5ba78be9c6699b89eb1b8be8477a','SIDT-only Linux ID')
for data in (P(cpu).read_bytes(),P('vmlinux').read_bytes(),P(z+'vmlinux.bin').read_bytes()):
    gates(data,0xaf4ce9)
record=dict(halt=binding['halt'],idle=binding['idle'],binding_sha256=sha(comp/'r112-binding.json'),linux_id=ids[0],files={n:sha(n) for n in [cpu,'vmlinux',bz,'.config','Module.symvers']},kernel=sha(comp/'r112-kernel-x86_64.unstripped'),reused=2410)
P('../fki-relink.json').write_text(json.dumps(record,indent=2)+'\n')
print('FKI RELINK VERIFIED',record)

