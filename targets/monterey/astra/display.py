#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Recreate the nine-file mailbox for the existing framebuffer build."""
from pathlib import Path
import sys,argparse,hashlib,json,shutil,subprocess,tempfile
root=Path(__file__).resolve().parent
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--output',type=Path,help='Owner build only. Omit to check inputs only.')
args=ap.parse_args()
with tempfile.TemporaryDirectory() as w:
    mb=Path(w)/'mailbox'
    fb=root/'fusion/devices/fb'
    data=json.loads((root/'host/mailbox.json').read_bytes())
    pins={name:h for h,name in (x.split() for x in (fb/'INPUTS.sha256').read_text().splitlines())}
    if len(data)!=9 or set(pins)!=set(data):
        raise SystemExit('Wrong mailbox set')
    for name,path in data.items():
        if any(Path(p).is_absolute() or '..' in Path(p).parts for p in (path,name)):
            raise SystemExit('Invalid mailbox path')
        dest=mb/name
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(root/path,dest)
        if hashlib.sha256(dest.read_bytes()).hexdigest()!=pins[name]:
            raise SystemExit('Mailbox mismatch '+name)
    print('Mailbox: nine verified sources')
    if args.output:
        target=args.output.absolute()
        if target.exists() or target.is_symlink():
            raise SystemExit('Output exists')
        subprocess.run([sys.executable,'-IB',root/'fusion/recipes/astra-display.py',mb,target],cwd=w,check=True)
