#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Check open-source provenance and optionally replay the six Darwin IPC units."""
from pathlib import Path as P
import json,hashlib,subprocess,sys,tempfile,shutil,argparse,shlex,os
here=P(__file__).resolve().parent
root=here.parents[2]
def check(ok,why):
    if not ok:
        raise SystemExit(str(why))
def sha(b):
    return hashlib.sha256(b).hexdigest()
def read(f):
    return json.loads((here/f).read_bytes())

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--clang',type=P,help='Optional pinned clang-19 executable. Use temporary object outputs only.')
    args=ap.parse_args()
    pins=read('public.json')
    for name,x in pins.items():
        f=here/name
        check(f.resolve().is_relative_to(here) and not f.is_symlink(),name)
        data=f.read_bytes()
        check(hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()==x['blob'],name)
        if 'export' in x:
            omit={i for a,b in x.get('omit_lines',[]) for i in range(a,b+1)}
            export=b''.join(line for j,line in enumerate(data.splitlines(True),1) if j not in omit)
            check(sha(export)==x['sha256'] and (here/x['export']).read_bytes()==export,name)
    print('Public header and license checks passed.')
    if not args.clang:
        return
    cc=args.clang.resolve(strict=True)
    check(sha(cc.read_bytes())==read('../../../compile/tools.json')['llvm19_hashes']['clang'],cc)
    with tempfile.TemporaryDirectory() as tmp:
        work=P(tmp).resolve()/'stage'
        subprocess.run([sys.executable,'-IB',here/'stage.py','--out',work],check=True)
        res=work/'compiler'
        res.mkdir()
        shutil.copytree(work/'@CLANG19@',res/'include')
        plan=read('inputs.json')
        objects=read('objects.json')
        check(len(objects)==len(plan['units'])==6,'unit count')
        for unit in plan['units']:
            cmd=read(unit['command'])
            check(cmd[0]=='clang-19' and cmd.count('-o')==cmd.count('-MF')==1 and '-c' in cmd,'command')
            flags=[s.replace('@ROOT@',str(work/'@ROOT@')).replace('@CLANG19@',str(res/'include')) for s in cmd[1:]]
            obj,dep=[P(flags[flags.index(x)+1]) for x in ('-o','-MF')]
            for p in (obj,dep):
                check(p.resolve().is_relative_to(work) and not p.exists(),p)
                p.parent.mkdir(exist_ok=True,parents=True)
            subprocess.run([cc,'-resource-dir',res,*flags],env={'PATH':'/usr/bin:/bin','LC_ALL':'C','TMPDIR':tmp},cwd=work,check=True)
            names=shlex.split(dep.read_text().replace('\\\n',' ').split(':',1)[1])
            actual=set()
            for entry in names:
                p=(work/entry).resolve(strict=True)
                check(p.is_relative_to(work),p)
                actual.add(sha(p.read_bytes()))
            expected={plan['headers_and_sources'][path]['sha256'] for path in unit['dependencies']}
            check(actual==expected,('dependency mismatch',obj.name,len(actual),len(expected)))
            check(obj.name==unit['object'] and sha(obj.read_bytes())==objects[obj.name],('object mismatch',obj.name,sha(obj.read_bytes())))
            print('IPC object matches',obj.name)
if __name__=='__main__':
    main()

