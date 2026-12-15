from pathlib import Path as P
import json,hashlib,gzip,base64,sys,subprocess as S
root=P(sys.argv[1]);host=sys.argv[2];d=root/'bearssl-transfer-894';h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def unpack(name,n,digest):
 fs=sorted(d.glob(name+'-*.b64'));assert len(fs)==n
 b=gzip.decompress(base64.b64decode(b''.join(f.read_bytes() for f in fs),validate=True));assert hashlib.sha256(b).hexdigest()==digest;return b
p=root/'bearssl-stage-894-plan.json';b=unpack('plan',1,'56f81317e74fa2a6a837d3598e6572beeb757a76552ecbee776821519c845e7b')
if p.exists():assert p.read_bytes()==b
else:p.open('xb').write(b)
plan=json.loads(b);pack=json.loads(unpack('source',15,plan['source_pack_sha256']));assert pack['pin']==plan['source_pin']=='8ef7680081c61b486622f2d983c0d3d21e83caad' and len(pack['files'])==44
out=root/'bearssl-origin-894';out.mkdir();rows={}
for rel,v in sorted(pack['files'].items()):
 key=P(rel);assert not key.is_absolute() and '..' not in key.parts
 b=base64.b64decode(v['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==v['sha256'] and hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==v['git_blob']
 if host=='primary':
  repo=P('/workspace/research/m1.5/full-kernel-build-2026-11-25/open-prng-provider-01/source');assert b==S.check_output(['git','-C',str(repo),'show',pack['pin']+':'+rel])
 f=out/'source'/key;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b);rows[rel]={k:v[k] for k in ('sha256','git_blob')}
cc=P('/workspace/research/toolchain/install-llvm-x86_64/bin/clang') if host=='primary' else root/'secondary-clang24-418/install/bin/clang';assert h(cc)==('172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a' if host=='primary' else '044f5f140406da6b6127b6a7d1a6799a6f38177000a0cc3a6d689bd25bfe898b')
resource=P(S.check_output([str(cc),'-print-resource-dir'],text=True).strip())/'include';res={}
proof=root/'mbed-origin-892/RESULT.json';assert h(proof)==plan['resource_origin_sha256'];prev=json.loads(proof.read_text())
for x in plan['paths']:
 if x['kind']=='clang_resource':assert h(resource/x['reference'])==x['sha256']==prev['resource_headers'][x['reference']];res[x['reference']]=x['sha256']
assert len(res)==11 and rows['LICENSE.txt']['sha256']=='771bf18c8633ea69ec9b07d2e604c4b99b7bef41b0f5ce6385d24df4448f61ca'
v=dict(status='PASS_SCOPED_SOURCE_PROVENANCE',pin=pack['pin'],plan_sha256=h(p),pack_sha256=plan['source_pack_sha256'],files=rows,resource_headers=res,scope='Diya pinned original Git blobs exported once; independent SHA256/blob and local qualified Clang resource checks on both hosts. No crypto security, runtime or distribution claim.')
(out/'RESULT.json').write_text(json.dumps(v,sort_keys=True,indent=2)+'\n');print(v['status'],h(out/'RESULT.json'),len(rows),len(res))
