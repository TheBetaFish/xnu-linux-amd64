#!/usr/bin/env python3
"""Reconstruct remaining pthread filtered export variants from pinned XNU."""
from pathlib import Path as P
import argparse,hashlib,json,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();o=P(__file__).resolve().parent;repo=a.vanilla.resolve();out=a.output.resolve()
p=o/'generator-recipes/pthread-provider-inputs-983-plan.json';assert h(p)=='702ae25a3e91fea49586c20f9fda8dc10f6255a8542a33e89378dfde629ce343'
j=json.loads(p.read_text());assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==j['pins']['xnu']
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());out.mkdir(parents=True,exist_ok=False);records=[];rows=[]
for i in (7525,7526,7531,7532,7534,7535,7536,7538,7539,7541,7542,7543,7546,7549,7551,7552,7553,7556,7558,7560,7561,7562,7564,7565):
 v=m['files'][i];rel=v['path'].split('/compile-02/headers/',1)[1];src=repo/rel
 assert src.resolve().is_relative_to(repo)
 data=S.check_output(['git','-C',str(repo),'show',j['pins']['xnu']+':'+rel]);assert hashlib.sha256(data).hexdigest()==h(src)
 cmd=['unifdef',*j['flags']];r=S.run(cmd,input=data,capture_output=True,timeout=10);assert r.returncode in (0,1)
 dst=out/rel;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(r.stdout);assert h(dst)==v['sha256']
 records.append(dict(index=i,sha256=h(dst),generator='CP983 unifdef profile on retained active export',outputs=[str(dst)]))
 rows.append(dict(index=i,source=rel,source_sha256=h(src),argv=cmd,exit=r.returncode,status='MATCH'))
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS',rows=rows),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print(len(records),'active filtered exports exact')
