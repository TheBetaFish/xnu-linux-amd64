#!/usr/bin/env python3
"""Build original XNU config tool and regenerate RELEASE configuration inputs."""
from pathlib import Path as P
import argparse,hashlib,json,os,re,shutil,subprocess as S
def h(p):
    with P(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--vanilla',type=P,required=True)
    ap.add_argument('--output',type=P,required=True)
    a=ap.parse_args()
    repo=a.vanilla.resolve();out=a.output.resolve();o=P(__file__).resolve().parent
    pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
    assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
    assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
    out.mkdir(parents=True,exist_ok=False)
    src=out/'source';src.mkdir();obj=out/'obj';obj.mkdir();tool=out/'objroot/SETUP/config';tool.mkdir(parents=True)
    files=['config.h','externs.c','lexer.l','main.c','mkheaders.c','mkioconf.c','mkmakefile.c','openp.c','parser.y','searchp.c']
    for n in files:shutil.copyfile(repo/'SETUP/config'/n,src/n)
    commands=[['bison','-y','-d','-d','-o','parser.c','../source/parser.y'],['flex','--header-file=lexer.yy.h','-o','lexer.yy.c','../source/lexer.l'],['gcc-14','-std=gnu89','-DYY_NO_INPUT','-I../source','-I.','-o',str(tool/'config')]+['../source/'+n for n in files if n.endswith('.c')]+['lexer.yy.c','parser.c']]
    for i,c in enumerate(commands):
        p=S.run(c,cwd=obj,capture_output=True,timeout=60)
        (out/f'tool-{i}.stderr').write_bytes(p.stderr);(out/f'tool-{i}.stdout').write_bytes(p.stdout);assert p.returncode==0
    versions={n:S.check_output([n,'--version'],text=True).splitlines()[0] for n in ('gcc-14','bison','flex')}
    m=json.loads((o/'BUILD-DEPENDENCIES.json').read_text())
    rows={};runs={}
    for c in ['bsd','libkern','osfmk','pexpert','security','iokit','libsa']:
        d=out/c;d.mkdir()
        argv=[str(repo/'SETUP/config/doconf'),'-c','-cpu','x86_64','-soc','none','-platform','MacOSX','-d',str(d),'-m',str(repo/'config'),'-s',str(repo/c/'conf'),'RELEASE']
        p=S.run(argv,cwd=d,env=dict(os.environ,OBJROOT=str(out/'objroot'),SRCROOT=str(repo),SOURCE=str(repo/c)+'/'),capture_output=True,timeout=30)
        (d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
        runs[c]=dict(argv=argv,exit=p.returncode,outputs={f.name:h(f) for f in d.iterdir() if f.is_file() and f.suffix in ('.h','.c')})
        assert p.returncode==0
    for i,v in enumerate(m['files']):
        match=re.search(r'/obj/RELEASE_X86_64/([^/]+)/RELEASE/([^/]+)$',v['path'])
        if match and match[1] in runs:
            c,n=match.groups();actual=runs[c]['outputs'].get(n)
            if actual is not None:rows[str(i)]=dict(component=c,name=n,expected=v['sha256'],actual=actual,status='MATCH' if actual==v['sha256'] else 'HOLD')
        elif v['origin']=='generated_config' and v['path'].startswith('./'):
            n=v['path'][2:];cs=[c for c,r in runs.items() if r['outputs'].get(n)==v['sha256']]
            rows[str(i)]=dict(component_candidates=cs,name=n,expected=v['sha256'],actual=v['sha256'] if cs else None,status='MATCH' if cs else 'HOLD')
    d=out/'version';d.mkdir();dst=d/'version.h';shutil.copyfile(repo/'libkern/libkern/version.h.template',dst)
    argv=['perl',str(repo/'config/newvers.pl'),str(dst)]
    p=S.run(argv,cwd=d,env={**os.environ,'SRCROOT':str(repo),'OBJROOT':str(d),'CURRENT_KERNEL_CONFIG_LC':'release'},capture_output=True,timeout=30)
    (d/'stdout').write_bytes(p.stdout);(d/'stderr').write_bytes(p.stderr)
    assert p.returncode==0
    for i,v in enumerate(m['files']):
        if v['path'].endswith('/libkern/version.h'):
            rows[str(i)]=dict(component='version',name='version.h',expected=v['sha256'],actual=h(dst),status='MATCH' if h(dst)==v['sha256'] else 'HOLD')
    result=dict(scope='Fresh pinned vanilla config executable and doconf/version generation; system tools remain prerequisites.',pin=pin,tool_versions=versions,tool_commands=commands,tool_sha256=h(tool/'config'),source_hashes={n:h(src/n) for n in files},runs=runs,version_argv=argv,rows=rows)
    (out/'RESULT.json').write_text(json.dumps(result,indent=2)+'\n')
    print('records',len(rows),'matches',sum(v['status']=='MATCH' for v in rows.values()))
    return 0 if all(v['status']=='MATCH' for v in rows.values()) else 1
if __name__=='__main__':raise SystemExit(main())
