#!/usr/bin/env python3
from pathlib import Path as P
import argparse,hashlib,json,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();repo=a.vanilla.resolve();out=a.output.resolve();o=P(__file__).resolve().parent;d=o/'generator-recipes'
p=d/'pthread-provider-inputs-983-plan.json';q=d/'pthread-provider-inputs-983-filters.json'
assert h(p)=='702ae25a3e91fea49586c20f9fda8dc10f6255a8542a33e89378dfde629ce343' and h(q)=='c98fa2e5e8759c2554074872235261c2f140404678ad8828e8845eb70d65cf1e'
j=json.loads(p.read_text());f={v['source']:v for v in json.loads(q.read_text())}
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==j['pins']['xnu']
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());out.mkdir(parents=True,exist_ok=False);records=[];results=[]
for v in j['rows']:
 if v['kind']!='new_exact_filtered_header':continue
 src=repo/v['source'];assert src.resolve().is_relative_to(repo) and h(src)==v['source_sha256']==f[v['source']]['source_sha256']
 cmd=['unifdef',*j['flags'],str(src)]
 r=S.run(cmd,capture_output=True,timeout=10);assert r.returncode in (0,1)
 dst=out/v['source'];dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(r.stdout)
 actual=h(dst);assert actual==v['sha256']==f[v['source']]['filtered_sha256'],v['source']
 ids=[i for i,x in enumerate(m['files']) if x['path']==v['path'].removeprefix('/workspace/') and x['sha256']==actual]
 assert len(ids)==1
 records.append(dict(index=ids[0],sha256=actual,generator='CP983 unifdef export',outputs=[str(dst)]))
 results.append(dict(source=v['source'],source_sha256=h(src),argv=cmd,exit=r.returncode,sha256=actual,status='MATCH'))
assert len(records)==70
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS',rows=results),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print('70 filtered headers exact')
