from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys,shutil
import argparse
ap=argparse.ArgumentParser(description='Reproduce original genassym and sed pipeline from regenerated config.')
for name in ('vanilla','config','compiler','output'):
 ap.add_argument('--'+name,type=P,required=True)
args=ap.parse_args()
out=args.output.resolve();out.mkdir(parents=True,exist_ok=False);stage=out/'tree';stage.mkdir()
cookbook=P(__file__).resolve().parent
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
plan=cookbook/'generator-recipes/generator-820-plan.json';assert h(plan)=='01edf283bc43fd4fc998f14f1db29126695a50b92e3dae35f59aaacbdf3b80e2'
v=json.loads(plan.read_text());repo=args.vanilla.resolve()
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==v['pin']
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
cfg=args.config.resolve()/'osfmk';rows={}
for key,digest,kind,ref in v['dependencies']:
 p=P(key);assert not p.is_absolute() and '..' not in p.parts
 if kind=='config':assert P(ref).name==ref;src=cfg/ref
 else:assert kind=='pinned' and not P(ref).is_absolute() and '..' not in P(ref).parts;src=repo/ref
 assert h(src)==digest
 dest=stage/p;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest);assert h(dest)==digest
 rows[key]=digest
for group in v['aliases']:
 for key in group[1:]:
  p=stage/key;q=stage/group[0];assert h(p)==h(q);p.unlink();p.hardlink_to(q)
cwd=stage/v['cwd'];cwd.mkdir(parents=True,exist_ok=True)
a=v['argv'].copy();a[0]=str(args.compiler.resolve());assert h(P(a[0]))=='172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a'
assert '-S' in a and a[a.index('-o')+1]=='genassym.o'
for i,x in enumerate(a):
 if x.startswith('-I/workspace/'):
  p=stage/P(x[2:]).relative_to('/workspace');p.mkdir(parents=True,exist_ok=True);a[i]='-I'+str(p)
 elif x.startswith('/workspace/research/m1/xnu/'):a[i]=str(stage/P(x).relative_to('/workspace'))
a.insert(1,'-ffile-prefix-map='+str(stage)+'=/workspace')
(out/'compile.command').write_text(shlex.join(a)+'\n')
p=S.run(a,cwd=cwd,capture_output=True);(out/'compile.stdout').write_bytes(p.stdout);(out/'compile.stderr').write_bytes(p.stderr)
order=[];actual=None;sed_rc=None
if p.returncode==0:
 raw=(cwd/'genassym.d').read_text().replace('\\\n',' ').splitlines()[0].split(':',1)[1]
 for f in shlex.split(raw):
  q=P(os.path.normpath(str(cwd/f)));key=str(q.relative_to(stage));assert h(q)==rows[key];order.append(key)
 assert v['sed'][0]=='sed' and v['sed'][-1]=='genassym.o'
 q=S.run(v['sed'],cwd=cwd,capture_output=True);sed_rc=q.returncode;(out/'sed.stderr').write_bytes(q.stderr)
 (out/'assym.s').write_bytes(q.stdout);actual=h(out/'assym.s')
for key,digest in rows.items():assert h(stage/key)==digest
expected_order=[x[0] for x in v['dependencies']]
r={'status':'PASS' if p.returncode==0 and sed_rc==0 and actual==v['expected'] and order==expected_order else 'HOLD','plan_sha256':h(plan),'expected':v['expected'],'actual':actual,'compile_exit':p.returncode,'generator_exit':sed_rc,'dependency_paths':len(rows),'dependency_order_equal':order==expected_order,'scope':'Original pinned build-time assembly declaration generator; exact historical generated file and independently staged ordered dependencies only. No execution of kernel code or runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'))
