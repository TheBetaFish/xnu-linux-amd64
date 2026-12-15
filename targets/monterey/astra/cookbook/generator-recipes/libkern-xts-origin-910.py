from pathlib import Path as P
import json,hashlib,subprocess as S,sys
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'libkern-xts-origin-910-plan.json';assert h(p)=='96c258e8088d2c5bbdfe2f669b37caafabdd719d2f3d6344f46665cd7325e61e';v=json.loads(p.read_text())
repo=P('/workspace/research/m1/xnu');assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==v['pin']
b=S.check_output(['git','-C',str(repo),'show',v['pin']+':'+v['source']]);assert hashlib.sha256(b).hexdigest()==v['original_sha256'] and b==(repo/v['source']).read_bytes()
out=root/'libkern-xts-origin-910';out.mkdir();a=out/'original.c';a.write_bytes(b);f=out/'reconstructed.c'
patch=v['patch'].encode();assert hashlib.sha256(patch).hexdigest()==v['patch_sha256']
r=S.run(['patch','--batch','--forward','--fuzz=0','--output',str(f),str(a)],input=patch,capture_output=True);(out/'patch.log').write_bytes(r.stdout+r.stderr)
assert r.returncode==0 and b'offset' not in r.stdout and h(f)==v['expected']
res=dict(status='PASS_SCOPED_SOURCE_IDENTITY',plan_sha256=h(p),actual=h(f),expected=v['expected'],scope='Exact historical XTS wrapper reconstruction; no native execution or production crypto qualification.')
(out/'RESULT.json').write_text(json.dumps(res,sort_keys=True,indent=2)+'\n');print(res['status'],h(out/'RESULT.json'))
