# SPDX-License-Identifier: GPL-2.0-only
import time, struct, hashlib, json
from pathlib import Path as P
from screen import Screen
t=time.monotonic()
def digest(p):return hashlib.sha256(p).hexdigest()
class Adapter:
    def __init__(self, automated, record=True):
        self.automated=automated
        self.frame=bytearray(640*400)
        self.buffer=b''
        self.stage=-1
        self.display=None
        self.moves=0
        self.tiles=0
        self.pending=[]
        self.sent=[]
        self.idle=0
        self.closing=False
        self.trace=open('events.jsonl','x') if record else None
    def log(self,**kw):
        if self.trace is None: return
        print(json.dumps(dict(sec=round(time.monotonic()-t,4),tiles=self.tiles,**kw)),file=self.trace,flush=True)
    def tile(self,line):
        x,y,w=[int(line[a:b],16) for a,b in [(2,5),(5,8),(8,10)]]
        bits=bytes.fromhex(line[10:].decode())
        assert 0<w<=120 and not w%8 and len(bits)==2*w and x+w<=640 and y+16<=400 and not (y%16)
        self.display.blit(x,y,w,16,bits)
        for i in range(w*16):
            self.frame[(y+i//w)*640+x+i%w]=(bits[i//8]>>(i%8))&1
        self.idle=0
        self.tiles+=1
    def capture(self,label):
        name=label+'.ppm'
        time.sleep(.1)
        self.display.capture(name)
        pix=P(name).read_bytes().split(b'\n',3)[-1]
        colors=(b'\x10\x1a\x25', b'\xd3\xf1\xee')
        expected=b''.join(colors[c] for c in self.frame)
        changed=sum(x!=y for x,y in zip(expected,pix))
        self.log(capture=name,different=changed,white=sum(self.frame),sha=digest(pix))
        assert len(expected)==len(pix) and changed==0 and sum(self.frame)>200
    def exchange(self,line):
        if line==b'@MODE 640 400 101a25 d3f1ee':
            assert not self.display
            self.display=Screen()
            self.display.mode()
            if self.trace is not None: self.display.wait_window()
            self.stage=0
            self.log(mode='640x400')
        elif line.startswith(b'@B') and self.display:
            self.tile(line)
        elif line==b'@P' and self.display:
            ev=list(self.display.poll())
            if not ev:
                self.idle+=1
            else:
                self.idle=0
            if self.automated and self.tiles>3 and self.idle>=6:
                if self.stage==0:
                    self.capture('prompt')
                    self.display.type_text('id\r')
                elif self.stage==1:
                    self.capture('identity')
                    self.display.type_text('cat /motd\r')
                elif self.stage==2:
                    self.capture('motd')
                    self.display.move(9,7)
                    self.display.button(1,True,9,7)
                    self.display.move(114,7)
                    self.display.button(1,False,114,7)
                elif self.stage==3:
                    self.capture('selected')
                    self.display.type_text('exit\r')
                self.log(input_stage=self.stage)
                self.stage+=1
                self.idle=0
            ans=b''.join(struct.pack('<HHi',*e) for e in ev).hex().encode()+b'\n'
            self.log(events=ev,sent=ans.decode().strip())
            for b in ans:
                self.send(bytes((b,)))
                if len(ans)>1: time.sleep(.005)
        elif line.startswith(b'@CLOSE '):
            self.log(close=line.decode())
            assert line==b'@CLOSE 0'
            self.display.close()
            self.display=None
            self.closing=True
