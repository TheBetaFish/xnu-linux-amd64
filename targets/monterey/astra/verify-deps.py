#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Run Clang dependency discovery only on a trusted clone and its restored tree."""
import argparse,hashlib,json,os,re,subprocess as sp,shutil,tempfile
from pathlib import Path as P
import runpy
t=P(__file__).resolve().parent
helpers=runpy.run_path(str(t/"build.py"))
safe,exact,require,read=[helpers[k] for k in ("safe","exact","need","read")]

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--tree',type=P,required=True)
parser.add_argument('--compiler-bin',type=P,required=True)
parser.add_argument('--start',type=int,default=0)
parser.add_argument('--stop',type=int,default=1118)
args=parser.parse_args()
tree=args.tree.resolve(strict=True)
toolroot=args.compiler_bin.resolve(strict=True)
c=read('compile/recipes.json')
src=read('sources.json')['inputs']
tools=read('compile/tools.json')
require(0<=args.start<args.stop<=len(src)==len(c['units'])==1118,'range')
exact(toolroot/'clang-24', tools['compiler_sha256'])
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def unit_layout(i):
    u=c['units'][i]
    f=c['flags'][u['flags']]
    locs=dict(c['locations'][z] for z in c['sets'][u['materials']])
    require(len(locs)==len(c['sets'][u['materials']]),'duplicate path')
    return u,f,locs
layout=runpy.run_path(str(t/'compile-layout.py'))
spec=layout['layout']()
cache={}
def scan(i):
    u,f,locs=unit_layout(i)
    tool=toolroot/u['tool']
    require(tool.resolve()==(toolroot/'clang-24').resolve(),'unexpected tool')
    require(u['tool'] in ('clang','clang++','clang-24'),i)
    require(u['slot']==src[i]['slot']==i and P(u['source_name']).name==u['source_name'],i)
    p=tree/safe(src[i]['source'])
    require(sha(p)==src[i]['sha256'],p)
    with tempfile.TemporaryDirectory(prefix='deps-') as tmp:
        work=P(tmp)
        inventory={}
        files={}
        for name,k in locs.items():
            h,path=c['headers'][k]
            require(not path.startswith('hold/'),'held')
            data=(tree if path.startswith('base/') else t)/safe(path)
            if data not in cache:
                exact(data,h)
                cache[data]=k
            require(cache[data]==k,data)
            files[name]=data
        cwd,command=layout['stage'](i,work,u,f,p,files,spec=spec,inventory=inventory)
        args=[];skip=False
        for a in command:
            if skip:skip=False;continue
            if a in ('-o','-MF','-MT','-MQ'):skip=True;continue
            if a in ('-c','-MD','-MMD','-E','-MP'):continue
            require(not a.startswith(('-save-','-Xclang','-Xpreprocessor','-load','-fplugin','-fmodules','-MJ','-serialize','-Wa,','-Wp,')),a)
            args.append(a)
        require(not any('@' in a for a in args),args)
        args+=[ '-M','-MF','-']
        r=sp.run([tool,*args],cwd=cwd,env={'PATH':'/usr/bin:/bin','LC_ALL':'C','TMPDIR':tmp},capture_output=True,text=True,timeout=8)
        errors=[x.replace(tmp,'<scratch>')[:250] for x in r.stderr.splitlines() if 'error:' in x]
        require(not (work/'object.o').exists(),'unexpected object')
        loaded=set()
        outside=0
        if r.returncode==0:
            for tok in r.stdout.replace('\\\n',' ').split(':',1)[1].split():
                dep=P(os.path.normpath(cwd/tok))
                if not dep.is_relative_to(work):outside+=1;continue
                require(dep in inventory,dep)
                if inventory[dep]!=p:loaded.add(cache[inventory[dep]])
        missing=sorted(set(locs.values())-loaded) if r.returncode==0 else []
        return dict(slot=i,source=u['source_name'],rc=r.returncode,errors=errors[:2],missing_content=missing,external=outside)


checked=0
held=[]
for i in range(args.start,args.stop):
    _,_,paths=unit_layout(i)
    if any(c['headers'][v][1].startswith('hold/') for v in paths.values()):
        held.append(i)
        continue
    result=scan(i)
    require(not (result['rc'] or result['external'] or result['missing_content']),result)
    checked+=1
print('Clang dependency checks passed',checked,'range',args.start,args.stop,'held',held)
