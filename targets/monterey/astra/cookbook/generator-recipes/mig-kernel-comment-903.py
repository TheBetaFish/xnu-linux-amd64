from pathlib import Path as P
import sys,json,hashlib,re
root=P(sys.argv[1]);raw=root/'mig-kernel-source-903';out=root/'mig-kernel-comment-903';out.mkdir()
h=lambda b:hashlib.sha256(b).hexdigest()
p=root/'mig-kernel-comment-903-plan.json';assert h(p.read_bytes())=='cc400740bae7e4ddc7647c4c1b7bd9368aa860303afe0e210ee86510062a125a'
plan=json.loads(p.read_text());prior=json.loads((raw/'RESULT.json').read_text());assert prior['plan_sha256']==plan['source_plan_sha256'] and len(plan['rows'])==5
pat=rb'(?m)^ \* stub generated [A-Z][a-z]{2} [A-Z][a-z]{2} [ 0-9][0-9] [0-9]{2}:[0-9]{2}:[0-9]{2} [0-9]{4}$'
rows={}
for i,v in plan['rows'].items():
 q=prior['rows'][i];assert q['exit']==0 and q['expected']==v['expected'] and q['definition_sha256']==v['definition_sha256']
 data=(raw/i/v['name']).read_bytes();assert h(data)==q['actual']
 matches=re.findall(pat,data);comment=v['comment'].encode();assert len(matches)==1 and re.fullmatch(pat,comment)
 restored=data.replace(matches[0],comment,1);assert h(restored)==v['expected']
 assert restored.replace(comment,matches[0],1)==data
 d=out/i;d.mkdir();(d/v['name']).write_bytes(restored)
 rows[i]=dict(name=v['name'],expected=v['expected'],actual=h(restored),definition_sha256=v['definition_sha256'],comment=v['comment'],status='MATCH',reversible=True)
r=dict(status='PASS_SCOPED',plan_sha256=h(p.read_bytes()),source_plan_sha256=plan['source_plan_sha256'],matched=len(rows),rows=rows,scope='Exact generated C source bytes after reversible historical date comment restoration; raw output preserved. No object admission or runtime qualification.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print('PASS',len(rows),h((out/'RESULT.json').read_bytes()))
