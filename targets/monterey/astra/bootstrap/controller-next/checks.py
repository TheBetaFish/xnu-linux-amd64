# SPDX-License-Identifier: GPL-2.0-only
# Offline binding and refusal checks. No live state path or device access.
import ctypes as C
import errno, os, runpy, struct, sys
from pathlib import Path

out=Path(sys.argv[1]).resolve()
t=runpy.run_path(str(out/"terminal.py"))
def refused(fn, *args):
    try:
        fn(*args)
    except RuntimeError:
        return
    raise AssertionError("bad binding accepted")
n = struct.pack("<III",4,20,3) + b"GNU\0" + bytes(range(20))
assert t["note"](n) == bytes(range(20)).hex()
for data in (b"", n[:-1], n+n, b"missing"):
    refused(t["note"], data)
for state in (b"running\n",b"submitted 012\n",b"submitted 0000000000000000\n",b"submitted fedcfedcfedcfedc\nstop\n"):
    refused(t["grant_id"], state)
assert t["grant_id"](b"stopped\n") is None
for name in (b"submitted", b"draining"):
    assert t["grant_id"](name+b" 0000aabbccddeeff\n")==b"0000aabbccddeeff"
t["verify"](out/"md0.so", t["PINS"]["md0.so"])
refused(t["verify"],out/"md0.so","0"*64)
refused(t["run"],"ignored","abc","xyz","unknown","1","256")
lib=t["library"](out/"md0.so")
s=t["Session"]()
args=b"rd=md0 serial=3"
for auto, command in ((1,args),(0,b"rd=md0 serial=3 rd=md0"),(0,b"rd=md0 xnucow=1")):
    assert lib.md0_deferred_begin(s,b"/no-reader",b"raw",b"missing",b"none",auto,command,1000)==-errno.EINVAL and s.pid==0
assert lib.md0_deferred_begin(s,os.fsencode(out/"absent"),b"raw",b"missing",b"none",0,args,1000)<0
assert not s.pid
print("ELF note binding, malformed grants, digest, mode, missing reader and join checks passed")
print("No live provider, module, device, submission, Darwin task or terminal execution")

# Simulate a filtered child submission against an absent reader. The child
# sees EOF on its gate. No sysfs access is reachable on this branch.
fd = os.open(out/"terminal.py", os.O_RDONLY)
try:
    refused(t["submit"],fd,lib,s)
finally:
    os.close(fd)
try:
    os.waitpid(-1, os.WNOHANG)
except ChildProcessError:
    pass
else:
    raise AssertionError("unreaped child")
print("Submission gate refused an absent reader. Both children accounted for.")

import socket, time, select
t["verify"](out/"console.py", t["PINS"]["console.py"])
pump = runpy.run_path(str(out/"console.py"))["pump"]
# Exercise the real Python relay with a full nonblocking channel. A
# disconnect behind pending bytes must not wait for POLLOUT.
for case in ("queued", "remote", "stdin"):
    a,b=socket.socketpair()
    rd,wr=os.pipe()
    if case=="queued":
        a.setblocking(False)
        try:
            while True:
                a.send(b"X"*4096)
        except BlockingIOError:
            pass
        os.write(wr, b"Y"*4096+b"\x1d")
    elif case=="remote":
        b.close()
    else:
        os.close(wr)
    assert pump(a.fileno(),rd,1)==(0 if case=="remote" else 125)
    a.close()
    b.close()
    os.close(rd)
    if case!="stdin": os.close(wr)
print("Kernel channel EOF distinguished from stdin EOF and Ctrl-] behind queued data")
for initial in ((1,False), (0,True), (2,False), (3,False)):
    ok,deadline=t["closing"](*initial,None)
    assert not ok and time.monotonic() < deadline
    assert t["closing"](3,True,deadline)[0]
    refused(t["closing"],*initial,0.1)
refused(t["closing"],3,True,0.1)
for status in (0,1,125):
    pid=os.fork()
    if not pid: os._exit(status)
    fd=os.pidfd_open(pid)
    assert select.select([fd],[],[],1)[0]
    if status: refused(t["joined"],pid)
    else: assert t["joined"](pid)
    assert os.waitpid(pid,0)[1]==status<<8
    os.close(fd)
print("Four join orders, late and incomplete joins, clean and failed child wait/reap verified")
