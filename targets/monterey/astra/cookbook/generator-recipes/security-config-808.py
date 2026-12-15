from pathlib import Path as P
import hashlib,json,subprocess as S,os,sys,shlex
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'security-config-808';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
tool=root/('intel-monterey-config-tool-rebuild-01' if host=='primary' else 'secondary-config-405')/'objroot'
base=P('/workspace') if host=='primary' else root/'full-repro-439/tree'
d=out/'security';d.mkdir()
argv=[str(repo/'SETUP/config/doconf'),'-c','-cpu','x86_64','-soc','none','-platform','MacOSX','-d',str(d),'-m',str(repo/'config'),'-s',str(repo/'security/conf'),'RELEASE']
env=dict(os.environ,OBJROOT=str(tool),SRCROOT=str(repo),SOURCE=str(repo/'security')+'/')
(d/'command.txt').write_text(shlex.join(argv)+'\n')
p=S.run(argv,cwd=d,env=env,capture_output=True)
(d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
expected={'audit.h': 'af0ecdd27408a36b31eb15b41b64b5377654af498d4b37119f3d86bbd13e08a7', 'config_fse.h': '67360c6ca4ef51aaf5fefde685e3a30884d6956842bd8be345f70fc6156835af', 'config_macf.h': 'b74eb3ae8d21ddacb2caaa53904149a47bdcff9c262ba9f3cde6b161600a21ac', 'config_macf_socket_subset.h': 'e79e2d3bdd2751b8c274a7666011e5e809a65bbb209bc886c048a7678dee3e16', 'meta_features.h': 'ad8409db2aaabdd92de56f74330b07020827d53829aee5244f661d7deee038ba'}
rows={}
for n,v in expected.items():
 k='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/security/RELEASE/'+n
 assert h(base/k)==v
 actual=h(d/n) if (d/n).is_file() else None
 rows[k]={'expected':v,'actual':actual,'status':'MATCH' if p.returncode==0 and actual==v else 'HOLD'}
r={'status':'PASS' if all(v['status']=='MATCH' for v in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh pinned RELEASE security configuration generation with independently built retained config tool. Exact historical header bytes; no runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'));print('doconf exit',p.returncode,p.stderr.decode(errors='replace')[-1000:])
