# SPDX-License-Identifier: GPL-2.0-only
# Offline child process supervision. Process pipe replaces the state attribute.
import ctypes as C
import os, runpy, sys, time, types
from pathlib import Path

out = Path(sys.argv[1]).resolve()
app = runpy.run_path(str(out/"terminal.py"))
supervise = app["supervise"]
lib = app["library"](out/"md0.so")
g = supervise.__globals__
g["termios"] = types.SimpleNamespace(tcgetattr=lambda _:(), tcsetattr=lambda *args:None, TCSANOW=0)
def after(delay, result=0):
    pid = os.fork()
    if pid == 0:
        time.sleep(delay)
        os._exit(result)
    return pid, os.pidfd_open(pid)

def run(reader, peer, worker, peer_code=0, reader_status=0, reject=False):
    child, pidfd = after(reader,reader_status)
    session = app["Session"](child,pidfd)
    stores = []
    g["STATE"] = types.SimpleNamespace(read_bytes=lambda:b"submitted 000000000000002a\n" if reject else b"stopped\n")
    g["store"] = stores.append
    g["submit"] = lambda *args: after(worker)
    def relay(*args):
        time.sleep(peer)
        return peer_code
    try:
        supervise(lib,session,-1,relay)
    except RuntimeError as exc:
        assert reject, exc
        assert stores == [b"stop 000000000000002a\n"], stores
    else:
        assert not reject and not stores
    finally:
        status = C.c_int()
        assert lib.md0_finish(session,500,C.byref(status)) == 0
        assert status.value == reader_status << 8
    try:
        os.waitpid(-1, os.WNOHANG)
    except ChildProcessError:
        return
    raise AssertionError("unexpected child")
run(.01,.03,.08)
run(.08,.01,.03)
run(.03,.08,.01)
run(.15,.01,.27,peer_code=125,reject=True)
run(.01,.15,.27,reader_status=1,reject=True)
run(.01,.02,1.30,reject=True)
print("Three orderly process joins with zero stop calls. Disconnect, reader failure and grace expiry each requested one matched stop. All children reaped.")
print("State, submitter, relay and termios are modeled. Real Linux child processes, waitid, pidfds, md0_watch, md0_finish. No device access.")
