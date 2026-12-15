# SPDX-License-Identifier: GPL-2.0-only
"""Restore original include relationships, source spellings and debug prefixes."""
from pathlib import Path
import hashlib, json, os, re, shutil

def check(value, why):
    if not value:
        raise ValueError(why)

def layout():
    blob=(Path(__file__).parent/'compile/layout.json').read_bytes()
    check(hashlib.sha256(blob).hexdigest()=='f4e96de31f245295bc3257f578f34be73d3781d84aa93eb9bcefa617af8a02d0','compile layout digest')
    spec=json.loads(blob)
    check(len(spec['layouts'])==1118,'compile layout count')
    return spec

def stage(slot, work, unit, flags, original, files, *, spec=None, inventory=None):
    if spec is None:
        spec=layout()
    pool=spec['strings']
    roots,raw,maps,relative=spec['layouts'][slot]
    check(len(roots)==unit['includes']+2 and len(raw)==unit['includes'],slot)
    top=work/'workspace'
    top.mkdir()
    def inside(p):
        norm=Path(os.path.normpath(p))
        check(norm.is_relative_to(top),p)
        return norm
    paths={k:inside(top/pool[j]) for k,j in zip(
        ['cwd','source']+['i'+str(x) for x in range(len(raw))],roots,strict=True)}
    for f in paths.values():
        f.mkdir(parents=True,exist_ok=True)
    src=inside(paths['source']/unit['source_name'])
    check(not src.exists(),src)
    shutil.copyfile(original,src)
    if inventory is not None:
        inventory[src]=original
    material=set()
    if paths['source'].name=='core':
        paths['hfs_encodings']=paths['source'].parent/'hfs_encodings'
    for loc,p in files.items():
        base,tail=loc.split('/',1)
        if base not in paths:
            continue  # Synthetic flat-layout aliases are checked below by content.
        dest=inside(paths[base]/tail)
        dest.parent.mkdir(parents=True,exist_ok=True)
        if dest.exists():
            check(dest.read_bytes()==p.read_bytes(),dest)
        else:
            shutil.copyfile(p,dest)
        if inventory is not None:
            check(inventory.setdefault(dest,p)==p,dest)
        material.add(p)
    check(material==set(files.values()),'unmapped content in slot '+str(slot))
    cwd=paths['cwd']
    def reloc(name):
        return str(top)+name[len('/workspace'):] if name=='/workspace' or name.startswith('/workspace/') else name
    inputs={'@SRC':str(src) if relative is None else pool[relative],
            '@OBJ':str(work/'object.o'),'@DEP':str(work/'object.d'),'@RAW':str(work/'preprocessed.s')}
    check(inside(cwd/inputs['@SRC'])==src,'source spelling')
    for i,r in enumerate(raw):
        spelling=reloc(pool[r])
        check(inside(cwd/spelling)==paths['i'+str(i)],spelling)
        if '..' in Path(spelling).parts:
            (cwd/spelling).mkdir(parents=True,exist_ok=True)
        inputs['@I'+str(i)]=spelling
    prefixes=['-ffile-prefix-map='+str(top)+'=/workspace']
    for k in maps:
        option,body=pool[k].split('=',1)
        if option=='-fdebug-compilation-dir':
            prefixes.append(option+'='+body)
        else:
            check(option in ('-ffile-prefix-map','-fdebug-prefix-map'),option)
            left,right=body.split('=',1)
            prefixes.append(option+'='+reloc(left)+'='+right)
    params=[re.sub(r'@(?:SRC|OBJ|DEP|RAW|I[0-9]+)',lambda m:inputs[m.group()],x)
            for x in flags if not x.startswith('-fdebug-compilation-dir=')]
    return cwd,prefixes+params
