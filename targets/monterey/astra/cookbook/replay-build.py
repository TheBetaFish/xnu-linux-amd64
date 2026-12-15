#!/usr/bin/env python3
"""Bounded build entry point using independently routed exact source inputs."""
from pathlib import Path as P
import argparse,json,hashlib,os,subprocess as S,shutil,sys
def h(p):
 with P(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','compiler-bin','cctools-as','llvm19','llvm19-lib','linker','input-map','output'):ap.add_argument('--'+n,type=P,required=True)
ap.add_argument('--jobs',type=int,choices=(1,2,3),default=3)
ap.add_argument('--indices',type=int,nargs='+')
a=ap.parse_args();o=P(__file__).resolve().parent;out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
manifest=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());inputs=json.loads((o/'INPUTS.json').read_text());routes=json.loads(a.input_map.read_text())['records'];assert len(routes)==len(manifest['files'])==7567
for i,(r,v) in enumerate(zip(routes,manifest['files'])):assert r['index']==i and r['sha256']==v['sha256']==h(r['path'])
def run(name,cmd):
 p=S.run(cmd,cwd=out,capture_output=True);(out/(name+'.stdout')).write_bytes(p.stdout);(out/(name+'.stderr')).write_bytes(p.stderr);assert p.returncode==0,(name,p.returncode,p.stderr[-1000:])
wanted=set(a.indices or range(1114));assert wanted<=set(range(1114));objects={}
for name in ('11','BATCH','HISTORICAL','PLANS','ACTIVE','SPECIAL','ASM'):
 recipe='STAGED-RECIPE-'+name+'.json';r=json.loads((o/recipe).read_text());ids={v['index'] for v in r['units']}&wanted
 if not ids:continue
 d=out/name
 if name=='ASM':
  assert ids=={v['index'] for v in r['units']},'assembly selection must include entire historical group'
  cmd=[sys.executable,str(o/'replay-asm.py'),'--vanilla',str(a.vanilla.resolve()),'--compiler',str(a.compiler_bin.resolve()/'clang'),'--cctools-as',str(a.cctools_as.resolve()),'--llvm19',str(a.llvm19.resolve()),'--llvm19-lib',str(a.llvm19_lib.resolve())]
 else:cmd=[sys.executable,str(o/'replay-staged.py'),'--vanilla',str(a.vanilla.resolve()),'--compiler-bin',str(a.compiler_bin.resolve()),'--recipe',recipe,'--jobs',str(a.jobs),'--indices',*map(str,sorted(ids))]
 run(name,cmd+['--input-map',str(a.input_map.resolve()),'--output',str(d)])
 for i in ids:
  f=d/str(i)/'object.o';assert h(f)==inputs[i]['sha256'];assert i not in objects;objects[i]=f
assert set(objects)==wanted
if wanted!=set(range(1114)):
 print('exact integrated sample',len(objects));raise SystemExit(0)
assert h(a.linker)=='9c5e352a849d835380497b97bf92dd60aa30e3428d212cc42591dfef57c5b7d0'
j=json.loads((o/'link.command.json').read_text());cmd=j['argv'];cmd[0]=str(a.linker.resolve())
for opt,n,w in [('-alias_list','all-alias.exp','1a25d761bb5fa4ae8d5c9f0e87ce2539cdd8c9051dd8519989970abe01a58989'),('__symbolsets','symbolsets.plist','f21f346401509a08b9b13b3d90573d7eb738b7f0c7a5d94d309cdb89ad435f41')]:
 p=o/'link-inputs'/n;assert h(p)==w;cmd[cmd.index(opt)+1]=str(p)
names=[]
for i in sorted(objects):
 f=out/'inputs'/f'{i:04d}'/P(inputs[i]['path']).name;f.parent.mkdir(parents=True);shutil.copyfile(objects[i],f);assert h(f)==inputs[i]['sha256'];names.append(str(f))
(out/'link.filelist').write_text('\n'.join(names)+'\n');kernel=out/'kernel-x86_64.unstripped';cmd[cmd.index('-filelist')+1]=str(out/'link.filelist');cmd[cmd.index('-o')+1]=str(kernel)
p=S.run(cmd,cwd=out,env={**os.environ,**j['env_override']},capture_output=True);(out/'link.stderr').write_bytes(p.stderr);assert p.returncode==0 and not S.check_output(['llvm-nm','-u',str(kernel)],text=True).strip()
b=o/'boot-inputs'
for n,w in json.loads((b/'FILES.json').read_text()).items():assert h(b/n)==w
tree=out/'iso-tree';(tree/'boot/grub').mkdir(parents=True)
for f,d in [(kernel,tree/'kernel'),(b/'root.hfs',tree/'root.hfs'),(o/'grub.cfg',tree/'boot/grub/grub.cfg')]:shutil.copyfile(f,d)
run('iso',['grub-mkrescue','-d',str(b/'modules'),'-o',str(out/'probe.iso'),str(tree)])
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS_SCOPED_INTEGRATED_BUILD',objects=1114,kernel_sha256=h(kernel),iso_sha256=h(out/'probe.iso'),scope='Exact object hashes, fresh link and ISO. Retained root/modules and installed tools; historical source/ABI/license HOLDs unchanged.'),indent=2)+'\n')
