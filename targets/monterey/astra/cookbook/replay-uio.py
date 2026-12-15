from pathlib import Path as P
import hashlib,json,re,subprocess as S,sys
import argparse
ap=argparse.ArgumentParser()
for n in ('vanilla','output'):ap.add_argument('--'+n,type=P,required=True)
args=ap.parse_args();repo=args.vanilla.resolve();out=args.output.resolve();out.mkdir(parents=True,exist_ok=False)
cookbook=P(__file__).resolve().parent
root=cookbook/'generator-recipes'
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin and not S.check_output(['git','-C',str(repo),'status','--porcelain'])
p=root/'uio-source-832-plan.json';assert h(p)=='06998f92a2a216c5041d2e7c3bb8f561b56aabb479661377702aff5f9a2dc2d6'
plan=json.loads(p.read_text());assert len(plan)==12
# Reproduce the historical alignment-compatibility source transform, not a new patch.
pattern=re.compile(r"\buio_stackbuf_t(?P<decl>\s+[A-Za-z_]\w*\s*\[\s*UIO_SIZEOF\(.*?\)\s*\])\s*;",re.S)
rows={}
for v in plan:
 rel=P(v['source']);assert not rel.is_absolute() and '..' not in rel.parts and rel.suffix=='.c'
 original=repo/rel;assert S.run(['git','-C',str(repo),'ls-files','--error-unmatch',str(rel)],capture_output=True).returncode==0
 assert h(original)==v['original']
 raw=original.read_text()
 patched,n=pattern.subn(lambda m:"char"+m.group("decl")+" __attribute__((aligned(_Alignof(union iovecs))));",raw)
 assert n==v['replacements'] and n>0 and n==len(re.findall(r"\buio_stackbuf_t\b",raw))
 f=out/rel;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(patched)
 actual=h(f); assert actual==v['expected'];assert h(original)==v['original']
 # The original CP832 object hash is historical provenance, not a build input.
 rows[str(rel)]={'original_sha256':v['original'],'expected':v['expected'],'actual':actual,'replacements':n,'link_index':v['index'],'object_sha256':v['object_sha256'],'status':'MATCH'}
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
r={'status':'PASS','pin':pin,'plan_sha256':h(p),'rows':rows,'source_count':len(rows),'replacement_count':sum(v['replacements'] for v in rows.values()),'objects_admitted':0,'scope':'Exact historical UIO alignment compatibility source derivation only; no compilation, runtime, semantic or license qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print('PASS',r['source_count'],r['replacement_count'],h(out/'RESULT.json'))

m=json.loads((cookbook/'BUILD-DEPENDENCIES.json').read_text());records=[]
for i,v in enumerate(m['files']):
 if v['origin']=='derived_uio':
  f=out/v['reference'].removeprefix('uio-source-832/');assert h(f)==v['sha256']
  records.append(dict(index=i,sha256=h(f),generator='historical UIO alignment transform CP832',outputs=[str(f)]))
assert len(records)==12
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
