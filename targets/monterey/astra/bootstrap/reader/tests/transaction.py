#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
# OpenAI Codex, build host. Same socket topology as ../tests/joined.py, with the
# unmodified private HFS transaction. Also read the chosen original session
# through the COW view while the transient file is present.
from scan import HERE,USER,P,check,pin,json,subprocess,sys
from contextlib import ExitStack,contextmanager
import socket

Q=HERE.parent
host_bin=P.cwd()/'display-test'
pin(host_bin,sys.argv[1])
(P.cwd()/'reader.inode').touch(exist_ok=True)
for rel,digest in {
    'tests/joined.py':'bcac78a0f641e3ab7b170bfe59bd12993d975068a89d8a2c0366eaab983cba5f',
    'tests/parallel1/mux':'14aeb632702ee888a7a1441a840757cfd112333e4414a8c611237182a2cb54c3',
    'root/build2/monterey-test':'3d14ed012960c96e4ac67dc9f0ebbc061ee8f90e01bba5a28c0630f86826b2e7',
    'root/build2/hfs-client':'66df6b2376aed69bb2f7dca89673835cf68098d5479719c78e3686a23e71b405',
    'root/tests/private.py':'fb5625c28dc270deea7f0f0edc0dc912d49a39afcf20e2aa790bfa0c1bc534ac',
    'root/tests/verify.py':'35f9a2b14f7c0d92bc7ca98804e452d70ebf5e8a4330eac9d78cecef843a39a0'
}.items(): pin(Q/rel,digest)
plan=json.loads(pin(HERE/'session2.json','fac21835b4412f78f7424858925d06230a9a4744f51d3bb60eeb5e85623e7396'))
initial=json.loads(pin(HERE/'middle1.json','9398b7d87dca0342bd681d1653f88d622bcc8b2445deece19829216077809f4a'))
base=json.loads(pin(USER.parent/'closure/run1.json','bba67f45bd5b52af50ab67eff8cd62f05ad2bae0d58db21964173bf267d3df79'))
files={**initial['paths'],**plan['static']['additional_records']}
expected={p:files[p] for p in base['images']}
for section in ['programs','script_interpreters']:
    for p,item in plan['independent'][section].items():
        check(item['sha256']==files[p]['sha256'],p)
        expected[p]=files[p]
services=plan['normal_startup']['services']
for service in services.values():
    for p in (service['plist'],service['program']):expected[p]=files[p]
for target,p in {'/etc/rc.cdrom':'/usr/libexec/rc_script_wrapper','/etc/rc.cdrom.sh':'/private/etc/rc.cdrom.sh',
      '/var/select/sh':'/bin/bash','/etc/pam.d/other':'/private/etc/pam.d/other',
      '/etc/ttys':'/private/etc/ttys','/etc/gettytab':'/private/etc/gettytab'}.items():
    expected[target]=files[p]
sys.path.insert(0,str(Q/'root/tests'))
sys.argv=[sys.argv[0],str(Q/'root/build2')]
import verify as api
import private
check(api.__file__==str(Q/'root/tests/verify.py') and api.PIN==plan['archive'],'client input')
check(api.PART==plan['projection'] and len(services)==15,'client identity')

@contextmanager
def combined(kind,medium,metadata):
    check((kind,medium,metadata)==('recovery-cow',api.DMG,api.MAP),'private test only')
    with ExitStack() as stack:
        global output_client
        display,output_client=socket.socketpair(type=socket.SOCK_SEQPACKET)
        stack.enter_context(display)
        stack.enter_context(output_client)
        a,b,c,d=[stack.enter_context(x) for i in range(2) for x in socket.socketpair(type=socket.SOCK_SEQPACKET)]
        notice,ready=[stack.enter_context(x) for x in socket.socketpair(type=socket.SOCK_SEQPACKET)]
        notice.settimeout(25)
        host=stack.enter_context(subprocess.Popen([host_bin,'--ready-fd',str(ready.fileno()),kind,medium,metadata],
                                                  stdin=a,pass_fds=(ready.fileno(),)))
        a.close()
        ready.close()
        try:
            check(notice.recv(8)==b'R' and notice.recv(8)==b'' and host.poll() is None,'reader ready')
            print('21G83 display + md0 reader ready before mux')
        except BaseException:
            b.close()
            if host.poll() is None:
                host.terminate()
            raise
        notice.close()
        proxy=stack.enter_context(subprocess.Popen([Q/'tests/parallel1/mux',str(c.fileno()),'2874204160',str(display.fileno())],
                                                  stdin=b,pass_fds=(c.fileno(),display.fileno())))
        display.close()
        c.close()
        b.close()
        try:
            d.settimeout(48)
            yield api.Wire(d)
        finally:
            output_client.close()
            d.close()
            rp=proxy.wait(timeout=6)
            rs=host.wait(timeout=6)
            print('proxy',rp,'host',rs)
        check(rp==rs==0,'foreground service')

def session(wire,action,required,wrote):
    check(action=='verify' and not wrote and all(expected[p]['sha256']==v for p,v in required.items()),'transaction')
    fd=wire.sock.fileno()
    wire.sock.setblocking(True)
    gfx=output_client.fileno()
    with subprocess.Popen([Q/"tests/parallel1/viewer","present",str(gfx)],pass_fds=(gfx,)) as ui:
        output_client.close()
        try:
            r=subprocess.run([api.BIN/'hfs-client',str(fd),'verify',*sorted(expected)],text=True,pass_fds=(fd,),
                             capture_output=True,timeout=32)
        finally: status=ui.wait(timeout=9)
        check(status==0,'display test')
    wire.sock.settimeout(45)
    print(r.stdout,end='',flush=True)
    if r.stderr: print(r.stderr,file=sys.stderr)
    r.check_returncode()
    seen=set()
    rows=r.stdout.splitlines()
    for row in rows:
        if row.startswith('member '):
            name,mode,size,digest=row[7:].rsplit(' ',3)
            source=expected[name]
            check(name not in seen and source['mode']==mode and source['size']==int(size)>0 and
                  source['sha256']==digest,name+' mode, size or identity')
            seen.add(name)
    check(seen==expected.keys() and rows[-1]=='writes 0 bytes 0','session read-only')
    print('CHECKED',len(seen),'paths,',len(base['images']),'startup images,',len(services),'original jobs,',
          len(plan['independent']['programs']),'Mach-O consumers including frameworks and app paths')

api.service=combined
api.hfs=session
private.test()
