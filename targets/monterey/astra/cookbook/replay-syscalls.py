from pathlib import Path as P
import hashlib,json,subprocess as S,sys
import argparse
ap=argparse.ArgumentParser()
ap.add_argument('--vanilla',type=P,required=True)
ap.add_argument('--output',type=P,required=True)
args=ap.parse_args()
repo=args.vanilla.resolve();out=args.output.resolve()
pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
sha=lambda b:hashlib.sha256(b).hexdigest()
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD']).decode().strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
out.mkdir(exist_ok=False);raw=out/'raw';raw.mkdir();final=out/'generated';final.mkdir()
gen=repo/'bsd/kern/makesyscalls.sh';src=repo/'bsd/kern/syscalls.master'
for p,h in [(gen,'aa301027eb55320a91235a696521e8937b8209de438330cfc6120be1fe3ec0e3'),(src,'b216ba0bd79748f5299c2c02b40c0fc6793a6ae3e9d3df02209ac604797be2c4')]:
 assert sha(p.read_bytes())==h and p.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':'+str(p.relative_to(repo))])
def run(a,n):
 p=S.run(a,cwd=raw,capture_output=True,timeout=60)
 (out/(n+'.command.json')).write_text(json.dumps(a)+'\n');(out/(n+'.stdout')).write_bytes(p.stdout);(out/(n+'.stderr')).write_bytes(p.stderr);(out/(n+'.exit')).write_text(str(p.returncode)+'\n')
 return p
p=run(['unifdef','-URC_ENABLE_XNU_PRODUCT_INFO_FILTER',str(src)],'filter')
assert p.returncode in (0,1)
master=raw/'bsd.syscalls.master';master.write_bytes(p.stdout);assert sha(p.stdout)=='b216ba0bd79748f5299c2c02b40c0fc6793a6ae3e9d3df02209ac604797be2c4'
expected={'audit_kevents.c':('audit','27433b6c5f14f3c4679af84506e9fce5a713f2e16b0c37dc8c80c734e9d7ca47'),'init_sysent.c':('table','8efe02781716cd707656921d4c9a3533f08ea5b376e4510de11e603c3bf26e30'),'syscalls.c':('names','8042250c1dafcf0031cbd65a5b669db79f232424e01a3508ce02e251264c4377'),'systrace_args.c':('systrace','4a57db77f98a6aad9b6a4ebda49910874de682bdae4f0c3225605af59bfdc933'),'syscall.h':('header','d2a2e51cf3fa5c1a95fdb953edf5b9dce26711aba54ea95e0e699bfd066ed707'),'sysproto.h':('proto','b9f08f7714a4091c63498a4b5d4ce2335c4549223641f04b8f5ec17fcc27c9a2')}
old=b' * created from /workspace/research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/bsd/bsd.syscalls.master\n'
new=b' * created from '+str(master).encode()+b'\n'
rows={}
for n,(mode,h) in expected.items():
 p=run([str(gen),str(master),mode],mode);assert p.returncode==0
 b=(raw/n).read_bytes();count=0 if n=="systrace_args.c" else 1;assert b.count(new)==count and old not in b
 c=b.replace(new,old);assert c.replace(old,new)==b
 (final/n).write_bytes(c);actual=sha(c);rows[n]={'mode':mode,'exit':p.returncode,'expected':h,'actual':actual,'status':'MATCH' if actual==h else 'HOLD','bytes':len(c),'provenance_comment_replacements':count}
r={'pin':pin,'generator_sha256':sha(gen.read_bytes()),'configured_master_sha256':sha(master.read_bytes()),'rows':rows,'status':'PASS' if all(x['status']=='MATCH' for x in rows.values()) else 'HOLD','scope':'Independent pinned build-time generation; exact historical bytes after one reversible provenance path comment mapping for five files and unmodified systrace output. Raw outputs preserved. No compilation, runtime, or license qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],sha((out/'RESULT.json').read_bytes()),[(k,v['status']) for k,v in rows.items()])
assert r['status']=='PASS'
export=out/'export';export.mkdir()
for name in ('syscall.h','sysproto.h'):
 b=(final/name).read_bytes()
 assert b.count(old)==1
 c=b.replace(old,b' * created from /bsd.syscalls.master\n')
 (export/name).write_bytes(c)
m=json.loads((P(__file__).resolve().parent/'BUILD-DEPENDENCIES.json').read_text())
records=[]
for i,v in enumerate(m['files']):
 n=P(v['path']).name
 if n not in expected:continue
 f=(export if '/obj/EXPORT_HDRS/' in v['path'] else final)/n
 actual=sha(f.read_bytes())
 assert actual==v['sha256'],(i,n,actual,v['sha256'])
 records.append(dict(index=i,sha256=actual,generator='makesyscalls.sh',outputs=[str(f)]))
assert len(records)==6
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
print('manifest records',len(records))
