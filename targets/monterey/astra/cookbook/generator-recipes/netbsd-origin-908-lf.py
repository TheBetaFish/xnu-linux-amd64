from pathlib import Path as P
import json,hashlib,base64,subprocess as S,sys
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'netbsd-origin-908-lf-plan.json';assert h(p)=='58ed5ef5c499b43b5a795b854f17871e600f0cc029adaf30bed75f062c32ab10';v=json.loads(p.read_text())
out=root/'netbsd-origin-908-lf';out.mkdir()
for n,x in v['files'].items():
 f=P(n);assert not f.is_absolute() and '..' not in f.parts
 b=base64.b64decode(x['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==x['sha256']
 f=out/f;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b)
for n,x in v['patches'].items():
 assert n in ('nist_hash_drbg.c','nist_hash_drbg.h')
 a=out/'original'/n;b=out/n
 r=S.run(['patch','--batch','--forward','--fuzz=0','--output',str(b),str(a)],input=x['patch'].encode(),capture_output=True)
 (out/(n+'.patch.log')).write_bytes(r.stdout+r.stderr);assert r.returncode==0 and b'offset' not in r.stdout and h(b)==x['expected']
 assert a.read_bytes().split(b' */',1)[0]==b.read_bytes().split(b' */',1)[0]
r=dict(status='PASS_SCOPED_HISTORICAL_SOURCE',plan_sha256=h(p),files={**{n:x['sha256'] for n,x in v['files'].items()},**{n:x['expected'] for n,x in v['patches'].items()}},scope='Recorded NetBSD original hashes, exact historical adaptations, retained notice, existing project glue; no runtime or legal qualification.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'))
