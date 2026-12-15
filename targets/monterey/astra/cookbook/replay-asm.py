#!/usr/bin/env python3
"""Reproduce recorded assembly objects from staged cookbook inputs."""
from pathlib import Path as P
import argparse, hashlib, json, os, re, shutil, subprocess as S
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for k in ('vanilla','compiler','cctools-as','llvm19','llvm19-lib','output'):
        ap.add_argument('--'+k,type=P,required=True)
    ap.add_argument('--input-map',type=P)
    a=ap.parse_args()
    o=P(__file__).resolve().parent
    r=json.loads((o/'STAGED-RECIPE-ASM.json').read_text())
    m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text())
    routed={v["index"]:v for v in json.loads(a.input_map.read_text())["records"]} if a.input_map else {}
    van=a.vanilla.resolve();cc=a.compiler.resolve();cct=a.cctools_as.absolute();llvm=a.llvm19.resolve();lib=a.llvm19_lib.resolve()
    assert S.check_output(['git','-C',str(van),'rev-parse','HEAD'],text=True).strip()=='27b03b360a988dfd3dfdf34262bb0042026747cc'
    assert sha(cc)==r['compiler_sha256'] and sha(cct)==r['cctools_sha256']
    assert sha(llvm)==r['llvm19_hashes']['clang']
    assert sha(lib/'libclang-cpp.so.19.1')==r['llvm19_hashes']['libclang-cpp']
    assert sha(lib/'libLLVM.so.19.1')==r['llvm19_hashes']['libLLVM']
    out=a.output.absolute();out.mkdir(parents=True,exist_ok=False)
    results=[]
    for u in r['units']:
        i=u['index'];work=out/str(i);tree=work/'tree';cwd=work/'config';tree.mkdir(parents=True);cwd.mkdir()
        for (marker,h,kind),k in zip(u['dependencies'],u['dependency_indices']):
            f=m['files'][k];assert f['sha256']==h
            if a.input_map:
                assert routed[k]["sha256"]==h
                src=P(routed[k]["path"])
            else:
                src=van/f['vanilla_path'] if f['storage']=='pinned_vanilla' else o/f['copy']
            assert sha(src)==h
            dst=(tree/marker.removeprefix('/workspace/')) if marker.startswith('/workspace/') else cwd/marker
            assert dst.resolve().is_relative_to(work)
            dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dst)
        cmd=u['argv'].copy();cmd[0]=str(cc)
        for k,t in enumerate(cmd[1:],1):
            if t.startswith('-I/workspace/'):
                dst=tree/t[len('-I/workspace/'):];dst.mkdir(parents=True,exist_ok=True);cmd[k]='-I'+str(dst)
            elif t.startswith('/workspace/'):
                cmd[k]=str(tree/t[len('/workspace/'):])
        pre=work/'preprocessed.s';raw=work/'preprocessed.raw.s';obj=work/'object.o'
        cmd[cmd.index('-o')+1]=str(raw)
        if '-MF' in cmd:cmd[cmd.index('-MF')+1]=str(work/'object.d')
        p=S.run(cmd,cwd=cwd,capture_output=True,timeout=20);(work/'preprocess.stderr').write_bytes(p.stderr)
        # Restore only the recorded absolute source prefix in line markers.
        # Exact historical preprocessed SHA validates that no semantic bytes change.
        markers=[];rc=None;bc=[]
        if p.returncode==0:
            data=raw.read_bytes()
            data=re.sub(rb'(?m)^(#\s+\d+\s+")'+re.escape(os.fsencode(tree))+rb'/',rb'\g<1>/workspace/',data)
            pre.write_bytes(data)
            markers=list(dict.fromkeys(re.findall(r'^#\s+\d+\s+"([^"]+)"',data.decode(),re.M)))
            if sha(pre)==u['preprocessed_sha256'] and markers==u['markers']:
                bc=[str(cct),'-arch','x86_64','-o',str(obj),str(pre)] if u['backend']=='cctools' else [str(llvm),'-target','x86_64-apple-macosx10.4.0','-march=core2','-c','-x','assembler','-o',str(obj),str(pre)]
                q=S.run(bc,cwd=cwd,capture_output=True,timeout=20);rc=q.returncode;(work/'assemble.stderr').write_bytes(q.stderr)
        actual=sha(obj) if obj.is_file() else None
        x=dict(index=i,expected=u['expected'],actual=actual,preprocessed_expected=u['preprocessed_sha256'],preprocessed_actual=sha(pre) if pre.is_file() else None,dependency_order_equal=markers==u['markers'],preprocess_exit=p.returncode,exit=rc,argv=cmd,backend_argv=bc,backend=u['backend'],outside_dependencies=[])
        x['status']='PASS_SCOPED_STAGED_COMPILE' if rc==0 and actual==u['expected'] and x['dependency_order_equal'] else 'HOLD'
        (work/'RESULT.json').write_text(json.dumps(x,indent=2)+'\n');results.append(x);print(i,x['status'],x['preprocessed_actual']==x['preprocessed_expected'],x['dependency_order_equal'],flush=True)
    (out/'RESULT.json').write_text(json.dumps(results,indent=2)+'\n')
    return 0 if all(x['status']=='PASS_SCOPED_STAGED_COMPILE' for x in results) else 1
if __name__=='__main__':raise SystemExit(main())
