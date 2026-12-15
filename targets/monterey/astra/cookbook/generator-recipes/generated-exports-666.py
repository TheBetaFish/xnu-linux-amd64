from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'generated-exports-666';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
paths=json.loads((root/'dependency-closure-666/RESULT.json').read_text())['paths']
base='research/m1.5/full-kernel-build-2026-11-25/obj/EXPORT_HDRS/'
rows={}
d=out/'sysproto';d.mkdir();master=d/'bsd.syscalls.master'
a=['unifdef','-URC_ENABLE_XNU_PRODUCT_INFO_FILTER',str(repo/'bsd/kern/syscalls.master')]
p=S.run(a,cwd=d,capture_output=True);(d/'unifdef.stderr').write_bytes(p.stderr);assert p.returncode in (0,1);master.write_bytes(p.stdout)
assert h(master)=='b216ba0bd79748f5299c2c02b40c0fc6793a6ae3e9d3df02209ac604797be2c4'
a=[str(repo/'bsd/kern/makesyscalls.sh'),str(master),'proto']
(d/'command.txt').write_text('TARGET='+str(d)+' '+shlex.join(a)+'\n')
p=S.run(a,cwd=d,env=dict(os.environ,TARGET=str(d)),capture_output=True)
(d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr);assert p.returncode==0
k=base+'bsd/sys/sysproto.h';actual=h(d/'sysproto.h');assert actual==paths[k]['sha256'],actual
rows[k]={'actual':actual,'status':'MATCH','generator_sha256':h(repo/'bsd/kern/makesyscalls.sh'),'input_sha256':h(master)}
d=out/'task';d.mkdir()
if host=='primary':
 migroot=P('/workspace/research/m1.5/mig-122')
 a=shlex.split((migroot/'preprocess/primary-release-kernel-private/logs/task.command').read_text())
 a=[x.replace('@ORIGINAL_ROOT@','/workspace') for x in a]
else:
 migroot=root/'secondary-mig-410'
 a=shlex.split((migroot/'fresh-preprocess/mach_vm.preprocess.command').read_text())
 assert a[-1]==str(repo/'osfmk/mach/mach_vm.defs');a[-1]=str(repo/'osfmk/mach/task.defs')
assert a[-1]==str(repo/'osfmk/mach/task.defs')
(d/'preprocess.command').write_text(shlex.join(a)+'\n')
p=S.run(a,cwd=d,capture_output=True);(d/'input.defs').write_bytes(p.stdout);(d/'preprocess.stderr').write_bytes(p.stderr);assert p.returncode==0
a=[str(migroot/'prefix/bin/mig'),'-arch','x86_64','-novouchers','-server','/dev/null','-user','/dev/null','-header','task.h',str(d/'input.defs')]
(d/'mig.command').write_text(shlex.join(a)+'\n')
p=S.run(a,cwd=d,env=dict(os.environ,MIGCOM=str(migroot/'prefix/bin/migcom'),MIGCC='clang'),capture_output=True)
(d/'mig.stdout').write_bytes(p.stdout);(d/'mig.stderr').write_bytes(p.stderr);assert p.returncode==0
k=base+'osfmk/mach/task.h';actual=h(d/'task.h');assert actual==paths[k]['sha256'],actual
rows[k]={'actual':actual,'status':'MATCH','definition_sha256':h(repo/'osfmk/mach/task.defs')}
r={'status':'PASS','pin':pin,'rows':rows,'scope':'Fresh standard upstream syscall prototype and MIG user-header generation from pinned source using existing host tools and exact historical profile. No policy changes, runtime or qualification claim.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(h(out/'RESULT.json'),r)
