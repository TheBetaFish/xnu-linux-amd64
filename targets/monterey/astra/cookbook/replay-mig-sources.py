#!/usr/bin/env python3
"""Regenerate historic MIG C/server variants; preserve raw timestamp comments."""
from pathlib import Path as P
import argparse,hashlib,json,os,re,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','config','compiler','mig-bin','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();repo=a.vanilla.resolve();cc=a.compiler.resolve();mig=a.mig_bin.resolve();cfg=a.config.resolve()/'osfmk';out=a.output.resolve()
o=P(__file__).resolve().parent;plans=o/'generator-recipes'
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text())
pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
assert h(cc)=='172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a'
assert h(mig/'mig')=='2a6d42d899054f51e49e34568c27912bfd9ff05dfb7e308a5f345d4da8737e0b'
assert h(mig/'migcom')=='cb47ed9304507530bff2896cc252a44049e071a6c63c829f0e4a4d36c1700d2a'
cr=json.loads((cfg.parent/'RESULT.json').read_text())
assert all(v['status']=='MATCH' for v in cr['rows'].values())
assert all(h(cfg/n)==v for n,v in cr['runs']['osfmk']['outputs'].items())
out.mkdir(parents=True,exist_ok=False);records={};results=[]
pat=rb'(?m)^ \* stub generated [A-Z][a-z]{2} [A-Z][a-z]{2} [ 0-9][0-9] [0-9]{2}:[0-9]{2}:[0-9]{2} [0-9]{4}$'
for stem,n,ph,ch in [
 ('mig-c',876,'27dde86d9b6f10a5443aba77bcfc110324343b162b277a8d1556a2c65af9ebfb','6f1d338751d22cd339c86d314db6c635580ee8542a30d152a4e256dc5398380b'),
 ('mig-c',882,'9269bc8295cd7f75e2cae65c6ceb908d493fbe48f0204d37eaeb11dbd0604994','2e2e906c7d0a33d99cefefdd9f1e401d557a20593d803de32426aba70d0a1ee1'),
 ('mig-kernel',903,'7000dfeab40d73db3dffc34ad650e99daab4cb21b96e95aedf792211dac6535d','cc400740bae7e4ddc7647c4c1b7bd9368aa860303afe0e210ee86510062a125a')]:
 p=plans/f'{stem}-source-{n}-plan.json';q=plans/f'{stem}-comment-{n}-plan.json'
 assert h(p)==ph and h(q)==ch
 j=json.loads(p.read_text());k=json.loads(q.read_text());assert j['pin']==pin and k['source_plan_sha256']==ph
 for v in j['rows']:
  d=out/f'{n}-{v["index"]}';d.mkdir();src=repo/v['definition'];assert src.resolve().is_relative_to(repo) and h(src)==v['definition_sha256']
  argv=[t.replace('/workspace/research/m1/xnu',str(repo)) for t in v['argv']]
  assert all(P(t[2:]).is_relative_to(repo) for t in argv if t.startswith('-I'))
  for opt in ('-user','-server','-header','-sheader'):
   z=argv[argv.index(opt)+1];assert z=='/dev/null' or P(z).name==z and z in v['outputs']
  cmd=[str(mig/'mig'),'-I'+str(cfg),*argv,str(src)]
  proc=S.run(cmd,cwd=d,env=dict(os.environ,MIGCC=str(cc),MIGCOM=str(mig/'migcom')),capture_output=True,timeout=20)
  (d/'stderr').write_bytes(proc.stderr);(d/'stdout').write_bytes(proc.stdout);(d/'command.json').write_text(json.dumps(cmd))
  row=dict(index=v['index'],name=v['name'],exit=proc.returncode,status='HOLD')
  if proc.returncode==0:
   f=d/v['name'];raw=f.read_bytes();comment=k['rows'][str(v['index'])]['comment'].encode()
   found=re.findall(pat,raw);assert len(found)==1 and re.fullmatch(pat,comment)
   final=raw.replace(found[0],comment,1);assert final.replace(comment,found[0],1)==raw
   fd=d/'final';fd.mkdir();target=fd/f.name;target.write_bytes(final)
   row.update(raw_sha256=h(f),actual=h(target),expected=v['expected'])
   if h(target)==v['expected'] and ('expected_header' not in v or h(d/v['outputs'][1])==v['expected_header']):
    row['status']='MATCH'
    for f in [target]+[d/z for z in v['outputs'] if z!=v['name'] and (d/z).is_file()]:
     digest=h(f)
     for i,x in enumerate(m['files']):
      if x['sha256']==digest and P(x['path']).name==f.name:
       records.setdefault(i,dict(index=i,sha256=digest,generator='MIG122 C/server',outputs=[]))['outputs'].append(str(f))
  results.append(row);print(n,v['name'],row['status'],flush=True)
(out/'RESULT.json').write_text(json.dumps(results,indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(list(records.values()),indent=2)+'\n')
print('manifest records',len(records))
assert all(x['status']=='MATCH' for x in results)
