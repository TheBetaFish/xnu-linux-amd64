# SPDX-License-Identifier: GPL-2.0-only
"""Two foreground md0 reader lifetimes. No activation or real FKI device."""
import contextlib
import fcntl
import hashlib
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys

if not __debug__:
    raise RuntimeError("checks require assertions")
image = Path(sys.argv[1]).resolve(strict=True)
digest = sys.argv[2]
assert image.stat().st_size == 8 * 1024 * 1024
assert hashlib.sha256(image.read_bytes()).hexdigest() == digest
view = sys.argv[3] == "display"
program = "./display-test" if view else "./reader-test"
print("executable", program)
lock = Path("reader.inode")
lock.touch(exist_ok=True)
offset = 4091
with image.open("rb") as f:
    f.seek(offset)
    base = f.read(32)
changed = bytes(c ^ 0xa5 for c in base)
empty = bytes(32)
seq = 0

def rpc(s, op, key=empty, data=b""):
    global seq
    seq += 1
    count, off = (len(base), offset) if op in (2,4) else (0,0)
    packet = struct.pack("<Q8sIIQ32s", seq, b"XNUMD001", op, count, off, key) + data
    assert s.send(packet) == len(packet)
    answer, _, flags, _ = s.recvmsg(16328)
    assert not flags & socket.MSG_TRUNC and answer[:8] == packet[:8]
    print("wire", seq, "op", op, "request", len(packet), "reply", len(answer))
    return answer[8:]

@contextlib.contextmanager
def reader(label, *, status=0, mode="raw-cow", pin=digest, invalid=None,
           fault=None, closed=False, legacy=False, kind=socket.SOCK_SEQPACKET, other=False):
    print("case", label)
    a, b = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    parent, child = socket.socketpair(socket.AF_UNIX, kind)
    with a, b, parent, child:
        for c in (a, parent):
            c.settimeout(4)
        if closed:
            parent.close()
        fd = str(child.fileno()) if invalid is None else invalid
        opts = [] if legacy else ["--ready-fd", fd]
        env = dict(os.environ)
        for k in ("BAD_TYPE", "FAIL_OPEN"):
            env.pop(k, None)
        if fault:
            env[fault] = "1"
        if fault == "NO_DISPLAY":
            env.pop("DISPLAY", None)
        exe = ("./reader-test" if view else "./display-test") if other else program
        args = [exe, *opts, mode]
        if mode != "display-only":
            args += [str(image), pin]
        p = subprocess.Popen(args, stdin=b, stderr=subprocess.PIPE, env=env,
                             pass_fds=() if legacy else (child.fileno(),))
        b.close()
        child.close()
        try:
            if not closed and not legacy:
                notice = parent.recv(8)
                assert notice == (b"" if status else b"R"), (label,notice)
                print("notification", repr(notice))
                if not status:
                    assert parent.recv(8) == b"" and p.poll() is None
                    try:
                        with lock.open("r+b") as check:
                            fcntl.flock(check, fcntl.LOCK_EX | fcntl.LOCK_NB)
                    except BlockingIOError:
                        print("claim held after notification")
                    else:
                        raise AssertionError("notification without reader claim")
            yield a
            if not status:
                a.shutdown(socket.SHUT_WR)
            err = p.communicate(timeout=4)[1]
            print(err.decode(), end="")
            print("exit", p.returncode)
            assert p.returncode == status, (label, p.returncode)
            assert (b"adapter: read -ESHUTDOWN" in err) == (status == 0)
            assert (b"adapter: open" in err) == (status != 2 and pin == digest and fault != "NO_DISPLAY")
            if label.startswith("competitor"):
                assert b"cannot claim sole" in err
            if legacy:
                if mode == "display-only":
                    assert b"ABI 9 display ready" in err
                elif view:
                    assert b"ABI 9 display + read-only md0 ready" in err
                else:
                    assert b"raw md0 ready on" in err
            if fault == "NO_DISPLAY":
                assert b"Need X11" in err
            assert a.recv(32) == b""
        finally:
            if p.poll() is None:
                p.kill()
                p.wait(timeout=2)

def no_reader(label, **kwargs):
    with reader(label, **kwargs):
        pass

for bad in ("", "2", "-1", "+3", "3x", " 4", "2147483648", "9"*80, "999999"):
    no_reader("invalid fd " + repr(bad), invalid=bad, status=2)
no_reader("stream socket", kind=socket.SOCK_STREAM, status=2)
no_reader("wrong medium hash", pin="0"*64, status=1)
no_reader("provider closed", fault="FAIL_OPEN", status=1)
no_reader("not character device", fault="BAD_TYPE", status=1)
no_reader("notification peer died", closed=True, status=1)
if view:
    no_reader("display offline", fault="NO_DISPLAY", status=1)
    no_reader("no readiness for display-only", mode="display-only", status=2)
    with reader("display-only legacy", legacy=True, mode="display-only") as s:
        assert not rpc(s,1) and not rpc(s,3)
with reader("read-only notification", mode="raw") as s:
    assert rpc(s,1) == struct.pack("<8sQ", b"XNUMD001", image.stat().st_size) + bytes.fromhex(digest)
    assert not rpc(s,4,bytes.fromhex(digest),changed)
    assert rpc(s,2,bytes.fromhex(digest)) == base
old = None
for generation in (1, 2):
    with reader(f"reader {generation}") as s:
        if not old:
            no_reader("competitor", status=1)
            no_reader("competitor other launcher", other=True, status=1)
        info = rpc(s,3)
        tag, size, key = struct.unpack("<8sQ32s", info)
        assert tag == b"XNUMD001" and size == image.stat().st_size
        assert key not in (empty, bytes.fromhex(digest), old)
        print("COW identity SHA256", hashlib.sha256(key).hexdigest())
        if old:
            assert not rpc(s,2,old)
            assert not rpc(s,4,old,changed)
            print("previous reader id rejected for read and write")
        assert rpc(s,2,key) == base and not rpc(s,1)
        assert rpc(s,4,key,changed) == struct.pack("<Q",len(base))
        assert rpc(s,3) == info
        assert rpc(s,2,key) == changed
        print("fresh original bytes, cross-page RAM write, repeat INFO and readback confirmed")
        old = key
    with lock.open("r+b") as f:
        fcntl.flock(f,fcntl.LOCK_EX | fcntl.LOCK_NB)
    assert hashlib.sha256(image.read_bytes()).hexdigest() == digest
    print("reader reaped, claim released, base hash unchanged")
with reader("legacy CLI", legacy=True, mode="raw") as s:
    info = rpc(s,1)
    assert info == struct.pack("<8sQ", b"XNUMD001", image.stat().st_size) + bytes.fromhex(digest)
    assert rpc(s,2,bytes.fromhex(digest)) == base
print("PASS process reader only. Two COW lifetimes, no FKI, XNU, mount or PID 1.")
