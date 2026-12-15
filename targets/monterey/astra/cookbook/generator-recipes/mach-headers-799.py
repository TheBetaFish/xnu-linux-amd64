from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'mach-headers-799';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
rows={}
for stem,expected in {'mach_host': '69ed64cd3cc4e237c13308486f1c39d3d140d03b6ae91ecfecde9412713d006e', 'mach_port': '3efc1321cfe83f2b4f56e68fe74c2468f777785328496016b5706717628a817c', 'memory_object_control': '22990e6e15a7af7f8ccbf480f8a6f099865148f465f7ab18ea35591d88f73d4a', 'upl': '91f9ef5bb4c8fe7fe8c329f144ccd194d578b36f4cc715e1ca9652b80a458809', 'mach_voucher_attr_control': '8d138d4c11e931040a827435fd2b60ae85cc6fcd3b7ffc2da071f3a87fba152e'}.items():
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
