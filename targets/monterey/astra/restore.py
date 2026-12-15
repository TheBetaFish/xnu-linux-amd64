#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Offline reconstruction of the reviewed translation units, with optional host tests."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import subprocess as sp
import sys
import tempfile
import shutil

here = Path(__file__).resolve().parent
manifest = json.loads((here / 'sources.json').read_text())

def need(ok, reason):
    if not ok:
        raise SystemExit(reason)

def run(*args, **kwargs):
    sp.run(args, check=True, **kwargs)

def restore(repo, dest, name):
    ref = manifest[name]
    dest.mkdir()
    if repo is None:
        index = json.loads((here/'upstream/index.json').read_text())
        for path, h, executable in index['trees'][name]:
            need('..' not in Path(path).parts and not Path(path).is_absolute(),path)
            src = here/'upstream'/name/path
            need(not src.is_symlink() and hashlib.sha256(src.read_bytes()).hexdigest() == h,path)
            target = dest/path
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src,target)
            target.chmod(0o700 if executable else 0o600)
    else:
        checkout(repo,dest,name,ref)
    finish_tree(dest,name)

def checkout(repo,dest,name,ref):
    git = ['git', '--no-replace-objects', '-C', str(repo.resolve())]
    actual = sp.check_output(git + ['rev-parse', '--verify', ref + '^{commit}']).decode().strip()
    need(actual == ref, 'Missing pinned ' + name + ' commit')
    with sp.Popen(git + ['archive', '--format=tar', ref], stdout=sp.PIPE) as archive:
        run('tar', '--no-same-owner', '-xf', '-', '-C', dest, stdin=archive.stdout)
        need(archive.wait() == 0, 'Archive failed')

def finish_tree(dest,name):
    if name == 'xnu':
        recipes = json.loads((here/'compile/recipes.json').read_text())
        for h, path in recipes['headers']:
            if path.startswith('hold/'):
                continue
            need('..' not in Path(path).parts and not Path(path).is_absolute(),path)
            if path.startswith('base/'):
                src = dest/path[5:]
                dst = dest.parent/path
                dst.parent.mkdir(parents=True,exist_ok=True)
                shutil.copyfile(src,dst)
            else:
                dst = here/path
            need(hashlib.sha256(dst.read_bytes()).hexdigest() == h, 'Dependency mismatch ' + path)
        print('Checked dependency contents. Holds:', [p for h,p in recipes['headers'] if p.startswith('hold/')], flush=True)
    for opt in (['--check'], []):
        run('git', 'apply', '--whitespace=nowarn', *opt, here / (name + '.patch'), cwd=dest, env=dict(os.environ, GIT_CEILING_DIRECTORIES=str(dest.parent)))

def verify(out):
    records = manifest['inputs']
    need([r['slot'] for r in records] == list(range(1118)), 'Wrong slot order')
    pending = []
    for r in records:
        if r['kind'] == 'pending':
            pending.append(r['slot'])
            continue
        f = out / r['source']
        need(f.is_relative_to(out) and '..' not in f.parts and not f.is_symlink(), str(f))
        need(hashlib.sha256(f.read_bytes()).hexdigest() == r['sha256'], 'Mismatch at slot ' + str(r['slot']))
    print('Verified', len(records)-len(pending), 'primary sources.',len(pending),'pending. Kernel build remains open.', flush=True)

def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--xnu', type=Path, help='Local Apple open source xnu Git repository')
    cli.add_argument('--hfs', type=Path, help='Local Apple open source hfs Git repository')
    cli.add_argument('--out', type=Path, help='New output directory. Omit to use temporary storage.')
    cli.add_argument('--test', action='store_true', help='Run host-only component tests')
    args = cli.parse_args()
    for key in ('GIT_DIR','GIT_WORK_TREE','GIT_INDEX_FILE','GIT_OBJECT_DIRECTORY'):
        need(not os.getenv(key), 'Unset ' + key + ' before running')
    with tempfile.TemporaryDirectory() as tmp:
        out = (args.out or Path(tmp) / 'src').absolute()
        out.mkdir()
        for name in ['xnu','hfs']:
            restore(getattr(args,name),out/name,name)
        shutil.copytree(here/'extra',out/'extra')
        verify(out)
        run(sys.executable,'-IB',here/'build.py','--tree',out,'--check')
        run(sys.executable,'-IB',here/'display.py')
        run(sys.executable,'-IB',here/'link.py','--check')
        if args.test:
            run(sys.executable, '-IB', here/'tests/sidt.py', out/'xnu/osfmk/i386/trap.c')
            run(sys.executable, '-IB', here/'tests/hfs.py', out/'hfs/core/hfs_catalog.c')
            host = here/'host'
            run('bash', host/'tests/reader-identity/run.sh',host/'service')
            run('bash', host/'tests/fb/run.sh',host/'service',host/'reference/host.c')

if __name__ == '__main__':
    main()
