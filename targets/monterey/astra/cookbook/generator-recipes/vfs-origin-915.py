from pathlib import Path as P
import json,hashlib,subprocess as S,sys
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'vfs-origin-915-plan.json';assert h(p)=='43c58dd94c8985ea8101faf8a9d208748770005293ec16c9d4185e30edeb08b6';v=json.loads(p.read_text())
repo=P('/workspace/research/m1/xnu');assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==v['pin']
b=S.check_output(['git','-C',str(repo),'show',v['pin']+':'+v['source']]);assert hashlib.sha256(b).hexdigest()==v['original_sha256'] and b==(repo/v['source']).read_bytes()
out=root/'vfs-origin-915';out.mkdir();a=out/'original.c';a.write_bytes(b);f=out/'reconstructed.c'
patch=v['patch'].encode();assert hashlib.sha256(patch).hexdigest()==v['patch_sha256']
r=S.run(['patch','--batch','--forward','--fuzz=0','--output',str(f),str(a)],input=patch,capture_output=True);(out/'patch.log').write_bytes(r.stdout+r.stderr)
assert r.returncode==0 and b'offset' not in r.stdout and h(f)==v['expected']
res=dict(status='PASS_SCOPED_SOURCE_IDENTITY',plan_sha256=h(p),actual=h(f),expected=v['expected'],scope='Exact historical standalone VFS diagnostic reconstruction; no runtime or production VFS qualification.')
(out/'RESULT.json').write_text(json.dumps(res,sort_keys=True,indent=2)+'\n');print(res['status'],h(out/'RESULT.json'))
