from pathlib import Path as P
import hashlib,json,subprocess as S,os,sys,shlex
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'osfmk-config-793';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
tool=root/('intel-monterey-config-tool-rebuild-01' if host=='primary' else 'secondary-config-405')/'objroot'
base=P('/workspace') if host=='primary' else root/'secondary-expand-428/tree'
d=out/'osfmk';d.mkdir()
argv=[str(repo/'SETUP/config/doconf'),'-c','-cpu','x86_64','-soc','none','-platform','MacOSX','-d',str(d),'-m',str(repo/'config'),'-s',str(repo/'osfmk/conf'),'RELEASE']
env=dict(os.environ,OBJROOT=str(tool),SRCROOT=str(repo),SOURCE=str(repo/'osfmk')+'/')
(d/'command.txt').write_text(shlex.join(argv)+'\n')
p=S.run(argv,cwd=d,env=env,capture_output=True)
(d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
expected=json.loads((root/'source-stage-793/RESULT.json').read_text())['unresolved']
rows={}
for k,v in expected.items():
 if '/RELEASE/libsa/' in k:continue
 assert h(base/k)==v
 n=P(k).name;actual=h(d/n) if (d/n).is_file() else None
 rows[k]={'expected':v,'actual':actual,'status':'MATCH' if p.returncode==0 and actual==v else 'HOLD'}
r={'status':'PASS' if all(v['status']=='MATCH' for v in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh pinned RELEASE OSFMK configuration generation; exact historical header comparison, no changed configuration or runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print('RESULT',r['status'],len(rows),sum(v['status']=='MATCH' for v in rows.values()),h(out/'RESULT.json'));print('HOLD',[(P(k).name,v) for k,v in rows.items() if v['status']!='MATCH']);print('doconf exit',p.returncode,p.stderr.decode(errors='replace')[-1000:])
