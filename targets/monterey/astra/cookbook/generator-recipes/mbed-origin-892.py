from pathlib import Path as P
import json,hashlib,gzip,base64,sys,subprocess as S
root=P(sys.argv[1]);host=sys.argv[2];d=root/'mbed-transfer-892';h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def unpack(name,n,digest):
 fs=sorted(d.glob(name+'-*.b64'));assert len(fs)==n
 b=gzip.decompress(base64.b64decode(b''.join(f.read_bytes() for f in fs),validate=True));assert hashlib.sha256(b).hexdigest()==digest;return b
p=root/'mbed-stage-892-plan.json';b=unpack('plan',1,'29c94af3f80136660b2feeb56c55e40617105a107c94976d269e885995c88b8d')
if p.exists():assert p.read_bytes()==b
else:p.open('xb').write(b)
plan=json.loads(b);pack=json.loads(unpack('source',16,plan['source_pack_sha256']));assert pack['pin']==plan['source_pin']=='068ff080b369adfac81509f9b57b2afabaf82dc5' and len(pack['files'])==42
out=root/'mbed-origin-892';out.mkdir();rows={}
for rel,v in sorted(pack['files'].items()):
 key=P(rel);assert not key.is_absolute() and '..' not in key.parts
 b=base64.b64decode(v['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==v['sha256'] and hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==v['git_blob']
 if host=='primary':
  repo=P('/workspace/research/m1.5/full-kernel-build-2026-11-25/crypto-provider-survey-01/mbedtls');assert b==S.check_output(['git','-C',str(repo),'show',pack['pin']+':'+rel])
 f=out/'source'/key;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b);rows[rel]={k:v[k] for k in ('sha256','git_blob')}
c=pack['config'];b=base64.b64decode(c['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==c['sha256']=='ddf22480a5c889a4b85ca3d49d49e044998a3ea8372732f4992fb367a5fcf2a7';(out/'config.h').open('xb').write(b)
cc=P('/workspace/research/toolchain/install-llvm-x86_64/bin/clang') if host=='primary' else root/'secondary-clang24-418/install/bin/clang';assert h(cc)==('172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a' if host=='primary' else '044f5f140406da6b6127b6a7d1a6799a6f38177000a0cc3a6d689bd25bfe898b')
resource=P(S.check_output([str(cc),'-print-resource-dir'],text=True).strip())/'include';res={}
for x in plan['paths']:
 if x['kind']=='clang_resource':assert h(resource/x['reference'])==x['sha256'];res[x['reference']]=x['sha256']
assert len(res)==18 and rows['LICENSE']['sha256']=='9b405ef4c89342f5eae1dd828882f931747f71001cfba7d114801039b52ad09b'
v=dict(status='PASS_SCOPED_SOURCE_PROVENANCE',pin=pack['pin'],plan_sha256=h(p),pack_sha256=plan['source_pack_sha256'],files=rows,config_sha256=c['sha256'],resource_headers=res,scope='Diya pinned original Git blobs exported once; independent SHA256/blob and local qualified Clang resource checks on both hosts. Historical diagnostic config only; no crypto security, runtime or distribution claim.')
(out/'RESULT.json').write_text(json.dumps(v,sort_keys=True,indent=2)+'\n');print(v['status'],h(out/'RESULT.json'),len(rows),len(res))
