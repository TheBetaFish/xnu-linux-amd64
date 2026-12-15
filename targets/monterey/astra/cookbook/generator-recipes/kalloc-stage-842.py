from pathlib import Path as P
import json,hashlib,subprocess as S,os,sys,shlex,shutil
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'kalloc-stage-842';out.mkdir();stage=out/'tree';stage.mkdir()
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
plan=root/'kalloc-stage-842-plan.json';assert h(plan)=='85f380569fd25f2a0e721d982a1de04c4df2f30017f6421c0f0951aa72455340'
p=json.loads(plan.read_text());repo=P('/workspace/research/m1/xnu');pin=p['pin']
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD']).decode().strip()==pin and not S.check_output(['git','-C',str(repo),'status','--porcelain'])
src=repo/'osfmk/kern/kalloc.h';assert h(src)==p['source_sha256'] and src.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':osfmk/kern/kalloc.h'])
patch=out/'historical.patch';patch.write_text(p['patch']);assert h(patch)==p['patch_sha256']
overlay=out/'overlay/kern/kalloc.h';overlay.parent.mkdir(parents=True)
a=['patch','--batch','--forward','--fuzz=0','-o',str(overlay),str(src),str(patch)]
q=S.run(a,capture_output=True);(out/'patch.command.json').write_text(json.dumps(a)+'\n');(out/'patch.stdout').write_bytes(q.stdout);(out/'patch.stderr').write_bytes(q.stderr);assert q.returncode==0 and h(overlay)=='5500d85ad1f36091161b28435f44e97cd8d5ebcd5d4fecf412bd4ae3861bbd33'
b=src.read_bytes();c=overlay.read_bytes();start=b.index(b'#define KALLOC_TYPE_IS_COMPATIBLE_PTR(');end=b.index(b'#define KALLOC_TYPE_ASSERT_COMPATIBLE_POINTER(',start)
assert c.startswith(b[:start]) and c.endswith(b[end:]) and c[c.index(b'#else\n#define KALLOC_TYPE_IS_COMPATIBLE_PTR(',start)+len(b'#else\n'):c.index(b'#endif\n\n#define KALLOC_TYPE_ASSERT_COMPATIBLE_POINTER(',start)]==b[start:end]
for y in p['rows']:
 key=P(y['path']);ref=P(y['ref']);assert not key.is_absolute() and '..' not in key.parts and not ref.is_absolute() and '..' not in ref.parts
 if y['kind']=='pinned':
  f=repo/ref;assert f.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':'+str(ref)])
 elif y['kind']=='overlay':f=overlay
 else:
  assert y['kind']=='generated' and ref.parts[0] in ('libkern-config-811','osfmk-config-793','source-stage-810')
  f=root/ref;g=json.loads((root/ref.parts[0]/'RESULT.json').read_text());assert g['status']=='PASS'
  if ref.parts[0]=='source-stage-810':assert any(v['origin']=='fresh_config' and v['sha256']==y['sha256'] and P(k).name==ref.name for k,v in g['paths'].items())
  else:assert any(v.get('status')=='MATCH' and v.get('actual',v.get('generated',v.get('sha256')))==y['sha256'] and P(k).name==ref.name for k,v in g['rows'].items())
 assert h(f)==y['sha256'],str(f)
 d=stage/key;d.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(f,d)
for group in p['aliases']:
 for k in group[1:]:
  f=stage/k;g=stage/group[0];assert h(f)==h(g);f.unlink();f.hardlink_to(g)
rows={};expected=[x['path'] for x in p['rows']]
for n,v in p['fixtures'].items():
 d=out/n;d.mkdir();f=d/'fixture.cpp';f.write_text(v['code']);assert h(f)==v['sha256']
 a=p['argv'].copy();a[0]=str(P('/workspace/research/toolchain/install-llvm-x86_64/bin/clang++') if host=='primary' else root/'secondary-clang24-418/install/bin/clang++')
 a[a.index('-o')+1]=str(d/'fixture.o');a[a.index('-MF')+1]=str(d/'fixture.d');a[-1]=str(f)
 for i,x in enumerate(a):
  if x.startswith('-I/workspace/'):
   a[i]='-I'+str(stage)+x[len('-I/workspace'):];P(a[i][2:]).mkdir(parents=True,exist_ok=True)
 a.insert(1,'-ffile-prefix-map='+str(stage)+'=/workspace');cwd=stage/p['cwd']
 (d/'command.json').write_text(json.dumps(a)+'\n');q=S.run(a,cwd=cwd,capture_output=True,timeout=60);(d/'stdout').write_bytes(q.stdout);(d/'stderr').write_bytes(q.stderr)
 errs=[x for x in q.stderr.decode(errors='replace').splitlines() if 'error:' in x];obj=(d/'fixture.o').exists();order=[]
 if q.returncode==0:
  raw=(d/'fixture.d').read_text().replace('\\\n',' ').splitlines()[0].split(':',1)[1]
  got=[P(os.path.normpath(str(cwd/x))) for x in shlex.split(raw)];assert got[0]==f;order=[str(x.relative_to(stage)) for x in got[1:]]
 reject=len(errs)==1 and 'static assertion failed' in errs[0] and 'Pointer type is not compatible with specified type' in errs[0]
 match=(q.returncode==0 and obj and not errs and order==expected) if v['expected_compile'] else (q.returncode!=0 and not obj and reject)
 rows[n]={'status':'PASS' if match else 'HOLD','exit':q.returncode,'object_exists':obj,'dependency_order_equal':order==expected if v['expected_compile'] else None,'expected_rejection':reject}
 print(n,rows[n])
 if not match:print('errors',errs[:4],'dependencies',len(order),len(expected))
for y in p['rows']:assert h(stage/y['path'])==y['sha256']
r=dict(status='PASS' if all(v['status']=='PASS' for v in rows.values()) else 'HOLD',plan_sha256=h(plan),overlay_sha256=h(overlay),dependency_paths=len(expected),original_c_branch_identical=True,assertion_and_remaining_header_identical=True,tests=rows,scope='Independent pinned and previously qualified dependency staging and historical header reconstruction; compile-only positive and negative fixtures. No kernel object admission, runtime or complete clean-source qualification.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'))
