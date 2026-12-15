#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Verify the original MX AHS image and header packages without installing anything."""
import argparse, hashlib, json, subprocess, tarfile
from pathlib import Path

def require(ok, message):
    if not ok:
        raise SystemExit(str(message))

def digest(stream):
    h=hashlib.sha256()
    for block in iter(lambda:stream.read(1<<20),b''):
        h.update(block)
    return h.hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--packages',type=Path,help='Directory with both .deb files. Omit to print the pinned URLs.')
    args=parser.parse_args()
    plan=json.loads(Path(__file__).with_name('packages.json').read_bytes())
    seen=set()
    for name,pin in plan['packages'].items():
        require(Path(name).name==name and pin['url']=='https://mxrepo.com/mx/repo/pool/ahs/l/linux-liquorix/'+name,name)
        if not args.packages:
            print(pin['url'])
            continue
        path=args.packages.resolve()/name
        require(path.is_file() and not path.is_symlink() and path.stat().st_size==pin['size_bytes'],path)
        with path.open('rb') as f:
            require(digest(f)==pin['sha256'],path)
        ident=[subprocess.check_output(['dpkg-deb','-f',path,k],text=True).strip()
               for k in ('Package','Version','Architecture')]
        require(ident==[name.split('_')[0],plan['version'],'amd64'],ident)
        with subprocess.Popen(['dpkg-deb','--fsys-tarfile',path],stdout=subprocess.PIPE) as proc:
            with tarfile.open(fileobj=proc.stdout,mode='r|') as archive:
                for entry in archive:
                    key=entry.name.removeprefix('./')
                    if key in plan['members']:
                        require(entry.isfile() and key not in seen,key)
                        require(digest(archive.extractfile(entry))==plan['members'][key],key)
                        seen.add(key)
            while proc.stdout.read(65536):
                pass
            require(proc.wait()==0,path)
        print('Verified',name)
    if args.packages:
        require(seen==set(plan['members']),set(plan['members'])-seen)
        print('Verified five stock files, including the kernel and Module.symvers.')
if __name__=='__main__':
    main()
