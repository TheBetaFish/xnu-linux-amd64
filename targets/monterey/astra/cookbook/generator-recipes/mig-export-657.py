from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'mig-export-657';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
old=json.loads((root/'exported-header-origin-655/RESULT.json').read_text())
rows={}
for k,v in old['rows'].items():
 if v['status']!='ORIGIN_OPEN':continue
 name=P(k).name;stem=P(name).stem;d=out/stem;d.mkdir()
 if host=='primary':
  migroot=P('/workspace/research/m1.5/mig-122')
  a=shlex.split((migroot/'preprocess/primary-release-kernel-private/logs'/(stem+'.command')).read_text())
  a=[x.replace('@ORIGINAL_ROOT@','/workspace') for x in a]
 else:
  migroot=root/'secondary-mig-410'
  a=shlex.split((migroot/'fresh-preprocess/mach_vm.preprocess.command').read_text())
  assert a[-1]==str(repo/'osfmk/mach/mach_vm.defs');a[-1]=str(repo/'osfmk/mach'/(stem+'.defs'))
 assert a[-1]==str(repo/'osfmk/mach'/(stem+'.defs'))
 (d/'preprocess.command').write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=d,capture_output=True);(d/'input.defs').write_bytes(p.stdout);(d/'preprocess.stderr').write_bytes(p.stderr);assert p.returncode==0
 a=[str(migroot/'prefix/bin/mig'),'-arch','x86_64','-novouchers','-server','/dev/null','-user','/dev/null','-header',name,str(d/'input.defs')]
 (d/'mig.command').write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=d,env=dict(os.environ,MIGCOM=str(migroot/'prefix/bin/migcom'),MIGCC='clang'),capture_output=True)
 (d/'mig.stdout').write_bytes(p.stdout);(d/'mig.stderr').write_bytes(p.stderr);assert p.returncode==0
 actual=h(d/name)
 rows[k]={'definition_sha256':h(repo/'osfmk/mach'/(stem+'.defs')),'expected':v['sha256'],'actual':actual,'status':'MATCH' if actual==v['sha256'] else 'HOLD'}
assert len(rows)==2
r={'status':'PASS' if all(x['status']=='MATCH' for x in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh preprocessing of pinned definitions and MIG122 header generation on two independent environments; retained compiler and MIG tools. No runtime or license qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n')
print(h(out/'RESULT.json'),r['status'],rows)
