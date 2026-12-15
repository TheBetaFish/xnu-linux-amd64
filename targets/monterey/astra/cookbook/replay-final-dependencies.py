#!/usr/bin/env python3
from pathlib import Path as P
import argparse,json,hashlib,subprocess as S,shutil,sys,os
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','config','compiler','mig-bin','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();o=P(__file__).resolve().parent;d=o/'generator-recipes/final-dependencies';out=a.output.resolve();repo=a.vanilla.resolve();cfg=a.config.resolve()/'osfmk';cc=a.compiler.resolve();mig=a.mig_bin.resolve()
out.mkdir(parents=True,exist_ok=False)
for n,w in json.loads((d/'FILES.json').read_text()).items():
 p=d/n;assert h(p)==w;f=out/n;f.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,f)
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());records=[]
def record(i,f,kind):
 assert h(f)==m['files'][i]['sha256'];records.append(dict(index=i,sha256=h(f),generator=kind,outputs=[str(f)]))
j=json.loads((out/'pinned-remainder.json').read_text());assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==j['pin']
for v in j['rows']:
 f=out/'pinned'/v['source'];f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(S.check_output(['git','-C',str(repo),'show',j['pin']+':'+v['source']]));record(v['index'],f,'pinned Git blob')
for n in ('profile-origin-891','mbed-glue-origin-893','crypto-glue-origin-906'):
 q=S.run([sys.executable,str(out/(n+'.py')),str(out)],cwd=out,capture_output=True,timeout=30)
 (out/(n+'.stdout')).write_bytes(q.stdout);(out/(n+'.stderr')).write_bytes(q.stderr);assert q.returncode==0,(n,q.stderr)
for i in (3056,3057,3058,3059,3481,3488,3496,3500,3505):
 f=out/m['files'][i]['reference'];record(i,f,'historical profile adaptation / diagnostic vector generator')
assert h(cc)=='172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a'
assert h(mig/'mig')=='2a6d42d899054f51e49e34568c27912bfd9ff05dfb7e308a5f345d4da8737e0b'
assert h(mig/'migcom')=='cb47ed9304507530bff2896cc252a44049e071a6c63c829f0e4a4d36c1700d2a'
r=json.loads((cfg.parent/'RESULT.json').read_text());assert all(h(cfg/n)==v for n,v in r['runs']['osfmk']['outputs'].items())
v=json.loads((out/'strict-mig-command.json').read_text())['argv'];prefix='/workspace/research/m1/xnu';omitted=[t for t in v[1:] if t.startswith('-I') and not t[2:].startswith(prefix)]
cmd=[str(mig/'mig'),'-I'+str(cfg)]+[t.replace(prefix,str(repo)) for t in v[1:] if t not in omitted]
q=out/'strict-mig';q.mkdir();p=S.run(cmd,cwd=q,env=dict(os.environ,MIGCC=str(cc),MIGCOM=str(mig/'migcom')),capture_output=True,timeout=20)
(q/'stderr').write_bytes(p.stderr);(q/'stdout').write_bytes(p.stdout)
f=q/'vm_map_server.h';ok=p.returncode==0 and f.is_file() and h(f)==m['files'][2349]['sha256']
if ok:record(2349,f,'historical CP433 strict MIG generation')
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS_SCOPED_RECONSTRUCTION' if ok else 'PARTIAL_HOLD',strict_mig=dict(exit=p.returncode,argv=cmd,omitted_historical_roots=omitted,actual=h(f) if f.is_file() else None,expected=m['files'][2349]['sha256']),count=len(records)),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print(len(records),'exact records; strict MIG',ok)
