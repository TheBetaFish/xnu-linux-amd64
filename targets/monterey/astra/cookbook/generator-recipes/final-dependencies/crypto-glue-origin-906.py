from pathlib import Path as P
import json,hashlib,base64,subprocess as S,sys,shutil
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'crypto-glue-origin-906-plan.json';assert h(p)=='af79c5e06dcc19334521257adc63d67ede6a9e0fbb0f6b23c80222b88ea94a17';v=json.loads(p.read_text())
assert h(root/'mbed-glue-origin-893/RESULT.json')==v['prior_sha256']
out=root/'crypto-glue-origin-906';out.mkdir()
helper=out/'mbed-crypto-primitives-01';helper.mkdir()
f=root/'mbed-glue-origin-893/gen-vectors.py';assert h(f)==v['helper_sha256'];shutil.copyfile(f,helper/'gen-vectors.py')
for n,x in v['files'].items():
 f=P(n);assert not f.is_absolute() and '..' not in f.parts
 b=base64.b64decode(x['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==x['sha256']
 f=out/f;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b)
for n,d in v['vectors'].items():
 f=out/n;r=S.run([sys.executable,'gen-vectors.py'],cwd=f.parent,capture_output=True,timeout=20)
 (f.parent/'generator.stdout').write_bytes(r.stdout);(f.parent/'generator.stderr').write_bytes(r.stderr)
 assert r.returncode==0 and h(f)==d
r=dict(status='PASS_SCOPED_DIAGNOSTIC_SOURCE',plan_sha256=h(p),files={**{n:x['sha256'] for n,x in v['files'].items()},**v['vectors']},scope='Historical project diagnostic source transfer and independent public fixed fixture regeneration; no runtime or registration.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'))
