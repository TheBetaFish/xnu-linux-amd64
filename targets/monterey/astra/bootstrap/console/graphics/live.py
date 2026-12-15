#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Foreground X11 client. No synthetic events or keystroke logs."""
from pathlib import Path
import os,subprocess,sys,time,select
base=Path(__file__).resolve().parent
sys.path.insert(0,str(base/'host'))
from wire import Adapter

def main():
    if not __debug__ or len(sys.argv)!=3 or sys.argv[1] not in ('intel','amd') or sys.argv[2] not in ('desktop','fbserial'):
        raise SystemExit('Use bash graphics/interactive.sh [intel|amd] [desktop|fbserial]')
    model,program=sys.argv[1:]
    cpu,machine={'intel':('Broadwell-v2','pc'),'amd':('EPYC-Milan-v1','pc-i440fx-7.1')}[model]
    iso=base/'wm1/medium/tty.iso'
    view=Adapter(False,record=False)
    proc=subprocess.Popen(['qemu-system-x86_64','-machine',machine+',accel=tcg','-cpu',cpu,
            '-smp','1','-m','512','-cdrom',str(iso),'-boot','d','-display','none','-vga','std',
            '-serial','stdio','-monitor','none','-nic','none','-no-reboot'],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def send(data):
        proc.stdin.write(data)
        proc.stdin.flush()
    def command(name):
        for ch in (name+'\n').encode():
            send(bytes((ch,)))
            time.sleep(.021)
    view.send=send
    deadline=time.monotonic()+300
    launched=exiting=False
    print('Standalone Darwin DP361. Waiting for the guest to start...',flush=True)
    try:
        while proc.poll() is None and time.monotonic()<deadline:
            if not select.select([proc.stdout],[],[],.25)[0]: continue
            packet=os.read(proc.stdout.fileno(),8192)
            if not packet: break
            view.buffer+=packet
            if len(view.buffer)>65536: raise RuntimeError("oversized guest record")
            while b'\n' in view.buffer:
                line,view.buffer=view.buffer.split(b'\n',1)
                line=line.strip(b'\r')
                if line.startswith(b'@MODE '):
                    print('X11 display ready. Type exit in Terminal and q in Files. Ctrl-C in this launcher stops QEMU.',flush=True)
                    deadline=time.monotonic()+1800
                view.exchange(line)
                if exiting and line==b'DP361 session ended status 0':
                    print('Darwin session ended cleanly.',flush=True)
                    return 0
            if b'dsh$ ' in view.buffer:
                if not launched:
                    command(program)
                    launched=True
                elif view.closing and not exiting:
                    command('exit')
                    exiting=True
                elif launched and not view.display and not exiting and b'error ' in packet:
                    raise RuntimeError('Darwin client did not start')
        raise RuntimeError('guest stopped or session limit exceeded')
    finally:
        if view.display: view.display.close()
        if proc.poll() is None:
            proc.terminate()
            try: proc.wait(timeout=4)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
if __name__=='__main__':
    try: sys.exit(main())
    except KeyboardInterrupt: sys.exit(130)
