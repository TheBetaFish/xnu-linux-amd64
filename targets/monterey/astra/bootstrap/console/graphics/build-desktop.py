#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build the same two-window client for XFB and standalone serial."""
from pathlib import Path as P
import os,sys,subprocess,json
base=P(__file__).resolve().parent
out=base/sys.argv[1]
assert __debug__ and out.name.isalnum() and out.parent==base
out.mkdir()
for f in ['start.S','session.c','dsh.c','darwin.h','tool.c','fbserial.c']:
    (out/f).symlink_to('../dev1/'+f)
fb=(base.parent/'display/fbterm.c').read_text()
blit=fb[fb.index('static int flush_screen'):fb.index('static int input_event')]
assert blit.count('CTL(')==1
(out/'blit.inc').write_text(blit.replace('CTL(','CTL_FB('))
(out/'keyboard.inc').write_text(fb[fb.index('    static const char plain'):fb.index('    if (e.type==3)')])
build=(base/'dev1/build.py').read_text()
build=build.replace('members={}',"""programs['files']=here.parent/'files.c'
programs['desktop']=programs['deskfb']=here.parent/'desktop.c'
members={}""")
build=build.replace("if name in ('fbserial','fbterm'):", "if name=='desktop': opts.append('-DSERIAL')\n    if name in ('fbserial','fbterm','desktop','deskfb'):")
(out/'build.py').write_text(build)
subprocess.run(['python3','-B','build.py','medium'],cwd=out,check=True)
info=json.loads((out/'medium/READY.json').read_text())
old=json.loads((base/'dev1/medium/READY.json').read_text())
assert info['kernel']==old['kernel']
assert set(info['members'])==set(old['members'])|{'/bin/files','/bin/deskfb','/bin/desktop'}
for f,sha in old['members'].items(): assert info['members'][f]==sha
(out/'boot.py').write_bytes((base/'dev1/boot.py').read_bytes())
print('DP361 and all eleven existing members preserved. Added desktop, deskfb and files.')
