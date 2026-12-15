from pathlib import Path as P
import hashlib,json,sys,gzip,base64,subprocess as S
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'mbed-glue-893-plan.json';b=gzip.decompress(base64.b64decode(P(str(p)+'.b64').read_bytes(),validate=True));assert hashlib.sha256(b).hexdigest()=='74e10c719954e0d1394045f5eced4e9d46ff87182a2c8ae62c56201b124dbf6d'
if p.exists():assert p.read_bytes()==b
else:p.open('xb').write(b)
v=json.loads(b);assert h(root/'mbed-origin-892/RESULT.json')==v['previous_origin_sha256']
out=root/'mbed-glue-origin-893';out.mkdir()
for n,x in v['glue_sources'].items():
 assert n in ('guest-test.c','digest-abi-01/digest.c','gen-vectors.py','digest-abi-01/gen-vectors.py')
 b=base64.b64decode(x['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==x['sha256'];f=out/n;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b)
for n in ('gen-vectors.py','digest-abi-01/gen-vectors.py'):
 f=out/n;assert h(f)==v['glue_sources'][n]['sha256'];r=S.run([sys.executable,str(f)],cwd=f.parent,capture_output=True,timeout=30)
 (f.parent/'generator.stdout').write_bytes(r.stdout);(f.parent/'generator.stderr').write_bytes(r.stderr);assert r.returncode==0
for n,d in v['vector_hashes'].items():assert h(out/n)==d
r=dict(status='PASS_SCOPED_DIAGNOSTIC_SOURCE',plan_sha256=h(p),previous_origin_sha256=v['previous_origin_sha256'],files={**{n:x['sha256'] for n,x in v['glue_sources'].items()},**v['vector_hashes']},scope='Historical project diagnostic source transfer, independently regenerated public test vectors, no execution of kernel objects or crypto registration.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'))
