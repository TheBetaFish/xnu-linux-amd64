from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'mach-headers-798';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
rows={}
for stem,expected in {'processor':'b104b34bb68bdc8d312b6ed25d5f7cfb63495c0b1982b5747894b6892193ac93','thread_act':'d8e0fa674ad61032e9a07b7d87d8d4548940ff1005d07d173f16ba90c12bb002','mach_vm':'1607392ec9338dd2ce4d6411c14fbfd4f081f0565b9c2bb1518120f3bb838d93'}.items():
 d=out/stem;d.mkdir();name=stem+'.h';definition=repo/'osfmk/mach'/(stem+'.defs')
 if host=='primary':
  m=P('/workspace/research/m1.5/mig-122')
  a=shlex.split((m/'preprocess/primary-release-kernel-private/logs'/(stem+'.command')).read_text())
  a=[x.replace('@ORIGINAL_ROOT@','/workspace') for x in a]
 else:
  m=root/'secondary-mig-410'
  a=shlex.split((m/'fresh-preprocess/mach_vm.preprocess.command').read_text())
  assert a[-1]==str(repo/'osfmk/mach/mach_vm.defs');a[-1]=str(definition)
 assert a[-1]==str(definition)
 (d/'preprocess.command').write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=d,capture_output=True);(d/'input.defs').write_bytes(p.stdout);(d/'preprocess.stderr').write_bytes(p.stderr);assert p.returncode==0
 a=[str(m/'prefix/bin/mig'),'-arch','x86_64','-novouchers','-server','/dev/null','-user','/dev/null','-header',name,str(d/'input.defs')]
 (d/'mig.command').write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=d,env=dict(os.environ,MIGCOM=str(m/'prefix/bin/migcom'),MIGCC='clang'),capture_output=True)
 (d/'mig.stdout').write_bytes(p.stdout);(d/'mig.stderr').write_bytes(p.stderr)
 f=d/name;actual=h(f) if f.is_file() else None
 rows[name]={'status':'MATCH' if p.returncode==0 and actual==expected else 'HOLD','exit':p.returncode,'expected':expected,'actual':actual,'definition_sha256':h(definition)}
r={'status':'PASS' if all(v['status']=='MATCH' for v in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh pinned declaration generation and exact historical header identity only.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'))
