#!/usr/bin/env python3
from pathlib import Path as P
import argparse,hashlib,json,os,shutil,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('headers','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();base=a.headers.resolve();out=a.output.resolve();o=P(__file__).resolve().parent;d=o/'generator-recipes/iig-implementation'
for n,w in [('corrected','72be5dbfa8bcc0d600b58c8f185861f663ed59d64ed69b7acd91196aea1da040'),('intermediate','5d7209568ba171175b6f65188754233b5a606b140760e652895d44cfb6204c1c'),('final','66779a1a2e423dd4423be0f02234b769c02c7eb36c92c169a668d4fefa7b2d9b')]:assert h(d/(n+'.json'))==w
c=json.loads((d/'corrected.json').read_text());mid={v['name']:v for v in json.loads((d/'intermediate.json').read_text())['rows']};final=json.loads((d/'final.json').read_text())['rows'];m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text())
out.mkdir(parents=True,exist_ok=False);tool=out/'tool';tool.mkdir()
def apply(src,patch,dst,expected,patch_hash):
 assert h(patch)==patch_hash
 p=S.run(['patch','--batch','--forward','--fuzz=0','-o',str(dst),str(src),str(patch)],capture_output=True,timeout=20)
 (dst.parent/(dst.name+'.patch.stdout')).write_bytes(p.stdout);(dst.parent/(dst.name+'.patch.stderr')).write_bytes(p.stderr)
 assert p.returncode==0 and h(dst)==expected,(str(dst),p.stdout,p.stderr)
 # Verify reverse application too.
 rev=dst.parent/(dst.name+'.reverse')
 p=S.run(['patch','--batch','--reverse','--fuzz=0','-o',str(rev),str(dst),str(patch)],capture_output=True,timeout=20)
 assert p.returncode==0 and h(rev)==h(src)
src=base/'tool/iig.cpp';assert h(src)==c['source_sha256']
apply(src,d/'corrected-tool.patch',tool/'iig.cpp',c['corrected_source_sha256'],c['patch_sha256'])
cmd=json.loads((base/'tool/build.command.json').read_text());cmd=[str(tool/'iig.cpp') if t==str(src) else str(tool/'iig') if t==str(base/'tool/iig') else t for t in cmd]
assert str(tool/'iig.cpp') in cmd and str(tool/'iig') in cmd
libarg=next(t[2:] for t in cmd if t.startswith('-L'));dep=P(libarg).parent.parent/'x86_64-linux-gnu';back=next(t.split(',',2)[2] for t in cmd if t.startswith('-Wl,-rpath-link,'))
env=dict(os.environ,LD_LIBRARY_PATH=str(dep)+':'+back)
p=S.run(cmd,cwd=tool,env=env,capture_output=True,timeout=40);(tool/'build.stderr').write_bytes(p.stderr);(tool/'build.stdout').write_bytes(p.stdout);assert p.returncode==0
(tool/'build.command.json').write_text(json.dumps(cmd))
variants={}
for v in c['units']:
 n=v['name'];f=base/'generated'/v['file'];assert h(f)==v['pre_variant_sha256']
 q=out/'corrected'/n;q.mkdir(parents=True)
 argv=json.loads((base/(n+'.command.json')).read_text())
 argv[0]=str(tool/'iig');argv[argv.index('--header')+1]=str(q/(n+'.h'));argv[argv.index('--impl')+1]=str(q/v['file'])
 p=S.run(argv,cwd=q,env=env,capture_output=True,timeout=25);(q/'stderr').write_bytes(p.stderr);(q/'stdout').write_bytes(p.stdout)
 f=q/v['file'];assert p.returncode==0 and h(f)==v['post_variant_sha256'] and h(q/(n+'.h'))==h(base/'generated'/(n+'.h'))
 variants[n]=f;print(n,'corrected raw MATCH',flush=True)
records=[];rows=[]
for v in final:
 n=v['name'];f=variants.get(n,base/'generated'/(n+'.iig.cpp'));assert h(f)==v['raw_sha256']
 q=out/'adapted'/n;q.mkdir(parents=True)
 if v['transition_kind']=='VIA_VERIFIED_ARCHIVAL_INTERMEDIATE':
  z=mid[n];assert z['raw_sha256']==h(f) and z['intermediate_sha256']==v['base_sha256']
  dest=q/'intermediate.cpp';apply(f,d/(n+'.intermediate.patch'),dest,z['intermediate_sha256'],z['diff_sha256']);f=dest
 assert h(f)==v['base_sha256']
 dest=q/(n+'.iig.cpp');apply(f,d/(n+'.final.patch'),dest,v['final_source_sha256'],v['diff_sha256'])
 ids=[i for i,x in enumerate(m['files']) if x['path']==v['historical_source_path'] and x['sha256']==h(dest)]
 assert len(ids)==1
 records.append(dict(index=ids[0],sha256=h(dest),generator='IIG historical implementation adaptation replay',outputs=[str(dest)]))
 rows.append(dict(name=n,index=ids[0],sha256=h(dest),status='MATCH',semantic_status=v['semantic_status'],raw_sha256=v['raw_sha256'],base_sha256=v['base_sha256']))
 print(n,'final MATCH',flush=True)
assert len(records)==17
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS_SCOPED_EXACT_SOURCE_REPLAY',rows=rows,corrected_tool_sha256=h(tool/'iig'),scope='Exact historical patch replay; no semantic/ABI/boot or license admission.'),indent=2)+'\n')
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
