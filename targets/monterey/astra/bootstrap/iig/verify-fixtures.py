#!/usr/bin/env python3
"""Replay the two IIG host models from a restored Astra tree.

Run python3 -IB bootstrap/iig/verify-fixtures.py --tree RESTORED --compiler-bin BIN.
These tests consume held text only inside private, disposable fixture trees.
They cannot qualify historical source, kernel objects, ABI or runtime behavior.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
astra = here.parents[1]

def require(ok, reason):
    if not ok:
        raise SystemExit(str(reason))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def safe(base, name):
    p = Path(name)
    require(p.parts and not p.is_absolute() and '..' not in p.parts, name)
    target = base / p
    require(target.resolve() == target, target)
    return target

def read_exact(path, expected):
    data = path.read_bytes()
    require(digest(data) == expected, path)
    return data

def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as out:
        out.write(data)

def load(name):
    return json.loads((astra / name).read_bytes())

cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument('--tree', type=Path, required=True)
cli.add_argument('--compiler-bin', type=Path, required=True)
args = cli.parse_args()
tree = args.tree.resolve(strict=True)
compiler = args.compiler_bin.resolve(strict=True) / 'clang++'
read_exact(compiler.resolve(strict=True), load('compile/tools.json')['compiler_sha256'])
plan = load('compile/recipes.json')
sources = load('sources.json')['inputs']

def replay(work, slot, family, slots, header, fixture_hash, answer):
    env = dict(LC_ALL='C', PATH='/usr/bin:/bin', TMPDIR=str(work), HOME=str(work))
    def run(argv, **kwargs):
        return subprocess.run(argv, env=env, cwd=work / 'cwd', timeout=90, check=True, **kwargs)

    unit = plan['units'][slot]
    require(unit['slot'] == slot and unit['tool'] == 'clang++', slot)
    for directory in ['cwd', 'source', 'model'] + ['i'+str(i) for i in range(unit['includes'])]:
        (work / directory).mkdir()
    model = work / 'model'
    for name in ['generate-fixture.py', 'fixture-tail.cpp', 'driver.c']:
        put(model / name, (here / family / name).read_bytes())
    for idx in slots:
        item = sources[idx]
        src = safe(tree, item['source'])
        require(item['slot'] == idx and src.name.endswith('.iig.cpp'), idx)
        put(model / src.name.removesuffix('.iig.cpp') / src.name, read_exact(src, item['sha256']))
    run([sys.executable, '-IB', model / 'generate-fixture.py'])
    primary = work / 'source/fixture.cpp'
    put(primary, read_exact(model / 'fixture.cpp', fixture_hash))

    expected = set()
    observed_hold = set()
    for loc in plan['sets'][unit['materials']]:
        name, k = plan['locations'][loc]
        h, key = plan['headers'][k]
        if key.startswith('hold/'):
            require(key == 'hold/' + header, key)
            src = here / 'unqualified' / header
            observed_hold.add(h)
        else:
            src = safe(tree if key.startswith('base/') else astra, key)
        put(safe(work, name), read_exact(src, h))
        expected.add(h)
    require(len(observed_hold) == 1, 'Expected one held fixture input')

    ir, dep = work / 'fixture.ll', work / 'fixture.d'
    paths = {'@SRC':primary, '@OBJ':ir, '@DEP':dep}
    paths.update({'@I'+str(k):work / ('i'+str(k)) for k in range(unit['includes'])})
    flags = [re.sub(r'@(?:SRC|OBJ|DEP|I[0-9]+)', lambda m:str(paths[m.group()]), flag)
             for flag in plan['flags'][unit['flags']]]
    require(flags.count('-c') == 1 and flags[flags.index('-o')+1] == str(ir)
            and flags[flags.index('-MF')+1] == str(dep), 'Unexpected fixture options')
    flags.remove('-c')
    run([compiler, *flags, '-S', '-emit-llvm'])
    deps = dep.read_text().replace('\\\n', ' ').splitlines()[0].split(':',1)[1]
    consumed = set()
    for entry in shlex.split(deps):
        path = (work / 'cwd' / entry).resolve(strict=True)
        require(path.is_relative_to(work), 'Unexpected external dependency')
        if path != primary:
            consumed.add(digest(path.read_bytes()))
    require(consumed == expected, 'Fixture dependency contents changed')
    obj, exe = work / 'fixture.elf.o', work / 'fixture-test'
    run([compiler, '-target', 'x86_64-linux-gnu', '-x', 'ir', '-c', ir, '-o', obj])
    run(['cc', model / 'driver.c', obj, '-o', exe])
    result = run([exe], stdout=subprocess.PIPE, text=True)
    require(result.stdout.strip() == answer, 'Unexpected fixture count')
    print(answer, 'verified dependency contents', len(consumed), flush=True)

cases = [
    (947, 'array-families', (946,947), 'array-bounds.h',
     '3e97b3f7759056808cb99ee157e7279db6e6fc3cf2c0b73d23db922344c881d2', 'array_tests=66'),
    (948, 'userclient', (948,), 'client-bounds.h',
     '63804ca191dc83bd9a080d8b12733d819c84aa826c328bb47d08f8a2cf13b441', 'client_tests=60')
]
for case in cases:
    with tempfile.TemporaryDirectory(prefix='iig-model-') as directory:
        replay(Path(directory).resolve(), *case)
print('Host fixtures passed. Historical HOLD remains for slots 946, 947 and 948.')
