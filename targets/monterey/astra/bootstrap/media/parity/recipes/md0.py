# SPDX-License-Identifier: GPL-2.0-only
# Adapted from recovery-runtime service/tests/lifetime.py. Socket adapter only.
from common import *
import socket
service=k.parents[1]/'recovery-runtime-20261212/service'
out=e/'md0';out.mkdir(exist_ok=True)
(out/'reader.inode').touch(exist_ok=True)
reader=service/'out/reader-test'
check(reader,'cedfc305bd8582778db8914b24c83b94bbca5ac1d999c9355f084c2cdb614a7b')
raw=pkg/'inputs/opt/xnulinux/root.hfs'
check(raw,hfs)
run(out,'reader-source',['sha256sum','--strict','-c','out/sources.sha256','out/programs.sha256'],service)
program=service/'out/rootd';check(pkg/'inputs/opt/xnulinux/rootd',H(program))
seq=0
def rpc(op,count=0,off=0,key=bytes(32),extra=b''):
    global seq
    seq+=1
    request=struct.pack('<Q8sIIQ32s',seq,b'XNUMD001',op,count,off,key)+extra
    assert sock.send(request)==len(request)
    answer,_,flags,_=sock.recvmsg(16328)
    assert not flags & socket.MSG_TRUNC and answer[:8]==request[:8]
    return answer[8:]
size=raw.stat().st_size
tag=bytes.fromhex(hfs)
chunk=16384-64-56
sock,peer=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET)
parent,ready=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET)
with sock,peer,parent,ready,(out/'adapter.log').open('w') as log:
    sock.settimeout(6);parent.settimeout(6)
    cmd=[reader,'--ready-fd',str(ready.fileno()),'raw',raw,hfs]
    write(out/'command.json',dict(argv=cmd,cwd=out,transport='socketpair'))
    proc=sp.Popen(cmd,pass_fds=(ready.fileno(),),cwd=out,stdin=peer,stderr=log)
    peer.close();ready.close()
    try:
        assert parent.recv(8)==b'R' and parent.recv(8)==b'' and proc.poll() is None
        assert rpc(1)==struct.pack('<8sQ32s',b'XNUMD001',size,tag)
        assert not rpc(2,1,0,bytes.fromhex(oldroot))
        assert not rpc(2,2,size-1,tag)
        assert not rpc(3) and not rpc(4,1,0,tag,b'x')
        reconstructed=out/'readback.hfs'
        with reconstructed.open('wb') as f:
            for off in range(0,size,chunk):
                want=min(chunk,size-off);reply=rpc(2,want,off,tag)
                assert len(reply)==want
                f.write(reply)
        sock.shutdown(socket.SHUT_WR)
        assert proc.wait(timeout=6)==0 and sock.recv(32)==b''
    finally:
        if proc.poll() is None:proc.terminate();proc.wait(timeout=3)
check(reconstructed,hfs);check(raw,hfs)
print('PASS read-only XNUMD001 via existing socket adapter',seq-5,'reads',size,'bytes',H(reconstructed))
print('Stale digest, overrun, COW discovery and write refused. No device opened.')
tool=root/'research/m1.5/full-kernel-build-2026-11-25/hfs-file-read-01/xpwn-build/hfsplus'
run(out,'fsck',['fsck.hfsplus','-fn',reconstructed],out)
for target,pin in read(media/'READY.json')['members'].items():
    name=P(target).name
    run(out,'extract-'+name,[tool,reconstructed,'extract',target,out/name],out)
    check(out/name,pin);print(target,pin)
check(reconstructed,hfs)

