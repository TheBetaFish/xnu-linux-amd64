from pathlib import Path as P
import hashlib,json,subprocess as S,os,shlex,sys
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'mig-kernel-source-903';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin and not S.check_output(['git','-C',str(repo),'status','--porcelain'])
p=root/'mig-kernel-source-903-plan.json';assert h(p)=='7000dfeab40d73db3dffc34ad650e99daab4cb21b96e95aedf792211dac6535d'
plan=json.loads(p.read_text());assert plan['pin']==pin and len(plan['rows'])==5
m=P('/workspace/research/m1.5/mig-122') if host=='primary' else root/'secondary-mig-410'
cc=P('/workspace/research/toolchain/install-llvm-x86_64/bin/clang') if host=='primary' else root/'secondary-clang24-418/install/bin/clang'
rows={}
for v in plan['rows']:
 name=v['name'];d=out/str(v['index']);d.mkdir()
 definition=repo/v['definition'];assert definition.is_relative_to(repo) and definition.suffix=='.defs' and h(definition)==v['definition_sha256']
 assert definition.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':'+v['definition']])
 assert all(P(x[2:]).is_relative_to(repo) for x in v['argv'] if x.startswith('-I'))
 for opt in ('-user','-server','-header','-sheader'):
  z=v['argv'][v['argv'].index(opt)+1];assert z=='/dev/null' or (P(z).name==z and z in v['outputs'])
 a=[str(m/'prefix/bin/mig'),'-I'+str(root/'osfmk-config-793/osfmk'),*v['argv'],str(definition)]
 (d/'command.txt').write_text(shlex.join(a)+'\n')
 proc=S.run(a,cwd=d,env=dict(os.environ,MIGCC=str(cc),MIGCOM=str(m/'prefix/bin/migcom')),capture_output=True,timeout=60)
 (d/'stdout').write_bytes(proc.stdout);(d/'stderr').write_bytes(proc.stderr)
 f=d/name;actual=h(f) if f.is_file() else None
 rows[str(v['index'])]=dict(name=name,status='MATCH' if proc.returncode==0 and actual==v['expected'] and (d/v['outputs'][1]).is_file() and h(d/v['outputs'][1])==v['expected_header'] else 'HOLD',exit=proc.returncode,expected=v['expected'],actual=actual,definition_sha256=h(definition),outputs={n:h(d/n) for n in v['outputs'] if (d/n).is_file()})
 print(v['index'],name,rows[str(v['index'])]['status'],flush=True)
r=dict(status='PASS_SCOPED' if all(x['status']=='MATCH' for x in rows.values()) else 'PARTIAL_HOLD',pin=pin,plan_sha256=h(p),rows=rows,scope='Generated C source identity only; no object admission, execution or runtime acceptance.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],sum(x['status']=='MATCH' for x in rows.values()),h(out/'RESULT.json'))
