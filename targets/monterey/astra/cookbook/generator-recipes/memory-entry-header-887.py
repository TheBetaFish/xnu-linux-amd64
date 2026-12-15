from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'memory-entry-header-887';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
if host=='primary':
 m=P('/workspace/research/m1.5/mig-122')
 a=shlex.split((m/'preprocess/primary-release-kernel-private/logs/memory_entry.command').read_text())
 a=[x.replace('@ORIGINAL_ROOT@','/workspace') for x in a]
else:
 m=root/'secondary-mig-410'
 a=shlex.split((m/'fresh-preprocess/mach_vm.preprocess.command').read_text())
 assert a[-1]==str(repo/'osfmk/mach/mach_vm.defs');a[-1]=str(repo/'osfmk/mach/memory_entry.defs')
assert a[-1]==str(repo/'osfmk/mach/memory_entry.defs')
(out/'preprocess.command').write_text(shlex.join(a)+'\n')
p=S.run(a,cwd=out,capture_output=True);(out/'input.defs').write_bytes(p.stdout);(out/'preprocess.stderr').write_bytes(p.stderr);assert p.returncode==0
a=[str(m/'prefix/bin/mig'),'-arch','x86_64','-novouchers','-server','/dev/null','-user','/dev/null','-header','memory_entry.h',str(out/'input.defs')]
(out/'mig.command').write_text(shlex.join(a)+'\n')
p=S.run(a,cwd=out,env=dict(os.environ,MIGCOM=str(m/'prefix/bin/migcom'),MIGCC='clang'),capture_output=True)
(out/'mig.stdout').write_bytes(p.stdout);(out/'mig.stderr').write_bytes(p.stderr)
expected='e4d4ce5d624510fb11c9aca00d0e1e8e24db2ead637ac18636d08d5e14d9905c';f=out/'memory_entry.h';actual=h(f) if f.is_file() else None
r={'status':'PASS' if p.returncode==0 and actual==expected else 'HOLD','exit':p.returncode,'pin':pin,'header':'memory_entry.h','expected':expected,'actual':actual,'definition_sha256':h(repo/'osfmk/mach/memory_entry.defs'),'scope':'Fresh pinned declaration generation and exact historical header identity only.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'))
