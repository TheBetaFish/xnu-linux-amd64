from pathlib import Path as P
import hashlib,json,subprocess as S,sys
h=lambda b:hashlib.sha256(b).hexdigest()
root=P(sys.argv[1]).resolve(); out=root/'pm-source-prestage-960'; out.mkdir(exist_ok=False)
plan=root/'pm-source-prestage-960-plan.json'; assert h(plan.read_bytes())=='9ed9d09fc5035cb0b73e7563d72a97794f444509fa5d088b62b062026e78a273'; d=json.loads(plan.read_text());pin=d['pin'];repo=P('/workspace/research/m1/xnu')
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
rows={}
for u in d['units']:
 n=P(u['source']); assert not n.is_absolute() and '..' not in n.parts
 original=S.check_output(['git','-C',str(repo),'show',pin+':'+str(n)])
 assert h(original)==u['original_sha256'] and original==(repo/n).read_bytes()
 patch=u['patch'].encode(); assert h(patch)==u['patch_sha256']
 folder=out/str(u['index']);folder.mkdir();(folder/'original.cpp').write_bytes(original);(folder/'source.patch').write_bytes(patch)
 if patch:
  proc=S.run(['patch','--batch','--forward','--fuzz=0','--output',str(folder/'reconstructed.cpp'),str(folder/'original.cpp')],input=patch,capture_output=True)
 else:
  assert h(original)==u['expected_source_sha256'];(folder/'reconstructed.cpp').write_bytes(original);proc=S.CompletedProcess([],0,b'',b'')
 (folder/'patch.stdout').write_bytes(proc.stdout);(folder/'patch.stderr').write_bytes(proc.stderr)
 dest=folder/'reconstructed.cpp';actual=h(dest.read_bytes()) if dest.is_file() else None
 rows[str(u['index'])]=dict(source=u['source'],original_sha256=u['original_sha256'],patch_sha256=u['patch_sha256'],expected=u['expected_source_sha256'],actual=actual,exit=proc.returncode,status='MATCH' if proc.returncode==0 and b'offset' not in proc.stdout and b'fuzz' not in proc.stdout and actual==u['expected_source_sha256'] else 'HOLD')
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
headers=[]
for v in d['headers']:
 src=P(v['source']);raw=S.check_output(['git','-C',str(repo),'show',pin+':'+str(src)]);assert raw==(repo/src).read_bytes() and h(raw)==v['sha256'];folder=out/'headers';folder.mkdir(exist_ok=True);(folder/src.name).open('xb').write(raw);headers.append(v)
r=dict(headers=headers,status='PASS_SCOPED_SOURCE_IDENTITY' if all(x['status']=='MATCH' for x in rows.values()) else 'HOLD',plan_sha256=h(plan.read_bytes()),rows=rows,scope=d['scope'])
p=out/'RESULT.json';p.write_text(json.dumps(r,indent=2,sort_keys=True)+'\n');print(r['status'],h(p.read_bytes()),json.dumps(rows))
