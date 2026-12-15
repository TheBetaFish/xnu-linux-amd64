import pathlib,subprocess,socket,json,time,hashlib,concurrent.futures
p=pathlib.Path(__file__).resolve().parent
ready=json.loads((p/'READY.json').read_text());assert hashlib.sha256((p/'probe.iso').read_bytes()).hexdigest()==ready['iso']
def run(name,cpu,machine):
 d=p/name;d.mkdir();cmd=['qemu-system-x86_64','-machine',machine+',accel=tcg','-cpu',cpu,'-smp','1','-m','512','-cdrom',str(p/'probe.iso'),'-boot','d','-display','none','-vga','std','-serial','file:serial.log','-monitor','none','-nic','none','-no-reboot','-qmp','unix:qmp.sock,server=on,wait=off'];r={'command':cmd,'kernel_sha256':ready['kernel'],'iso_sha256':ready['iso'],'captures':[],'budget_seconds':128};(d/'RUN.json').write_text(json.dumps(r,indent=2));t=time.monotonic();q=None
 with (d/'qemu.log').open('wb') as log:
  proc=subprocess.Popen(cmd,cwd=d,stdout=log,stderr=log)
  try:
   for _ in range(100):
    try:
     q=socket.socket(socket.AF_UNIX);q.settimeout(3);q.connect('/proc/'+str(proc.pid)+'/cwd/qmp.sock');break
    except OSError:
     q.close();q=None;time.sleep(.05)
   if q is None:
    # Unix socket length is bounded; use the process cwd-relative address via /proc.
    q=socket.socket(socket.AF_UNIX);q.settimeout(3);q.connect('/proc/'+str(proc.pid)+'/cwd/qmp.sock')
   stream=q.makefile('rwb');json.loads(stream.readline())
   def call(c,args=None):
    msg={'execute':c};msg.update({'arguments':args} if args else {});stream.write((json.dumps(msg)+'\n').encode());stream.flush()
    while True:
     z=json.loads(stream.readline());
     if 'return' in z or 'error' in z:return z
   assert 'return' in call('qmp_capabilities')
   for target in (12,90,105,120,126):
    while time.monotonic()-t<target and proc.poll() is None:time.sleep(.15)
    if proc.poll() is not None:break
    n=f'screen-{target:03d}';ret=call('screendump',{'filename':n+'.ppm'});regs=call('human-monitor-command',{'command-line':'info registers'});(d/(n+'-registers.txt')).write_text(regs.get('return',str(regs)));assert 'return' in ret,ret
    subprocess.run(['ffmpeg','-v','error','-i',n+'.ppm','-frames:v','1','-threads','1',n+'.png'],cwd=d,check=True,timeout=4)
    r['captures'].append({'seconds':round(time.monotonic()-t,2),'screen':n+'.png','sha256':hashlib.sha256((d/(n+'.png')).read_bytes()).hexdigest(),'registers':[x for x in regs.get('return','').splitlines() if 'CPL=' in x]});(d/'RESULT.json').write_text(json.dumps(r,indent=2));print(name,target,r['captures'][-1]['registers'],flush=True)
   r['observed_exit']=proc.poll()
   if proc.poll() is None:call('quit')
  except Exception as e:r['error']=repr(e)
  finally:
   if q:q.close()
   if proc.poll() is None:
    try:proc.wait(timeout=3)
    except subprocess.TimeoutExpired:proc.terminate();proc.wait(timeout=3)
   r['qemu_exit']=proc.returncode;r['status']='OBSERVATION_REVIEW_REQUIRED';(d/'RESULT.json').write_text(json.dumps(r,indent=2)+'\n')
 return r
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex:
 fs=[ex.submit(run,'intel','Broadwell-v2','pc'),ex.submit(run,'amd','EPYC-Milan-v1','pc-i440fx-7.1')]
 for f in fs:print(f.result()['status'],flush=True)
