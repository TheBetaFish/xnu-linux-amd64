#!/usr/bin/env python3
"""Exercise the manual I/O loop using an isolated Xvfb and the measured guest snapshot."""
import json,hashlib,time,os,sys,socket,subprocess
from pathlib import Path as P
import live, wire
from decode import decode
assert __debug__
home=P(__file__).resolve().parent
pre=home/'wm1/first'
record=json.loads((pre/'RESULT.json').read_text())
assert record['state_sha256']==hashlib.sha256((pre/'state.bin').read_bytes()).hexdigest()
assert record['iso']==hashlib.sha256((home/'wm1/medium/tty.iso').read_bytes()).hexdigest()
real=subprocess.Popen
def resume(argv,**kw):
    assert argv==record['qemu'][:-2]
    p=real(record['qemu']+['-incoming','file:'+str(pre/'state.bin')],**kw)
    try:
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(5)
            for _ in range(200):
                if P('qmp.sock').exists():break
                time.sleep(.01)
            s.connect('qmp.sock')
            f=s.makefile('rwb')
            assert 'QMP' in json.loads(f.readline())
            def call(name):
                f.write(json.dumps({'execute':name}).encode()+b'\n')
                f.flush()
                while True:
                    msg=json.loads(f.readline())
                    if 'return' in msg:return msg['return']
                    assert 'error' not in msg,msg
            call('qmp_capabilities')
            for _ in range(120):
                status=call('query-status')['status']
                if status in ('paused','running','prelaunch'):break
                time.sleep(.05)
            if status!='running':call('cont')
            assert call('query-status')['running']
            f.close()
        return p
    except BaseException:
        p.terminate();p.wait(timeout=3);raise
class Probe(wire.Screen):
    count=0
    idle=0
    def blit(self,*a):
        super().blit(*a)
        self.idle=0
    def poll(self):
        events=super().poll()
        if events:self.idle=0
        self.idle+=1
        if self.idle==10:
            tag='view'+str(Probe.count)+'.ppm'
            self.capture(tag)
            j=decode(tag)
            text='\n'.join(j['rows'])
            print('capture',tag,j['ppm_sha256'],flush=True)
            if Probe.count==0:
                assert 'dsh$' in text
                self.key(60,True); self.key(60,False)
            elif Probe.count==1:
                assert 'files>' in text
                self.type_text('bin\r')
            elif Probe.count==2:
                assert 'deskfb' in text and 'desktop' in text and 'dsh' in text
                self.type_text('q\r')
            elif Probe.count==3:
                assert 'dsh$' in text and 'files>' not in text
                self.button(1,True,261,6);self.button(1,False,261,6)
            elif Probe.count==4:
                assert 'files>' in text and 'probe.txt' in text and '6' in j['rows'][6],j['rows']
                self.type_text('q\r')
            elif Probe.count==5:
                assert 'dsh$' in text
                self.type_text('exit\r')
            else:raise AssertionError('session still active')
            Probe.count+=1
            self.idle=0
        return events
wire.Screen=Probe
subprocess.Popen=resume
sys.argv=['live.py','intel','desktop']
assert live.main()==0 and Probe.count==6 and not P('events.jsonl').exists()
print('PASS 6 real screens, F2 focus, /bin, q, menu relaunch PID 6, q, exit. No adapter log.')
