#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
# OpenAI Codex GPT-6, 2026-12-12. Private DP361 foreground controller.
# One real loader submission. Never loads a module or relaxes provider checks.
import ctypes as C
import errno, hashlib, os, re, select, signal, stat, struct, sys, termios, time
from pathlib import Path

ARGS = "rd=md0 serial=3"
# Explicit private 21G83 selection. No retry on another medium or mode.
RECOVERY_ARGS = "rd=md0 xnucow=1 serial=3"
RECOVERY_MODE = b"recovery-cow"

def boot_args(media):
    return ARGS if media is None else RECOVERY_ARGS

# Profile, stamped exactly once by the owner stage (r112_profile.stamp_controller).
# An unstamped or unknown profile refuses before any loader action.
PROFILE = None
DEVELOPMENT = PROFILE == "development"
FIRMWARE = "xnu/kernel-x86_64.macho"
PARAMS = Path("/sys/module/xnu/parameters")
STATE = PARAMS / "state"
PINS = {
    "root.hfs": "0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2",
    "rootd": "e7e6da84e2d45c3d392a4aa08cbec8a809425e3602558ef135a440ab3d901ef5",
    "console.py": "0d59fa98b61ba5fc343944500c79e050a1408cd5e290601410c997ee8253e9b7",
    "md0.so": "8b3152b050df5db736e3a917c61fe1bbb41286ae8cefff7cfaf07d5233bf5304",
}
# Stamped only from the owner-built ELF by make-astra-media.py. An unstamped
# candidate cannot start Recovery. The development raw root keeps rootd.
RECOVERY_READER = "xnu-display-fb"
RECOVERY_READER_SHA256 = None
interrupts = (signal.SIGINT, signal.SIGHUP, signal.SIGTERM, signal.SIGQUIT, signal.SIGTSTP)
cancelled = False
# Submitter exit when the provider returned -ECANCELED for a revoked grant.
SUBMIT_CANCELLED = 3

def request_cancel(sig, frame):
    global cancelled
    cancelled = True

def kmsg(level, text):
    """One line in the kernel log, independent of the user terminal."""
    try:
        fd = os.open("/dev/kmsg", os.O_WRONLY | os.O_CLOEXEC)
        try:
            os.write(fd, f"<{level}>xnufusion: {text}\n".encode())
        finally:
            os.close(fd)
        return True
    except OSError:
        return False

def say(text):
    """One best-effort write. Never block grant handling or change the
    shared terminal's file status flags. Called even before console.py loads."""
    try:
        data = (text + "\n").encode()
        fd = os.open(os.ttyname(2), os.O_WRONLY | os.O_NOCTTY | os.O_NONBLOCK | os.O_CLOEXEC)
        try:
            return os.write(fd, data) == len(data)
        finally:
            os.close(fd)
    except (OSError, ValueError):
        return False

def status(text):
    """The one writer of a boot status line on the user terminal. The same
    line goes to the kernel log: a shared event for aligning the host's
    terminal timestamps with the Linux clock."""
    kmsg(5, text)
    say(text)

def require(condition, why):
    if not condition:
        raise RuntimeError(why)

def note(data):
    ids = []
    at = 0
    while at < len(data):
        require(at + 12 <= len(data), "incomplete ELF note")
        n, size, tag = struct.unpack_from("<III", data, at)
        at += 12
        name = data[at:at+n]
        at += (n + 3) & ~3
        if tag == 3 and name == b"GNU\0":
            ids.append(data[at:at+size].hex())
        at += (size + 3) & ~3
        require(at <= len(data), "truncated ELF note")
    require(len(ids) == 1 and len(ids[0]) == 40, "missing or ambiguous build ID")
    return ids[0]

def verify(path, pin):
    st = path.lstat()
    require(stat.S_ISREG(st.st_mode) and not (st.st_mode & 0o022), str(path))
    with path.open("rb") as f:
        require(hashlib.file_digest(f, "sha256").hexdigest() == pin, "mismatch " + str(path))

def verified_bytes(path, pin):
    """Read once and check the same bytes that will be used."""
    st = path.lstat()
    require(stat.S_ISREG(st.st_mode) and not (st.st_mode & 0o022), str(path))
    data = path.read_bytes()
    require(hashlib.sha256(data).hexdigest() == pin, "mismatch " + str(path))
    return data

def params(cpu, ram, media):
    expected = dict(image=FIRMWARE, bootargs=boot_args(media), autostart="0", state="stopped",
                    linux_cpu=str(cpu), ram_mb=str(ram), hostdisk_rw="0")
    for k, value in expected.items():
        require((PARAMS/k).read_bytes() == (value+"\n").encode(), "loader mismatch " + k)

class Session(C.Structure):
    _fields_ = [("pid", C.c_int), ("pidfd", C.c_int)]

def library(path):
    lib = C.CDLL(str(path))
    p, i, s = C.POINTER(Session), C.c_int, C.c_char_p
    lib.md0_deferred_begin.argtypes = (p,s,s,s,s,i,s,i)
    lib.md0_alive.argtypes = (p,)
    lib.md0_watch.argtypes = (p,i,i)
    lib.md0_finish.argtypes = (p,i,C.POINTER(i))
    return lib

def store(command):
    fd = os.open(STATE, os.O_WRONLY | os.O_CLOEXEC | os.O_NOFOLLOW)
    try:
        require(os.write(fd, command) == len(command), "short state write")
    finally:
        os.close(fd)

def loader_state(value):
    """Phase and grant of the loader state parameter. Phases are distinct."""
    if value == b"stopped\n":
        return "stopped", None
    m = re.fullmatch(rb"(submitted|draining) ([0-9a-f]{16})\n", value)
    require(m and int(m[2], 16), "invalid loader state")
    return m[1].decode(), m[2]

def submit(channel, lib, session):
    # The parent installs both pidfds before allowing any start write.
    rd, wr = os.pipe2(os.O_CLOEXEC)
    pid = os.fork()
    if not pid:
        os.close(wr)
        os.close(channel)
        try:
            if os.read(rd, 1) != b"S":
                os._exit(2)
            os.close(rd)
            store(b"start\n")
            os._exit(0)
        except OSError as exc:
            # A revoked grant ends the synchronous start with -ECANCELED.
            # Only the parent decides whether it had requested that stop.
            if exc.errno == errno.ECANCELED:
                os._exit(SUBMIT_CANCELLED)
            kmsg(3, f"FKI start failed: {exc}")
            os._exit(1)
        except BaseException as exc:
            kmsg(3, f"FKI start failed: {exc}")
            os._exit(1)
    os.close(rd)
    pfd = None
    try:
        pfd = os.pidfd_open(pid)
        require(not cancelled and lib.md0_alive(session) == 0, "reader lost before start")
        require(os.write(wr, b"S") == 1, "submit pipe")
        return pid, pfd
    except BaseException:
        os.close(wr)
        wr = -1
        if pfd is not None:
            os.close(pfd)
        os.waitpid(pid, 0)
        raise
    finally:
        if wr >= 0:
            os.close(wr)

# Session supervision. The kernel retires RPC (the md0 reader ends) and closes
# chan0 before the submitter wakes. Every verdict waits until the submitter,
# the md0 reader and the relay have all exited and md0_finish() has joined
# the reader. Only facts are recorded: a stop write acknowledges a request,
# it does not prove why a run ended (xnu_machine.c state_set()).
JOIN_GRACE = 1.0      # reader and relay follow a retired submitter
STOP_NOTICE = 10.0    # explain a stop that has not completed yet
READY_LIMIT = 5.0     # relay in raw mode and reading before start is allowed

class Outcome:
    def __init__(self):
        self.grant = None        # generation seen in submitted or draining
        self.reason = None       # why this controller wanted the run to end
        self.stop = None         # the one stop attempt for the observed grant
        self.submitter = None    # exit status (negative: killed by signal)
        self.reader = None
        self.relay = None
        self.relay_terminated = False
        self.final_state = None
        self.errors = []
        self.wakeups = 0

    def grant_text(self):
        return self.grant.decode() if self.grant else "none"

def exited(pid):
    """Exit status of a finished child without reaping it, or None."""
    record = os.waitid(os.P_PID, pid, os.WEXITED | os.WNOHANG | os.WNOWAIT)
    if record is None:
        return None
    if record.si_code == os.CLD_EXITED:
        return record.si_status
    return -record.si_status

def console_outcomes():
    # Relay exit codes defined by console.py (verified by PINS before exec).
    return {k: CONSOLE[k] for k in ("REMOTE_EOF", "LOST_INPUT", "DISCONNECT", "LOCAL_EOF",
                                    "DISCONNECT_LOST", "LOCAL_EOF_LOST", "TERMINAL_LOST")}

CONSOLE = {}

def request_stop(out):
    """At most one stop write for the observed generation, written only while
    that grant is "submitted". Records what was seen before and after."""
    try:
        phase, gid = loader_state(STATE.read_bytes())
    except (OSError, RuntimeError) as exc:
        out.stop = dict(phase_before="unreadable", attempted=False, acked=False, error=str(exc), phase_after=None)
        return
    if phase == "stopped" and out.grant is None:
        return                      # not published yet: no attempt consumed
    if out.grant is None:
        out.grant = gid             # only our submitter can have published it
    out.stop = dict(phase_before=phase, attempted=False, acked=False, error=None, phase_after=None)
    if phase != "submitted" or gid != out.grant:
        return                      # already ending, or another generation
    out.stop["attempted"] = True
    try:
        store(b"stop " + gid + b"\n")
        out.stop["acked"] = True
    except OSError as exc:
        out.stop["error"] = errno.errorcode.get(exc.errno, str(exc.errno))
    except RuntimeError as exc:     # short write
        out.stop["error"] = str(exc)
    try:
        out.stop["phase_after"] = loader_state(STATE.read_bytes())[0]
    except (OSError, RuntimeError):
        out.stop["phase_after"] = "unreadable"

def wait_pidfds(fds, timeout):
    """Block until one of fds is readable or timeout (s) passes."""
    if not fds:
        time.sleep(max(timeout, 0))
        return
    poller = select.poll()
    for fd in fds:
        poller.register(fd, select.POLLIN)
    try:
        poller.poll(max(int(timeout * 1000), 0))
    except InterruptedError:
        pass

def supervise(lib, session, chan, relay):
    saved = termios.tcgetattr(0)
    out = Outcome()
    mod = console_outcomes()
    reasons = {mod["DISCONNECT"]: "request", mod["DISCONNECT_LOST"]: "request",
               mod["LOCAL_EOF"]: "local-eof", mod["LOCAL_EOF_LOST"]: "local-eof"}
    ready_r, ready_w = os.pipe2(os.O_CLOEXEC)
    mask = signal.pthread_sigmask(signal.SIG_BLOCK, interrupts)
    try:
        peer = os.fork()
    except BaseException:
        signal.pthread_sigmask(signal.SIG_SETMASK, mask)
        raise
    if not peer:
        os.close(ready_r)
        def disconnect(sig, frame):
            # A hangup means the terminal is gone; other signals end the relay.
            raise SystemExit(mod["TERMINAL_LOST"] if sig == signal.SIGHUP else 1)
        try:
            for sig in interrupts:
                signal.signal(sig, disconnect)
            signal.pthread_sigmask(signal.SIG_SETMASK, mask)
            os._exit(relay(chan, 0, 1, ready_w))
        except SystemExit as exc:
            os._exit(exc.code if isinstance(exc.code, int) else 1)
        except BaseException:
            os._exit(1)
    signal.pthread_sigmask(signal.SIG_SETMASK, mask)
    os.close(ready_w)
    child = pfd = ppfd = None
    limit = stop_at = reader_gone = relay_gone = None
    noticed = False
    try:
        ppfd = os.pidfd_open(peer)
        # The relay owns the terminal in raw mode before XNU may start, so
        # the first key, Ctrl-] and a prompt without LF are never missed.
        r, _, _ = select.select([ready_r], [], [], READY_LIMIT)
        require(r and os.read(ready_r, 1) == b"R", "console relay not ready")
        child, pfd = submit(chan, lib, session)
        while True:
            if out.reader is None and out.submitter is None:
                events = lib.md0_watch(session, pfd, 100)
                require(events >= 0 or events == -errno.EINTR, "pidfd monitor failed")
            else:
                # An exited child's pidfd stays readable: wait only for the
                # processes still running, bounded by the grace period.
                waiting = [fd for fd, done in ((session.pidfd, out.reader), (pfd, out.submitter),
                                               (ppfd, out.relay)) if done is None]
                wait_pidfds(waiting, 0.1 if limit is None else max(limit - time.monotonic(), 0))
            out.wakeups += 1
            phase, gid = loader_state(STATE.read_bytes())
            if gid is not None:
                if out.grant is None:
                    out.grant = gid
                    if DEVELOPMENT:
                        kmsg(6, "grant " + gid.decode() + " submitted")
                require(gid == out.grant, "loader grant changed")
            now = time.monotonic()
            if out.reader is None:
                out.reader = exited(session.pid)
                if out.reader is not None:
                    reader_gone = now
            if out.submitter is None:
                out.submitter = exited(child)
            if out.relay is None:
                out.relay = exited(peer)
                if out.relay is not None:
                    relay_gone = now
            if out.reason is None and out.submitter is None:
                if cancelled:
                    out.reason = "signal"
                elif out.relay is not None and out.relay != mod["REMOTE_EOF"]:
                    out.reason = reasons.get(out.relay, "relay-lost")
                elif out.relay is not None and now - relay_gone > JOIN_GRACE:
                    out.reason = "channel-closed"    # chan0 ended but the run did not
                elif out.reader is not None and now - reader_gone > JOIN_GRACE:
                    out.reason = "reader-lost"
            elif out.reason is None and out.relay is not None and out.relay != mod["REMOTE_EOF"]:
                out.reason = reasons.get(out.relay, "relay-lost")
            if out.reason and out.stop is None and out.submitter is None:
                request_stop(out)
                if out.stop is not None:
                    stop_at = now
                    if out.stop["error"]:
                        notice = (f"Stop not confirmed for grant {out.grant_text()} ({out.stop['error']}); "
                                  "waiting for the provider to end it.")
                        kmsg(3, notice)
                        say(notice)
                        noticed = True
            if out.submitter is None:
                if stop_at is not None and not noticed and now - stop_at > STOP_NOTICE:
                    status(f"Waiting for the provider to end grant {out.grant_text()}.")
                    noticed = True
                continue
            if out.reader is not None and out.relay is not None:
                break
            if limit is None:
                limit = now + JOIN_GRACE
            elif now >= limit:
                if out.relay is None:
                    out.relay_terminated = True
                    out.errors.append("the relay did not see the channel close")
                if out.reader is None:
                    out.errors.append("the md0 reader did not exit with the run")
                break
        os.waitpid(child, 0)
        child = None
        try:
            out.final_state = STATE.read_bytes()
        except OSError as exc:
            out.errors.append(f"loader state unreadable after the run ({exc})")
        return out
    finally:
        try:
            if child:
                # Never abandon the submitter: it owns the grant until it
                # returns. A grant published during this exit still gets its
                # one stop attempt.
                if out.stop is None:
                    request_stop(out)
                status("Waiting for the submitter to return the grant.")
                while not os.waitpid(child, os.WNOHANG)[0]:
                    wait_pidfds([pfd], 0.1)
                    if out.stop is None:
                        request_stop(out)
        finally:
            for fd in (pfd, ppfd, ready_r):
                if fd is not None:
                    os.close(fd)
            if exited(peer) is None:
                os.kill(peer, signal.SIGTERM)
            code = os.waitstatus_to_exitcode(os.waitpid(peer, 0)[1])
            if out.relay is None and not out.relay_terminated:
                out.relay = code
            try:
                termios.tcsetattr(0, termios.TCSANOW, saved)
            except (termios.error, OSError):
                out.errors.append("terminal settings could not be restored (terminal lost)")

def report(out, finish):
    """The session result after every join, as facts. Returns success."""
    lines, ok = [], True
    mod = console_outcomes()
    grant = out.grant_text()
    stop = out.stop or {}
    clean_run = out.submitter in (0, SUBMIT_CANCELLED)
    if out.reason is None:
        if out.submitter == 0 and out.relay == mod["REMOTE_EOF"]:
            lines.append("Darwin session ended.")
        else:
            ok = False
            lines.append(f"Session ended unexpectedly (submitter {out.submitter}, relay {out.relay}).")
    elif out.reason in ("request", "local-eof"):
        what = "Stop requested" if out.reason == "request" else "Local input closed"
        if stop.get("acked") and clean_run:
            lines.append(f"{what}; the loader acknowledged the stop request for grant {grant}.")
            lines.append("XNU run ended with cancellation; the provider does not confirm the cause."
                         if out.submitter == SUBMIT_CANCELLED else "XNU run returned.")
        elif not stop.get("attempted") and stop.get("phase_before", "stopped") == "stopped" and out.submitter == 0:
            lines.append(f"{what}; the session had already ended, no stop sent.")
        else:
            ok = False
            lines.append(f"{what}; stop for grant {grant} not confirmed "
                         f"({stop.get('error') or 'loader was ' + str(stop.get('phase_before'))}).")
    else:
        ok = False
        lines.append(f"Session interrupted ({out.reason}); stop for grant {grant}: "
                     f"{'request acknowledged' if stop.get('acked') else stop.get('error') or 'not sent (' + str(stop.get('phase_before')) + ')'}.")
    if out.submitter == SUBMIT_CANCELLED and not stop.get("acked"):
        ok = False
        lines.append(f"Grant {grant} was cancelled without an acknowledged request from this controller.")
    if out.submitter not in (0, SUBMIT_CANCELLED):
        ok = False
        lines.append(f"FKI start failed (status {out.submitter}).")
    if out.reader not in (None, 0):
        ok = False
        lines.append(f"md0 reader exited with status {out.reader}.")
    if out.relay_terminated or out.relay in (mod["LOST_INPUT"], mod["DISCONNECT_LOST"], mod["LOCAL_EOF_LOST"]):
        ok = False
        lines.append("Console input accepted before the end was not delivered.")
    if out.relay == mod["TERMINAL_LOST"]:
        ok = False
        lines.append("The user terminal was lost.")
    for e in out.errors:
        ok = False
        lines.append(e[0].upper() + e[1:] + ".")
    if out.final_state != b"stopped\n":
        ok = False
        lines.append(f"Loader state is {out.final_state!r}, not stopped.")
    elif DEVELOPMENT:
        kmsg(6, "loader stopped; return of the CPU and RAM is not separately confirmed")
    if DEVELOPMENT:
        kmsg(6, f"supervisor wakeups {out.wakeups}")
    if finish is not None and finish != (0, 0):
        ok = False
        lines.append(f"md0 reader join failed ({finish[0]}, status {finish[1]}).")
    for line in lines:
        kmsg(5 if ok else 3, line)
        say(line)
    return ok

# Reader readiness limits (md0_session.c: one monotonic deadline, not renewed
# on EINTR). The development raw root is small; the Recovery reader opens and
# indexes the verified BaseSystem.dmg (23.7 s measured once on one build host).
RAW_READY_MS, RECOVERY_READY_MS = 10000, 40000
# The Astra 1 Linux image (boot/init checks the same release first).
LINUX_RELEASE = "7.3.5-lqx2-xnufusion-astra1"

def verify_bundle(root, media):
    """Use the same pins before insmod and before opening the channel."""
    pins = dict(PINS)
    if media is not None:
        require(isinstance(RECOVERY_READER_SHA256, str) and
                re.fullmatch("[0-9a-f]{64}", RECOVERY_READER_SHA256) and
                int(RECOVERY_READER_SHA256, 16), "Recovery display reader is not pinned")
        del pins["root.hfs"]
        del pins["rootd"]
        pins[RECOVERY_READER] = RECOVERY_READER_SHA256
    for name, sha in pins.items():
        try:
            verify(root/name, sha)
        except OSError as exc:
            raise RuntimeError(f"cannot verify {name}: {exc}") from exc
    reader = root / ("rootd" if media is None else RECOVERY_READER)
    require(reader.stat().st_mode & 0o100, f"reader is not executable: {reader}")


def verify_reader_medium(session, media):
    """The authenticated ready child must hold the same DMG as the verifier.

    md0_begin closes inherited descriptors before exec. The pinned reader
    opens one DMG, hashes the map into private memory and retains that DMG
    until root_close. An unreaped child cannot have its PID reassigned.
    """
    require(session.pid > 0 and session.pidfd >= 0, "missing Recovery reader")
    original = os.fstat(media["fd"])
    matches = 0
    for entry in Path(f"/proc/{session.pid}/fd").iterdir():
        try:
            opened = entry.stat()
        except FileNotFoundError:
            continue  # An unrelated transient descriptor may have closed.
        if stat.S_ISREG(opened.st_mode) and os.path.samestat(original, opened):
            matches += 1
    require(matches == 1, "reader does not hold the verified Recovery DMG")
    require(media["unchanged"](), "Recovery media changed during reader handoff")
    require(exited(session.pid) is None, "Recovery reader exited before submission")


def recovery_console():
    """Hold the active VT before starting the reader, without changing it.

    The backend restores KD_TEXT on normal exit. Its forced termination can
    bypass C cleanup, so this controller retains the same VT until its child
    is joined. A retained fd still identifies that VT if tty0 later changes.
    """
    fd = os.open("/dev/tty0", os.O_RDWR | os.O_NOCTTY | os.O_NOFOLLOW | os.O_CLOEXEC)
    try:
        require(stat.S_ISCHR(os.fstat(fd).st_mode), "Recovery needs a Linux virtual console")
        mode = C.c_int()
        console_ioctl(fd, 0x4B3B, C.byref(mode))  # KDGETMODE
        require(mode.value == 0, "Recovery console is already in graphics mode")
        return fd, mode.value
    except BaseException:
        os.close(fd)
        raise


def restore_recovery_console(saved):
    # Called only after md0_finish or md0_begin's own failure cleanup has
    # joined the one reader. No signal, reload, restart or grant inference.
    console_ioctl(saved[0], 0x4B3A, C.c_void_p(saved[1]))  # KDSETMODE, saved KD_TEXT


def console_ioctl(fd, request, value):
    # ctypes and libc are already in this exact runtime. Do not grow the
    # initramfs with another Python extension merely to issue two VT ioctls.
    call = C.CDLL(None, use_errno=True).ioctl
    call.argtypes = (C.c_int, C.c_ulong, C.c_void_p)
    call.restype = C.c_int
    if call(fd, request, value) < 0:
        code = C.get_errno()
        raise OSError(code, os.strerror(code))


def run(bundle, linux_id, module_id, firmware_sha, cpu_text, mb_text, media=None):
    """media: None for the development raw root, or the dict returned by
    platform.recovery_media() for a volatile view of the original read-only Recovery."""
    # Production media need a production root, init, console service and shell.
    require(PROFILE == "development", f"unsupported profile {PROFILE!r}")
    for v, size in ((linux_id,40), (module_id,40), (firmware_sha,64)):
        require(len(v) == size and re.fullmatch("[0-9a-f]+", v) and int(v,16), "invalid identity")
    cpu, mb = int(cpu_text), int(mb_text)
    require(cpu >= 0 and 0 < mb <= 4096 and mb % 2 == 0, "invalid cpu or ram")
    require(os.uname().release == LINUX_RELEASE, "Linux release mismatch")
    require(note(Path("/sys/kernel/notes").read_bytes()) == linux_id, "Linux ID mismatch")
    require(note(Path("/sys/module/xnu/notes/.note.gnu.build-id").read_bytes()) == module_id, "loader ID mismatch")
    require(os.isatty(0) and os.isatty(1) and os.tcgetpgrp(0) == os.getpgrp(), "foreground terminal required")
    root = Path(bundle).resolve(strict=True)
    require(root.is_dir() and not root.stat().st_mode & 0o022, "private package directory required")
    verify_bundle(root, media)
    verify(Path("/lib/firmware") / FIRMWARE, firmware_sha)
    params(cpu, mb, media)
    # Keep reader, relay and synchronous submitter off the XNU BSP.
    mask = os.sched_getaffinity(0) - {cpu}
    require(mask, "no Linux service CPU available")
    os.sched_setaffinity(0, mask)
    require(cpu not in os.sched_getaffinity(0), "affinity mismatch")
    lib = library(root/"md0.so")
    console = CONSOLE
    console["__name__"] = "fki_console"
    exec(compile(verified_bytes(root/"console.py", PINS["console.py"]), "console.py", "exec"), console)
    session = Session()
    for sig in interrupts:
        signal.signal(sig, request_cancel)
    signal.pthread_sigmask(signal.SIG_UNBLOCK, interrupts)
    chan = os.open("/dev/xnu-chan0", os.O_RDWR | os.O_NONBLOCK | os.O_NOFOLLOW | os.O_CLOEXEC)
    vt = None
    try:
        require(stat.S_ISCHR(os.fstat(chan).st_mode), "expected console channel")
        if media is None:
            rc = lib.md0_deferred_begin(session, os.fsencode(root/"rootd"), b"raw",
                  os.fsencode(root/"root.hfs"), PINS["root.hfs"].encode(), 0, ARGS.encode(), RAW_READY_MS)
        else:
            require(media["unchanged"](), "Recovery files changed after verification")
            vt = recovery_console()
            started = time.monotonic()
            rc = lib.md0_deferred_begin(session, os.fsencode(root/RECOVERY_READER), RECOVERY_MODE,
                  os.fsencode(media["dmg"]), os.fsencode(media["map"]), 0, boot_args(media).encode(), RECOVERY_READY_MS)
            elapsed = time.monotonic() - started
            if rc:
                kmsg(3, f"recovery reader failed after {elapsed:.3f} s (rc {rc})")
                require(False, f"md0 reader unavailable ({rc})")
            kmsg(6, f"recovery-cow reader ready after {elapsed:.3f} s")
            verify_reader_medium(session, media)
        require(rc == 0, f"md0 reader unavailable ({rc})")
        params(cpu, mb, media)
        out = supervise(lib, session, chan, console["relay"])
    finally:
        session_error = sys.exc_info()[0]
        os.close(chan)
        finish = None
        if session.pid:
            status = C.c_int()
            finish = (lib.md0_finish(session, 500, C.byref(status)), status.value)
            if sys.exc_info()[0] is not None and finish != (0, 0):
                kmsg(3, f"md0 reader join failed ({finish[0]}, status {finish[1]})")
                say(f"md0 reader join failed ({finish[0]}, status {finish[1]})")
        if vt is not None:
            try:
                # On readiness failure, md0_begin itself joins and zeroes
                # session. A failed join leaves pid nonzero: do not race it.
                require(not session.pid, "reader still owns the console; VT was not restored")
                restore_recovery_console(vt)
            except (OSError, RuntimeError) as exc:
                kmsg(3, f"Recovery console restore failed: {exc}")
                say(f"Recovery console restore failed: {exc}")
                if session_error is None:
                    raise
            finally:
                os.close(vt[0])
    return report(out, finish)

if __name__ == "__main__":
    try:
        require(len(sys.argv) == 7, "usage: terminal.py BUNDLE LINUX_ID MODULE_ID XNU_SHA256 CPU MIB")
        sys.exit(0 if run(*sys.argv[1:]) else 1)
    except (OSError, ValueError, RuntimeError, termios.error) as e:
        sys.exit(str(e))
