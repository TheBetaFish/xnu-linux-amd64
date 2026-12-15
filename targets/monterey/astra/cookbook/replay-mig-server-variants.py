from pathlib import Path as P
import json,hashlib,argparse,os,subprocess as S
h=lambda p:hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','config','compiler','mig-bin','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();repo=a.vanilla.resolve();cfg=a.config.resolve()/'osfmk';cc=a.compiler.resolve();mig=a.mig_bin.resolve();out=a.output.resolve();o=P(__file__).resolve().parent
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()=='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
assert h(cc)=='172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a'
assert h(mig/'mig')=='2a6d42d899054f51e49e34568c27912bfd9ff05dfb7e308a5f345d4da8737e0b'
assert h(mig/'migcom')=='cb47ed9304507530bff2896cc252a44049e071a6c63c829f0e4a4d36c1700d2a'
r=json.loads((cfg.parent/'RESULT.json').read_text());assert all(h(cfg/n)==v for n,v in r['runs']['osfmk']['outputs'].items())
out.mkdir(parents=True,exist_ok=False);records=[];results=[]
for v in json.loads((o/'GENERATOR-RECIPE-MIG-SERVER-VARIANTS.json').read_text()):
 d=out/v['name'];d.mkdir()
 cmd=[str(mig/'mig')]+[t.replace('/workspace/research/m1/xnu',str(repo)).replace('@FRESH_CONFIG@',str(cfg)) for t in v['argv']]
 p=S.run(cmd,cwd=d,env=dict(os.environ,MIGCC=str(cc),MIGCOM=str(mig/'migcom')),capture_output=True,timeout=20)
 (d/'stderr').write_bytes(p.stderr);(d/'stdout').write_bytes(p.stdout)
 f=d/v['name'];actual=h(f) if f.is_file() else None
 result=dict(name=v['name'],exit=p.returncode,actual=actual,expected=v['expected'],argv=cmd,status='MATCH' if p.returncode==0 and actual==v['expected'] else 'HOLD')
 results.append(result);print(v['name'],result['status'],flush=True)
 if result['status']=='MATCH':
  records.extend(dict(index=i,sha256=actual,generator='MIG122 direct',outputs=[str(f)]) for i in v['indices'])
(out/'RESULT.json').write_text(json.dumps(results,indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
assert all(x['status']=='MATCH' for x in results)
