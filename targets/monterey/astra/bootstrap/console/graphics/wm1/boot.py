#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Standalone x86_64 TCG serial regression. No network or host disk.
import os, sys, pathlib, json, secrets, hashlib, subprocess, time, select, re, socket
P=pathlib.Path
assert __debug__
profile,model,name,*resume=sys.argv[1:]
assert len(resume) <= 1
home=P(__file__).resolve().parent
assert all(re.fullmatch(r'[0-9A-Za-z][A-Za-z0-9_.-]*',s) for s in [profile,name,*resume])
source=home/profile
iso=source/'tty.iso'
info=json.loads((source/'READY.json').read_text())
digest=lambda b:hashlib.sha256(b).hexdigest()
assert info['iso']==digest(iso.read_bytes())
out=home/name
out.mkdir()
os.chdir(out)
hashes={'/kernel':info['kernel'],'/root.hfs':info['image'],'/boot/grub/grub.cfg':digest((source/'grub.cfg').read_bytes())}
assert hashes['/kernel']=='574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de'
for path,expected in hashes.items():
    output=subprocess.check_output(['xorriso','-indev',str(iso),'-find',path,'-exec','report_lba'],stderr=subprocess.STDOUT)
    lba,=re.findall(rb'File data lba:\s+0\s*,\s*(\d+)\s*,\s*\d+\s*,\s*(\d+)',output)
    with iso.open('rb') as f:
        f.seek(2048*int(lba[0]))
        actual=digest(f.read(int(lba[1])))
    print(path,actual,flush=True)
    assert actual==expected
cpu,machine={'intel':('Broadwell-v2','pc'),'amd':('EPYC-Milan-v1','pc-i440fx-7.1')}[model]
argv=['qemu-system-x86_64','-machine',machine+',accel=tcg','-cpu',cpu,'-smp','1','-m','512','-cdrom',str(iso),'-boot','d','-display','none','-vga','std','-serial','stdio','-monitor','none','-nic','none','-no-reboot','-qmp','unix:qmp.sock,server=on,wait=off']
if resume:
    prior=home/resume[0]
    before=json.loads((prior/'RESULT.json').read_text())
    assert before['iso']==info['iso'] and before['qemu']==argv
    assert before['qemu_exit']==0 and before['migration']['status']=='completed'
    assert before['state_sha256']==digest((prior/'state.bin').read_bytes())
    argv+=['-incoming','file:'+str(prior/'state.bin')]
nonce=secrets.token_hex(5)
cmds=['id','cat /motd','echo "tty '+nonce+'"','ls /bin','cd /bin','pwd','cat /missing','status','cat','exit']
if model=='amd': cmds[-1:-1]=['fbterm']
r={'kernel':info['kernel'],'image':info['image'],'iso':info['iso'],'qemu':argv,'nonce':nonce,'tx':[],'model':model}
def save():
    P('RESULT.json').write_text(json.dumps(r,indent=2)+'\n')
save()
data=b''
t=time.monotonic()
with open('serial.log','wb') as log,open('qemu.log','wb') as errors:
    proc=subprocess.Popen(argv,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=errors)
    q=socket.socket(socket.AF_UNIX)
    q.settimeout(3)
    try:
        while not P('qmp.sock').exists() and time.monotonic()-t<6:time.sleep(.02)
        q.connect('qmp.sock')
        monitor=q.makefile('rwb')
        assert 'QMP' in json.loads(monitor.readline())
        def call(c,a={}):
            monitor.write(json.dumps(dict(execute=c,arguments=a)).encode()+b'\n')
            monitor.flush()
            while True:
                msg=json.loads(monitor.readline())
                if 'return' in msg or 'error' in msg:return msg
        def checked(c,**a):
            reply=call(c,a)
            assert 'return' in reply,reply
            return reply['return']
        checked('qmp_capabilities')
        if resume:
            while time.monotonic()-t<12:
                status=checked('query-status')['status']
                if status in ('paused','running','prelaunch'): break
                time.sleep(.12)
            if status in ('paused','prelaunch'): checked('cont')
            assert checked('query-status')['running']
        def snap(label):
            raw=checked('human-monitor-command',**{'command-line':'info registers'})
            lines=[s for s in raw.splitlines() if s.startswith(('RIP=','CR0=','EFER='))]
            P(label+'-regs.txt').write_text('\n'.join(lines)+'\n')
            return ' '.join(lines)
        def tx(c):
            r['tx'].append(dict(wall_sec=round(time.monotonic()-t,3),rx=len(data),command=c))
            save()
            for ch in (c if c=='\x04' else c+'\n').encode():
                proc.stdin.write(bytes([ch]))
                proc.stdin.flush()
                time.sleep(.021)
        ix=0
        checked_early=False
        halted=False
        while time.monotonic()-t<72 and proc.poll() is None and len(data)<3000000:
            age=time.monotonic()-t
            if not checked_early and age>=14:
                checked_early=True
                regs=snap('early')
                if 'RIP=ffffff80008a2221 ' in regs or 'RIP=ffffff800078c3e0 ' in regs:
                    halted=True
                    break
            if age>=59 and not resume and not ix:break
            ready,_,_=select.select([proc.stdout],[],[],0.20)
            if not ready: continue
            b=os.read(proc.stdout.fileno(),8192)
            if not b:break
            log.write(b)
            log.flush()
            data+=b
            if b'DP361 session ended status ' in data and b'\n' in data.split(b'DP361 session ended status ')[-1]:break
            if data.count(b'dsh$ ')>ix and ix<len(cmds):
                tx(cmds[ix])
                ix+=1
                if cmds[ix-1]=='cat':
                    time.sleep(.35)
                    tx('from-stdin-'+nonce)
                    time.sleep(.2)
                    tx('\x04')
        if proc.poll() is None:
            snap('final')
            checked('screendump',filename='screen.ppm')
            if not resume and not halted and ix==0 and time.monotonic()-t>=58 and len(data)<3000000:
                checked('stop')
                assert not checked('query-status')['running']
                checked('migrate',uri='file:state.bin')
                while time.monotonic()-t<76:
                    m=checked('query-migrate')
                    if m.get('status') in ('completed','failed','cancelled'):break
                    time.sleep(.16)
                r['migration']=m
                assert m.get('status')=='completed',m
                r['state_sha256']=digest(P('state.bin').read_bytes())
                r['state_bytes']=P('state.bin').stat().st_size
            checked('quit')
    finally:
        q.close()
        if proc.poll() is None:
            try:proc.wait(timeout=1)
            except subprocess.TimeoutExpired:proc.terminate();proc.wait(timeout=2)
        r['qemu_exit']=proc.returncode
        r['seconds']=round(time.monotonic()-t,3)
        r['serial']=digest(data)
        r['status']='REVIEW_REQUIRED'
        save()
print(r)
print(data[-1500:])
