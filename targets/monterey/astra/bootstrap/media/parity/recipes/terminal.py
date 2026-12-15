# SPDX-License-Identifier: GPL-2.0-only
# OpenAI Codex, build host. Retain the controller and reader, change the actual root pin.
from common import *
lib=runpy.run_path(str(a/'recipes/prepare.py'))
ctl=k.parent/'controller-next'
output=pkg/'controller'
firm=H(y/kn)
t=lib['templates'](firm,H(pkg/'tree.sha256'),H(pkg/'components/normal-review.o'),H(pkg/'fusion/xnu.o'))
if 'compile' in sys.argv:
    lib['sha'](ctl,'SHA256SUMS')
    dest=w/'src/controller';dest.mkdir(exist_ok=True)
    for name in ['checks.py','order.py','console.patch','terminal.py.in','build.sh']:
        data=(ctl/name).read_text()
        if name=='terminal.py.in':data=once(data,oldroot,hfs)
        if name=='build.sh':
            data=once(data,oldroot+'  $m/tty/darwin/root.hfs',hfs+'  $m/graphics/wm1/medium/root.hfs')
            data=once(data,'s=../../fusion-', 's='+str(k.parents[1])+'/fusion-')
            data=once(data,'d=../../recovery-', 'd='+str(k.parents[1])+'/recovery-')
            data=once(data,'m=../../../system-integration','m='+str(s))
        (dest/name).write_text(data)
    run(e,'controller-build',['bash','build.sh',output],dest)
    for name in ['md0.so','console.py']:check(output/name,H(ctl/'selected'/name))
    assert (output/'terminal.py').read_text()==once((ctl/'selected/terminal.py').read_text(),oldroot,hfs)
    run(e,'order',[sys.executable,'-IB','order.py',output],dest)
    print('Reader bridge, console, controller checks and process order PASS')
if 'stage' in sys.argv:
    name='build/terminal.py'
    src=t[name]
    src=once(src,'selected = r99.parent/"controller-next/selected"','selected = pkg/"controller"')
    src=src[:src.index('root = s/"tty/darwin/root.hfs"')]+'''medium = s/"graphics/wm1/medium"
root = medium/"root.hfs"
ref = json.loads((medium/"READY.json").read_text())
require(ref["kernel"]=="@R94@" and ref["image"]=="@HFS@" and
        ref["iso"]=="@ISO@" and ref["development_only"] and not ref["apple_launchd"],
        "unexpected DP361 control")
require(digest(root)==ref["image"] and digest(medium/"tty.iso")==ref["iso"], "R94 media")
for folder,model in (("intel1","intel"),("amd1","amd")):
    saved=medium.parent/folder
    result=json.loads((saved/"RESULT.json").read_text())
    require(result["model"]==model and all(result[z]==ref[z] for z in ("kernel","image","iso"))
            and result["qemu_exit"]==0 and result["graphical_session_closed"]
            and digest(saved/"serial.log")==result["serial"],"R94 recorded control "+model)
for exe in ("/sbin/launchd","/bin/dsh"):
    require(ref["members"][exe]==digest(medium/("readback-"+Path(exe).name)),exe)
'''.replace('@R94@',r94).replace('@HFS@',hfs).replace('@ISO@',iso)+src[src.index('f = {"root.hfs"'):]
    src=once(src,'Two DP361 roots agree.','R94 wm1 control and selected payload inputs verified.')
    t[name]=src
    t['boot/pack.py']=once(once(t['boot/pack.py'],oldroot,hfs),H(ctl/'selected/terminal.py'),H(output/'terminal.py'))
    changes=delta((ctl/'terminal.py.in').read_text(),(w/'src/controller/terminal.py.in').read_text(),'controller/terminal.py.in')
    for name in ('build/terminal.py','boot/pack.py'):
        compile(t[name],name,'exec')
        (pkg/name).write_text(t[name])
        changes+=delta((k/name).read_text(),t[name],name)
    (w/'terminal.patch').write_text(changes)
    if not (pkg/'inputs').exists():lib['execute'](pkg,'build/terminal.py',root,'prepare',log='evidence/prepare.log')
    run(e,'input-check',[sys.executable,'-IB','build/terminal.py',root,'check'],pkg)
    pack=runpy.run_path(str(pkg/'boot/pack.py'))
    pack['verify_inputs']()
    assert pack['nova']==root/'FUSION-NOVA'
    control=runpy.run_path(str(output/'terminal.py'))
    assert control['PINS']['root.hfs']==hfs and control['ARGS']=='rd=md0 serial=3'
    try:control['verify'](s/'tty/darwin/root.hfs',hfs)
    except RuntimeError:print('Old tty medium rejected')
    else:raise AssertionError('accepted the wrong md0')
    write(e/'package.json',pack['inputs'])
    print('Private input set verified independently by controller and packer',pack['inputs'])

