#!/usr/bin/env python3
from pathlib import Path as P
import json,hashlib,argparse,subprocess as S
def h(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
ap=argparse.ArgumentParser()
for n in ('vanilla','hfs','output'):ap.add_argument('--'+n,type=P,required=True)
a=ap.parse_args();o=P(__file__).resolve().parent;d=o/'generator-recipes/final-project-inputs';out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
pin='27b03b360a988dfd3dfdf34262bb0042026747cc';hp='f88a0764a6e0f7c7907c69c90174cde7fc26149b'
for repo,w in [(a.vanilla,pin),(a.hfs,hp)]:assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==w
assert h(d/'historical-prepare.py')=='d08c6c84ccbe05d8c5ba8d34570086812962fa28de30f595a3482f813b5074e5'
m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text());records=[]
def record(i,f):
 assert h(f)==m['files'][i]['sha256'];records.append(dict(index=i,sha256=h(f),generator='historical declaration/CONFIG_PROTECT overlay',outputs=[str(f)]))
for i,name,rec in [(7311,'IORPC.h','IORPCMessageErrorReturn'),(7312,'IOUserServer.h','OSObject_Instantiate_Rpl')]:
 t=S.check_output(['git','-C',str(a.vanilla),'show',pin+':iokit/IOKit/'+name]).decode();x='struct '+rec+' {';assert t.count(x)==1
 st=t.index(x);en=t.index('};',st)+2
 t=t[:st]+'// Conditional Intel wire-layout probe: actual unaligned accesses remain a gate.\n#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Wunaligned-access"\n'+t[st:en]+'\n#pragma clang diagnostic pop'+t[en:]
 f=out/name;f.write_text(t);record(i,f)
p=d/'hfs_iokit.h.patch';assert h(p)=='9b5287d3ab3996fd0bd9c5231af3710695d4530a7200dd8563f4c591aa7359c9'
f=out/'hfs.original';f.write_bytes(S.check_output(['git','-C',str(a.hfs),'show',hp+':core/hfs_iokit.h']));dst=out/'hfs_iokit.h'
q=S.run(['patch','--batch','--forward','--fuzz=0','-o',str(dst),str(f),str(p)],capture_output=True);(out/'patch.stdout').write_bytes(q.stdout);(out/'patch.stderr').write_bytes(q.stderr);assert q.returncode==0
record(7527,dst)
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
(out/'RESULT.json').write_text(json.dumps(dict(status='PASS_SCOPED_HISTORICAL_OVERLAY_REPLAY',rows=records,scope='Exact historical declaration adaptations; no warning policy, ABI, runtime or licensing admission.'),indent=2)+'\n')
print('three exact overlays')
