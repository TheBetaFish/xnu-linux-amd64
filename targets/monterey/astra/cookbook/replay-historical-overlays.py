#!/usr/bin/env python3
from pathlib import Path as P
import argparse,hashlib,json,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();repo=a.vanilla.resolve();out=a.output.resolve();o=P(__file__).resolve().parent;d=o/'generator-recipes/historical-overlays'
j=json.loads((d/'PLAN.json').read_text());assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==j['pin']
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());out.mkdir(parents=True,exist_ok=False);records=[];rows=[]
for i,v in enumerate(j['rows']):
 q=out/str(i);q.mkdir();f=q/'original';f.write_bytes(S.check_output(['git','-C',str(repo),'show',j['pin']+':'+v['source']]));assert h(f)==v['source_sha256']
 dest=q/P(v['source']).name
 if v['patch']:
  p=d/v['patch'];assert h(p)==v['patch_sha256']
  r=S.run(['patch','--batch','--forward','--fuzz=0','-o',str(dest),str(f),str(p)],capture_output=True);(q/'patch.stdout').write_bytes(r.stdout);(q/'patch.stderr').write_bytes(r.stderr);assert r.returncode==0
 else:dest.write_bytes(f.read_bytes())
 assert h(dest)==v['expected']
 for k in v['indices']:
  assert m['files'][k]['sha256']==h(dest);records.append(dict(index=k,sha256=h(dest),generator='historical XNU overlay/copy',outputs=[str(dest)]))
 rows.append(dict(source=v['source'],sha256=h(dest),status='MATCH'))
assert len(records)==len({x['index'] for x in records})
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS',rows=rows),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print(len(records),'overlay records exact')
