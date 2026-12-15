#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Correlate the original guest serial stream with QEMU stdin and signed inputs.
import hashlib,json,re,sys
from pathlib import Path as P
assert __debug__
home=P(__file__).resolve().parent
src=home/sys.argv[1]
iso=json.loads((src/'READY.json').read_text())
sha=lambda f:hashlib.sha256(P(f).read_bytes()).hexdigest()
assert iso['kernel']=='574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de'
assert iso['iso']==sha(src/'tty.iso') and iso['image']==sha(src/'root.hfs')
assert iso['inputs']==sha(src/'inputs.json')
for path,expected in iso['members'].items():
    name=P(path).name
    assert sha(src/('readback-'+name))==expected
    if path.startswith(('/sbin/','/bin/')):
        assert sha(src/name/'init')==expected
        static=json.loads((src/name/'STATIC.json').read_text())
        assert expected==static['signed_sha256']
        assert static['code_slots_verified']>=1 and all((s['initial_protection']&6)!=6 for s in static['segments'])
guest=b''
history=[]
for folder in sys.argv[2:]:
    log=home/folder
    result=json.loads((log/'RESULT.json').read_text())
    for key in ('iso','kernel','image'): assert result[key]==iso[key]
    assert result['serial']==sha(log/'serial.log')
    if history:
        assert result['qemu'][-1]=='file:'+str(home/history[-1]['folder']/'state.bin')
        prev=home/history[-1]['folder']
        old=json.loads((prev/'RESULT.json').read_text())
        assert old['state_sha256']==sha(prev/'state.bin')
        assert old['migration']['status']=='completed'
        assert result['model']==old['model']
    assert result['qemu_exit']==0 and '-icount' not in result['qemu']
    history.append(dict(folder=folder,result=sha(log/'RESULT.json'),serial=result['serial']))
    data=(log/'serial.log').read_bytes()
    guest+=data
tx=result['tx']
nonce=result['nonce'].encode()
rx=[data[row['rx']:tx[i+1]['rx'] if i+1<len(tx) else len(data)].replace(b'\r',b'') for i,row in enumerate(tx)]
cmd=[x['command'] for x in tx]
def received(command):
    return rx[cmd.index(command)] if command in cmd else b''
# Input, line discipline echo and child writes can be drained in a single
# pipe read after EOT. Check the entire cat interval up to the next prompt.
stream=b''
if 'cat' in cmd and 'exit' in cmd:
    stop=cmd.index('fbterm') if 'fbterm' in cmd else cmd.index('exit')
    stream=data[tx[cmd.index('cat')]['rx']:tx[stop]['rx']].replace(b'\r',b'')
pid=re.search(rb'uid=(\d+) pid=(\d+) ppid=(\d+) fg=(\d+) tty=(\d+)x(\d+) canonical stdin stdout stderr',received('id'))
observed=list(map(int,pid.groups())) if pid else []
root=(src/'motd').read_bytes()
checks={
 'mounted_hfs':b'hfs: mounted XNULROOT on device b(1, 0)' in guest,
 'smep_and_smap':b'Supervisor Mode Execute Protection enabled' in guest and b'Supervisor Mode Access Protection enabled' in guest,
 'pid1_self_check_and_mach_message':b'DP361 PID1 Mach IPC roundtrip complete' in guest,
 'ptmx_replica':bool(re.search(rb'PTY /dev/ttys\d+',guest)),
 'foreground_pty_stdio':bool(pid and observed[0]==0 and observed[1]>observed[2]>1 and observed[2]==observed[3] and all(observed[-2:])),
 'shell_prompts':data.count(b'dsh$ ')>=10,
 'file_read':b'\n'+root in received('cat /motd'),
 'child_echo':b'\ntty '+nonce+b'\n' in received('echo "tty '+nonce.decode()+'"'),
 'directory':all(b'\n'+name.encode()+b'\n' in received('ls /bin') for name in ['cat','dsh','echo','id','pwd','ls']),
 'chdir_and_path':b'\n/bin\n' in received('pwd') and 'cd /bin' in cmd,
 'stderr':b'\n/missing error -2\n' in received('cat /missing'),
 'wait_status':b'\n1\n' in received('status'),
 'cat_stdin_and_stdout':b'from-stdin-'+nonce in [c.encode() for c in cmd] and stream.count(b'from-stdin-'+nonce+b'\n')>=2,
 'eof':b'dsh$ ' in stream and '\x04' in cmd,
 'exit_and_reap':b'DP361 session ended status 0\n' in received('exit'),
}
print(json.dumps(dict(scope='Standalone DP361 TCG only, custom development PID 1 and Darwin executables',
 model=result['model'],inputs=iso,history=history,commands=cmd,observed_uid_pid_ppid_fg_cols_rows=observed,
 checks=checks,fbterm_response=received('fbterm').decode(errors='replace'),all_observed=all(checks.values()),hosted=False,fusion=False,apple_launchd=False,desktop=False),indent=2))
sys.exit(0 if all(checks.values()) else 1)
