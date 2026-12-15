#!/usr/bin/env python3
"""DP361 fbterm variant, original kernel, original tty clients."""
import sys,os,json,difflib,subprocess
from pathlib import Path as P
home=P(__file__).resolve().parent
tty=home.parent/'tty'
disp=home.parent/'display'
out=home/sys.argv[1]
assert not out.exists() and out.parent==home and out.name.isalnum()
out.mkdir()
for f in ('darwin.h','start.S','session.c','dsh.c','tool.c'):
 (out/f).symlink_to(os.path.relpath(tty/f,out))
base=(disp/'fbterm.c').read_text()
t=base.replace('int main(void)','static int fb_serial(void)').replace('D2(open,XFB_PATH,RDWR_NOCTTY)','D2(sys_dup2,0,3)').replace('CTL(fd,XFB_','transport(fd,XFB_')
assert t.count('transport(fd,XFB_')==3
t=t.replace('static void newline(void)', (home/'transport.c').read_text()+'\nstatic void newline(void)')
(out/'fbserial.c').write_text(t)
(out/'delta.patch').write_text(''.join(difflib.unified_diff(base.splitlines(True),t.splitlines(True),'display/fbterm.c','fbserial.c')))
build=(tty/'build.py').read_text()
build=build.replace("if a.fbterm: programs['fbterm']=a.fbterm", "programs['fbterm']=here.parent.parent/'display/fbterm.c'\nprograms['fbserial']=here/'fbserial.c'")
build=build.replace("if name=='fbterm': opts.extend(['-I',X/'osfmk/console'])","if name in ('fbserial','fbterm'): opts.extend(['-I',X/'osfmk/console','-I',here.parent.parent/'display'])")
(out/'build.py').write_text(build)
os.chdir(out)
subprocess.run(['python3','-B','build.py','medium'],check=True)
info=json.loads((out/'medium/READY.json').read_text())
orig=json.loads((tty/'darwin/READY.json').read_text())
assert info['kernel']==orig['kernel'] and set(info['members'])==set(orig['members'])|{'/bin/fbserial'}
for name,pin in orig['members'].items():
 assert info['members'][name]==pin,name
print('Retained DP361 kernel and all ten tty/darwin files. Added signed /bin/fbserial.')
