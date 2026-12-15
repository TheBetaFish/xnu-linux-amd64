#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Qualify both desktop sessions against captured XCB pixels and actual input."""
import hashlib, json, sys, re, struct
from pathlib import Path as P
d=P(__file__).resolve().parent
sys.path.insert(0,str(d/'host'))
from decode import decode
assert __debug__
def sha(f): return hashlib.sha256(f.read_bytes()).hexdigest()
def read(f):return json.loads(f.read_text())
name=sys.argv[1] if len(sys.argv)>1 else 'wm1'
assert name.isalnum()
out=d/name
info=read(out/'medium/READY.json')
assert info['iso']==sha(out/'medium/tty.iso')
assert info['image']==sha(out/'medium/root.hfs')
assert info['kernel']==read(d.parent/'tty/darwin/READY.json')['kernel']
assert not info['apple_launchd']
for filename,pin in info['members'].items():
    assert sha(out/'medium'/('readback-'+P(filename).name))==pin
def review(model,boot,run):
    src=out/boot
    r=out/run
    before,session=[read(p/'RESULT.json') for p in (src,r)]
    assert before['state_sha256']==sha(src/'state.bin')
    assert before['migration']['status']=='completed'
    for p,s in ((src,before),(r,session)):
        assert s['model']==model and s['serial']==sha(p/'serial.log') and s['qemu_exit']==0
        assert s['iso']==info['iso'] and s['kernel']==info['kernel'] and s['image']==info['image']
        assert ['Broadwell-v2','EPYC-Milan-v1'][model=='amd'] in s['qemu']
    assert session['qemu'][:-2]==before['qemu']
    assert session['qemu'][-2]=='-incoming'
    recorded=P(before['qemu'][before['qemu'].index('-cdrom')+1])
    assert recorded.parts[-4:]==('graphics',out.name,'medium','tty.iso')
    assert session['qemu'][-1]=='file:'+str(recorded.parents[1]/boot/'state.bin')
    assert [i['command'] for i in session['tx']]==['desktop','exit']
    assert session['graphical_session_closed'] and session['stage']==7
    serial=(src/'serial.log').read_bytes()+(r/'serial.log').read_bytes()
    for needle in [b'Darwin Kernel Version 21.6.0',b'DP361 PID1 Mach IPC roundtrip complete',b'PTY /dev/ttys000',b'@MODE 640 400',b'@CLOSE 0',b'DP361 session ended status 0']:
        assert needle in serial,needle
    assert b'panic(cpu' not in serial
    events=[json.loads(line) for line in (r/'events.jsonl').read_text().splitlines()]
    captures=[e for e in events if 'capture' in e]
    assert [e['input_stage'] for e in events if 'input_stage' in e]==list(range(7))
    assert events[-1]['close']=='@CLOSE 0'
    assert events[-1]['tiles']==session['tiles']==serial.count(b'@B')
    input_packets=[e['events'] for e in events if e.get('events')]
    assert all(len(p)<=8 and p[-1]==[0,0,0] for p in input_packets)
    presses=[k for p in input_packets for t,k,v in p if t==1 and v==1]
    assert presses==[23,32,28,272,50,24,20,32,28,272,25,17,32,28,18,45,23,20,28,28,16,28],presses
    expected=['windows','shell','raised','opened','refocus','directory','remaining']
    assert [e['capture'] for e in captures]==[n+'.ppm' for n in expected]
    for e in events:
        if 'events' in e:
            assert e['sent']==b''.join(struct.pack('<HHi',*a) for a in e['events']).hex()
    screen={}
    # Recreate the exact X11 colors from the archived raw guest records only.
    raw=serial.replace(b'\r',b'').splitlines()
    stream=[line for line in raw if line.startswith(b'@B')]
    assert len(stream)==session['tiles']
    rgb=bytearray(b'\x10\x1a\x25'*640*400)
    samples={e['tiles']:e['capture'] for e in captures}
    assert len(samples)==7
    for number,line in enumerate(stream,1):
        assert re.fullmatch(rb'@B[0-9a-f]+',line)
        x,y,w=int(line[2:5],16),int(line[5:8],16),int(line[8:10],16)
        packed=bytes.fromhex(line[10:].decode())
        assert not x%8 and not w%8 and not y%16 and x+w<=640 and y+16<=400 and 0<w<=120 and len(packed)==w*2
        for column,bits in enumerate(packed):
            row,dx=divmod(8*column,w)
            start=((y+row)*640+x+dx)*3
            rgb[start:start+24]=b''.join(b'\xd3\xf1\xee' if (bits>>b)&1 else b'\x10\x1a\x25' for b in range(8))
        if number in samples:
            assert (r/samples[number]).read_bytes()==b'P6\n640 400\n255\n'+rgb

    for name,e in zip(expected,captures):
        j=decode(r/e['capture'])
        assert j['matched_cells']==2000 and j['pixels_sha256']==e['sha'] and e['different']==0
        screen[name]=j
    def lines(name):return screen[name]['rows']
    def visible(name):return '\n'.join(lines(name))
    assert 'dsh$' in visible('windows') and 'dsh$ id' in visible('shell')
    assert 'uid=0 pid=6 ppid=5 fg=5 tty=52x15 canonical' in visible('shell')
    assert 'Terminal' in lines('shell')[2] and '5' in lines('shell')[2]
    assert '4' in lines('shell')[6] and [24,6] not in screen['shell']['inverted_xy']
    assert lines('raised')[4].index('- Files ')==18 and [18,4] in screen['raised']['inverted_xy']
    assert 'files>' in visible('raised') and 'files> motd' not in visible('raised')
    for n in ['opened','remaining']:
        s=visible(n)
        for token in ['files> motd','[dir]  bin','probe.txt','Monterey DP361. This text came from a file on th','e HFS+ root.','Enter back  q quit']:
            assert token in s,token
    assert 'dsh$ id' in visible('refocus') and 'dsh$ pwd' not in visible('refocus')
    assert [2,2] in screen['refocus']['inverted_xy'] and [18,4] not in screen['refocus']['inverted_xy']
    assert 'dsh$ pwd' in lines('directory')[8] and lines('directory')[9].startswith('  |/ ')
    assert 'dsh$' not in visible('remaining') and ' Files ' in lines('remaining')[4]
    assert [18,4] in screen['remaining']['inverted_xy']
    return dict(boot=boot,run=run,model=model,serial=session['serial'],status='PASS',tiles=session['tiles'],
        matched_cells=sum(j['matched_cells'] for j in screen.values()),key_presses=len(presses)-2,mouse_presses=2,
        pid={'files':4,'terminal':5,'id':6},images={k:v['ppm_sha256'] for k,v in screen.items()},
        text={k:v['rows'] for k,v in screen.items()},input='XCB scripted, serial development bridge',close=0)
reports=[review(*a) for a in [('intel','first','intel1'),('amd','milan','amd1')]]
assert reports[0]['images']==reports[1]['images']
print(json.dumps(dict(iso=info['iso'],sessions=reports,scope='standalone DP361 only'),indent=2))
