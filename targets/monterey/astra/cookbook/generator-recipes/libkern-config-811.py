from pathlib import Path as P
import hashlib,json,subprocess as S,os,sys,shlex
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'libkern-config-811';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
tool=root/('intel-monterey-config-tool-rebuild-01' if host=='primary' else 'secondary-config-405')/'objroot'
base=P('/workspace') if host=='primary' else root/'full-repro-439/tree'
d=out/'libkern';d.mkdir()
argv=[str(repo/'SETUP/config/doconf'),'-c','-cpu','x86_64','-soc','none','-platform','MacOSX','-d',str(d),'-m',str(repo/'config'),'-s',str(repo/'libkern/conf'),'RELEASE']
env=dict(os.environ,OBJROOT=str(tool),SRCROOT=str(repo),SOURCE=str(repo/'libkern')+'/')
(d/'command.txt').write_text(shlex.join(argv)+'\n')
p=S.run(argv,cwd=d,env=env,capture_output=True)
(d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
expected={'config_kxld.h': 'b3612cbe68024223f836c6f7a6f58f94989d35ed795f26ac0123a4ee4ff45fd6', 'iotracking.h': 'cda0eb7ab3d5b6a4d17a2890584a7960e3ea3a9d8ab7f6c3b8774a7b054a5392', 'libkerncpp.h': '6b975a1a85d5461ba26540a7b88d755dc35b1123c9069fe80e16c665ad26b0f7', 'meta_features.h': '4ad6a57431948263c2545b12d1f067658e3e961f691ff5ec3a8add26e768d92c', 'zlib.h': 'e51c0412b3078bf2943e9e9d7bd9b07df8cf78e0c724f38a36cd7fcb1cb3bb09', 'zlibc.h': '9f4a276e5b7bf9a220d3ebc03ed6fcbcee80e289f5c2f2815babaecf7dcb5020'}
rows={}
for n,v in expected.items():
 k='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/libkern/RELEASE/'+n
 assert h(base/k)==v
 actual=h(d/n) if (d/n).is_file() else None
 rows[k]={'expected':v,'actual':actual,'status':'MATCH' if p.returncode==0 and actual==v else 'HOLD'}
r={'status':'PASS' if all(v['status']=='MATCH' for v in rows.values()) else 'HOLD','pin':pin,'rows':rows,'scope':'Fresh pinned RELEASE libkern configuration generation with independently built retained config tool. Exact historical header bytes; no runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'));print('doconf exit',p.returncode,p.stderr.decode(errors='replace')[-1000:])
