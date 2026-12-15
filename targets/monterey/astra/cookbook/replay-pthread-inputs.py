#!/usr/bin/env python3
"""Replay historical provider inputs only; no semantic or license admission."""
from pathlib import Path as P
import argparse,json,hashlib,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','pthread','unixnu','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();o=P(__file__).resolve().parent;d=o/'generator-recipes';out=a.output.resolve()
for n,w in [('pthread-header-plan-969.json','8450d30f94768e12fdbc2baecdd56c73b559d8e59e8e15168d4b25173c364af4'),('pthread-provider-inputs-983-plan.json','702ae25a3e91fea49586c20f9fda8dc10f6255a8542a33e89378dfde629ce343'),('pthread-pointer-compat-984.patch','ad8573de8d0f91e710130d7f5a75e432dfbd55ea340209f0fbfd283347581d43')]:assert h(d/n)==w
j=json.loads((d/'pthread-header-plan-969.json').read_text());p=json.loads((d/'pthread-provider-inputs-983-plan.json').read_text());assert j['pins']==p['pins'] and j['flags']==p['flags']
repos={'xnu':a.vanilla.resolve(),'pthread':a.pthread.resolve(),'unixnu':a.unixnu.resolve()}
for n,r in repos.items():assert S.check_output(['git','-C',str(r),'rev-parse','HEAD'],text=True).strip()==j['pins'][n]
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());out.mkdir(parents=True,exist_ok=False)
def source(repo,rel,expected):
 assert not P(rel).is_absolute() and '..' not in P(rel).parts
 b=S.check_output(['git','-C',str(repos[repo]),'show',j['pins'][repo]+':'+rel])
 assert hashlib.sha256(b).hexdigest()==expected
 return b
raw=out/'raw';raw.mkdir()
prior={(x['path'],x['sha256']):x for x in j['rows']}
rows=[];records=[]
patchrows=[x for x in p['rows'] if x['kind']=='modified_provider_source_review_pending']
trace=next(x for x in j['rows'] if x['kind']=='trace_cast')
for v in patchrows+[trace]:
 f=raw/v['source'];f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(source('pthread',v['source'],v['source_sha256']))
patch=d/'pthread-pointer-compat-984.patch'
# Apply the original three-file patch to fresh upstream sources only.
r=S.run(['patch','--batch','--forward','--fuzz=0','-p1','-i',str(patch)],cwd=raw,capture_output=True)
(out/'patch.stdout').write_bytes(r.stdout);(out/'patch.stderr').write_bytes(r.stderr);assert r.returncode==0
for v in p['rows']:
 if v['kind']=='prior_exact_header':
  z=prior[(v['path'],v['sha256'])]
 elif v['kind']=='modified_provider_source_review_pending':
  z=dict(v,kind='patched_provider',repo='pthread')
 else:continue
 f=out/'view'/v['path'].removeprefix('/workspace/');assert f.resolve().is_relative_to(out/'view');f.parent.mkdir(parents=True,exist_ok=True)
 if z['kind'] in ('trace_cast','patched_provider'):data=(raw/z['source']).read_bytes()
 else:
  data=source(z['repo'],z['source'],z['source_sha256'])
  if z['kind']=='filter':
   r=S.run(['unifdef',*j['flags']],input=data,capture_output=True,timeout=10);assert r.returncode in (0,1);data=r.stdout
  else:assert z['kind']=='copy'
 f.write_bytes(data);actual=h(f);assert actual==v['sha256'],v['path']
 ids=[i for i,x in enumerate(m['files']) if x['path']==v['path'].removeprefix('/workspace/') and x['sha256']==actual];assert len(ids)==1
 records.append(dict(index=ids[0],sha256=actual,generator='CP969/983/984 provider input reconstruction',outputs=[str(f)]))
 rows.append(dict(index=ids[0],kind=z['kind'],repo=z['repo'],source=z['source'],sha256=actual,status='MATCH'))
assert len(records)==256
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS_SCOPED_PROVIDER_INPUT_REPLAY',rows=rows),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print('256 exact provider inputs')
