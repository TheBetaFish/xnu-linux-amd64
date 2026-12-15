#!/usr/bin/env python3
"""Recover exact provider and resource headers directly from pinned Git objects."""
from pathlib import Path as P
import argparse,json,hashlib,subprocess as S
def h(b):return hashlib.sha256(b).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','bearssl','mbed','dispatch','hfs','llvm','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();o=P(__file__).resolve().parent;out=a.output.resolve()
pins={'vanilla':'27b03b360a988dfd3dfdf34262bb0042026747cc','bearssl':'8ef7680081c61b486622f2d983c0d3d21e83caad','mbed':'068ff080b369adfac81509f9b57b2afabaf82dc5','dispatch':'55c3a68e9ec47f1c1d5bb9909404ce5f0351edef','hfs':'f88a0764a6e0f7c7907c69c90174cde7fc26149b','llvm':'58c46bae21181fb4240cf964461bea738d96d50e'}
for k,p in pins.items():assert S.check_output(['git','-C',str(getattr(a,k)),'rev-parse','HEAD'],text=True).strip()==p
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());r=json.loads((o/'DEPENDENCY-RECONSTRUCTION-MAP.json').read_text())
j=json.loads((o/'generator-recipes/pthread-provider-inputs-983-plan.json').read_text())
out.mkdir(parents=True,exist_ok=False);records=[];rows=[]
for x in r['records']:
 if x['kind']!='retained_bytes_pending_origin':continue
 i=x['index'];v=m['files'][i];origin=v['origin'];ref=v['reference'];mode='copy'
 if origin in ('header_xnu','header_extra','header_encoding'):k='vanilla';rel=ref;mode='unifdef'
 elif origin=='bearssl_original':k='bearssl';rel=ref.split('/source/',1)[1]
 elif origin=='mbed_original':k='mbed';rel=ref.split('/source/',1)[1]
 elif origin in ('dispatch_original','libdispatch'):k='dispatch';rel=ref.split('/source/',1)[1]
 elif origin in ('clang_resource','stdbool_resource'):k='llvm';rel='clang/lib/Headers/'+ref
 elif origin=='hfs':k='hfs';rel=ref
 elif i==7528:k='hfs';rel='hfs_encodings/hfs_encodings.h'
 else:continue
 assert not P(rel).is_absolute() and '..' not in P(rel).parts
 data=S.check_output(['git','-C',str(getattr(a,k)),'show',pins[k]+':'+rel]);source_sha=h(data)
 if mode=='unifdef':
  q=S.run(['unifdef',*j['flags']],input=data,capture_output=True,timeout=10);assert q.returncode in (0,1);data=q.stdout
 assert h(data)==v['sha256'],(i,rel,h(data),v['sha256'])
 f=out/str(i)/P(v['path']).name;f.parent.mkdir(parents=True);f.write_bytes(data)
 records.append(dict(index=i,sha256=h(data),generator='pinned provider/resource '+mode,outputs=[str(f)]))
 rows.append(dict(index=i,repo=k,pin=pins[k],source=rel,source_sha256=source_sha,mode=mode,status='MATCH'))
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS',rows=rows),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print(len(records),'exact pinned/provider records')
