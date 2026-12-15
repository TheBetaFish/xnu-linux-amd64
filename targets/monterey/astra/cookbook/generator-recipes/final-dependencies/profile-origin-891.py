from pathlib import Path as P
import hashlib,json,sys,base64,re,difflib
root=P(sys.argv[1]);h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'profile-stage-891-plan.json';assert h(p)=='d436e3056fc74aeac3d808d5c134621131987c0a956271d3ff73975caee36c5c';v=json.loads(p.read_text())
f=root/'profile-origin-891-fetch.json';assert h(f)==v['fetch_sha256'];w=json.loads(f.read_text());assert w['pin']=='f765bf5b71fd3637a6f6d1d3e6ab95ca91892a0c' and w['repo']=='swiftlang/llvm-project'
out=root/'profile-origin-891';out.mkdir();orig=out/'original';orig.mkdir();dest=out/'reconstructed';dest.mkdir();(dest/'profile').mkdir()
for x in w['files']:
 n=P(x['path']).name;b=base64.b64decode(x['base64'],validate=True)
 assert hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==x['sha']
 d=hashlib.sha256(b).hexdigest()
 assert d==(v['original_sha256'][n] if n!='LICENSE.TXT' else '1a8f1058753f1ba890de984e48f0242a3a5c29a6a8f2ed9fd813f36985387e8d')
 (orig/n).open('xb').write(b)
changes={}
for n in ('InstrProfiling.h','InstrProfilingInternal.h','InstrProfilingPort.h','InstrProfilingBuffer.c','InstrProfilingWriter.c','InstrProfilingVersionVar.c'):
 a=(orig/n).read_text();s=a
 if n=='InstrProfiling.h':
  s=s.replace('#include <stdio.h>','#include <stddef.h>')
  s=s.replace('void __llvm_profile_set_file_object(FILE *File, int EnableMerge);','/* Userspace file API omitted in kernel-only build. */')
 elif n=='InstrProfilingPort.h':
  s=s.replace('#include <unistd.h>','/* No userspace unistd dependency in kernel-only build. */')
  s=s.replace('#include <inttypes.h>','#include <stdint.h>')
 elif n in ('InstrProfilingBuffer.c','InstrProfilingWriter.c'):
  names=('__llvm_profile_get_size_for_buffer','__llvm_profile_write_buffer') if n=='InstrProfilingBuffer.c' else ('lprofWriteData',)
  for name in names:
   m=re.search(r'^COMPILER_RT_VISIBILITY\s+(?:uint64_t|int)\s+'+name+r'\([^\n]*[\s\S]*?^}',s,re.M);assert m,name
   s=s[:m.start()]+'/* Whole-image entrypoint omitted: '+name+' */'+s[m.end():]
 (dest/n).write_text(s);changes[n]=''.join(difflib.unified_diff(a.splitlines(True),s.splitlines(True),fromfile=n,tofile='kernel/'+n))
a=(orig/'InstrProfiling.c').read_text()
s=a[:a.index('#include <limits.h>')]+'#include "InstrProfiling.h"\n#include "InstrProfilingInternal.h"\n'
for name in ('__llvm_profile_get_magic','__llvm_profile_get_num_padding_bytes','__llvm_profile_get_version'):
 m=re.search(r'^COMPILER_RT_VISIBILITY\s+(?:uint64_t|uint8_t)\s+'+name+r'\([^\n]*\n.*?^}',a,re.M|re.S);assert m,name;s+='\n'+m[0]+'\n'
(dest/'InstrProfiling.c').write_text(s);changes['InstrProfiling.c']=''.join(difflib.unified_diff(a.splitlines(True),s.splitlines(True),fromfile='InstrProfiling.c',tofile='kernel/InstrProfiling.c'))
(dest/'profile/InstrProfData.inc').write_bytes((orig/'InstrProfData.inc').read_bytes())
(out/'source.patch').write_text(''.join(changes.values()))
assert h(out/'source.patch')==v['patch_sha256']
assert {str(f.relative_to(dest)):h(f) for f in dest.rglob('*') if f.is_file()}==v['reconstructed_sha256']
result=dict(status='PASS_SCOPED_SOURCE_PROVENANCE',pin=w['pin'],fetch_sha256=h(f) if False else v['fetch_sha256'],plan_sha256=h(p),original_sha256=v['original_sha256'],reconstructed_sha256=v['reconstructed_sha256'],patch_sha256=v['patch_sha256'],license_sha256=h(orig/'LICENSE.TXT'),scope='One shared pinned GitHub retrieval; independent blob, SHA256 and reconstruction checks on both hosts. Exact historical diagnostic profiling adaptation only; no runtime or distribution clearance.')
(out/'RESULT.json').write_text(json.dumps(result,sort_keys=True,indent=2)+'\n');print(result['status'],h(out/'RESULT.json'))
