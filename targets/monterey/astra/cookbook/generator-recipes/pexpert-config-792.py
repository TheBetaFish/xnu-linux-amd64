from pathlib import Path as P
import hashlib,json,subprocess as S,os,sys,shlex
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'pexpert-config-792';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
tool=root/('intel-monterey-config-tool-rebuild-01' if host=='primary' else 'secondary-config-405')/'objroot'
base=P('/workspace') if host=='primary' else root/'full-repro-439/tree'
d=out/'pexpert';d.mkdir()
argv=[str(repo/'SETUP/config/doconf'),'-c','-cpu','x86_64','-soc','none','-platform','MacOSX','-d',str(d),'-m',str(repo/'config'),'-s',str(repo/'pexpert/conf'),'RELEASE']
env=dict(os.environ,OBJROOT=str(tool),SRCROOT=str(repo),SOURCE=str(repo/'pexpert')+'/')
(d/'command.txt').write_text(shlex.join(argv)+'\n')
p=S.run(argv,cwd=d,env=env,capture_output=True)
(d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
expected={'config_dtrace.h':'f8c1ac08c61f8115dc74a10c8cf23803d5d1ba6db06dbdad96562c66f60832c9','meta_features.h':'62ecb94a329a3f40bb8ba1ce1445019b7fc8ef5e9a589cf6aea34c01c7a9926e'}
rows={}
for n,v in expected.items():
 k='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/pexpert/RELEASE/'+n
 assert h(base/k)==v
 actual=h(d/n) if (d/n).is_file() else None
 rows[k]={'expected':v,'actual':actual,'status':'MATCH' if p.returncode==0 and actual==v else 'HOLD'}
r={'status':'PASS' if all(v['status']=='MATCH' for v in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh pinned RELEASE pexpert configuration generation with independently built retained config tool. Exact historical header bytes; no runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'));print('doconf exit',p.returncode,p.stderr.decode(errors='replace')[-1000:])
