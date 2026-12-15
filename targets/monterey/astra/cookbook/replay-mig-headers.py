#!/usr/bin/env python3
from pathlib import Path as P
import argparse,json,hashlib,os,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','clang','mig-bin','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();repo=a.vanilla.resolve();cc=a.clang.absolute();mig=a.mig_bin.resolve();out=a.output.resolve()
o=P(__file__).resolve().parent;r=json.loads((o/'GENERATOR-RECIPE-MIG-HEADERS.json').read_text());m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text())
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==r['pin']
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
for n,p in [('clang',cc),('mig',mig/'mig'),('migcom',mig/'migcom')]:assert h(p)==r['tools'][n]
out.mkdir(parents=True,exist_ok=False);records=[];results=[]
for i,v in enumerate(r['rows']):
 d=out/f'{i:02d}-{v["name"]}';d.mkdir();p=d/'input.defs'
 cmd=[str(cc)]+[t.replace('/workspace/research/m1/xnu',str(repo)) for t in v['preprocess']]
 q=S.run(cmd,cwd=d,capture_output=True,timeout=20);p.write_bytes(q.stdout);(d/'preprocess.stderr').write_bytes(q.stderr)
 assert q.returncode==0
 cmd2=[str(mig/'mig')]+v['mig']+[str(p)]
 q=S.run(cmd2,cwd=d,env=dict(os.environ,MIGCOM=str(mig/'migcom'),MIGCC=str(cc)),capture_output=True,timeout=20)
 (d/'mig.stderr').write_bytes(q.stderr);(d/'mig.stdout').write_bytes(q.stdout)
 f=d/v['name'];actual=h(f) if f.is_file() else None
 result=dict(name=v['name'],actual=actual,expected=v['sha256'],exit=q.returncode,preprocess_argv=cmd,mig_argv=cmd2,status='MATCH' if q.returncode==0 and actual==v['sha256'] else 'HOLD')
 results.append(result)
 if result['status']=='MATCH':
  for k in v['indices']:
   assert m['files'][k]['sha256']==actual
   records.append(dict(index=k,sha256=actual,generator='MIG122',outputs=[str(f)]))
 print(v['name'],result['status'],flush=True)
(out/'RESULT.json').write_text(json.dumps(results,indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
assert all(v['status']=='MATCH' for v in results)
