#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Timeline of one bridged KVM attempt, rebuilt from RUN/tty.timed alone.

Claude (Anthropic), R112 candidate, revision 3. The record file is checked
first (magic, kinds, lengths, monotonic times, one start, one exit at the
end). The probe is replayed from the same file with ttybridge.Probe and
must agree with probe.json; a probe.json without matching p and o records
is contradictory. t0 is the owner's Enter on the GRUB entry: the first
input with CR or LF after the menu text "XNU Fusion" appeared and before
the credits line "Two kernels. One system." (printed when the entry runs)
appeared; the credits must follow. Anything missing or contradictory is
reported as such, never estimated. QEMU's status is reported separately.
KVM receive times on the host say nothing about a physical PC.

Usage: tty-timeline.py RUN_DIR
"""
import json, os, re, runpy, struct, sys
from pathlib import Path

KINDS = set(b"siopkde")
CREDITS = b"Two kernels. One system."


class Invalid(Exception):
    pass


def records(path):
    data = Path(path).read_bytes()
    if not data.startswith(b"XFTT1\n"):
        raise Invalid("not a ttybridge record")
    at, last, out = 6, -1, []
    while at < len(data):
        if at + 13 > len(data):
            raise Invalid("truncated record header")
        kind = data[at]
        ns, n = struct.unpack_from("<QI", data, at + 1)
        if kind not in KINDS:
            raise Invalid(f"unknown record kind {kind!r}")
        if at + 13 + n > len(data):
            raise Invalid("truncated record body")
        if ns < last:
            raise Invalid("time goes backwards")
        last = ns
        out.append((chr(kind), ns, data[at + 13:at + 13 + n]))
        at += 13 + n
    if not out or out[0][0] != "s" or [r[0] for r in out].count("s") != 1:
        raise Invalid("no single start record")
    if out[-1][0] != "e" or [r[0] for r in out].count("e") != 1:
        raise Invalid("no single exit record at the end")
    if out[0][2] or len(out[-1][2]) != 4:
        raise Invalid("invalid start or exit record length")
    return out


def timeline(run):
    run = Path(run)
    result = dict(valid=False, problems=[], seconds_from_enter={}, qemu_status=None, probe=None)
    try:
        recs = records(run / "tty.timed")
    except (Invalid, OSError) as exc:
        result["problems"].append(str(exc))
        return result
    status = struct.unpack("<i", recs[-1][2])[0]  # raw waitpid status
    if not 0 <= status <= 65535 or not (os.WIFEXITED(status) or os.WIFSIGNALED(status)):
        result["problems"].append("invalid exit status")
    else:
        result["qemu_status"] = 128 + os.WTERMSIG(status) if os.WIFSIGNALED(status) else os.WEXITSTATUS(status)
    out, ends, t0 = bytearray(), [], None
    for kind, ns, data in recs:
        if kind == "o":
            out += data
            ends.append((len(out), ns))
        elif kind == "i" and t0 is None and (b"\r" in data or b"\n" in data) \
                and b"XNU Fusion" in out and CREDITS not in out:
            t0 = (ns, len(out))
    if t0 is None or CREDITS not in out[t0[1]:]:
        result["problems"].append("no GRUB Enter between the menu and the credits")
        t0 = None

    def at(offset):
        return next((ns for end, ns in ends if end >= offset), None)

    def rel(ns):
        return round((ns - t0[0]) / 1e9, 6) if (ns is not None and t0) else None

    shown = {}
    for kind, ns, data in recs:
        if kind == "d" and data not in shown:
            shown[data] = ns
    sec = {}
    sec["Initializing hardware... (kernel stream)"] = rel(shown.get(b"Initializing hardware..."))
    fki = b"Preparing FKI..."
    i = out.find(fki)
    prepared = at(i + len(fki)) if i >= 0 else None
    sec["Preparing FKI..."] = rel(prepared)
    sec["Starting XNU... (loader line)"] = rel(shown.get(b"Starting XNU..."))
    # Channel 0 is the XNU console after SEAL. Restrict events to the
    # startup interval. Never infer a match from the absence of !BSD.
    boot = bytes(out).split(b"dsh$ ", 1)[0]
    def event(pattern, last=False):
        hits = list(re.finditer(pattern, boot))
        if len(hits) != 1 and not last:
            return None
        return at(hits[-1].end()) if hits else None

    def span(a, b):
        return round((b-a)/1e9, 6) if None not in (a,b) and b >= a else None

    cpu = event(rb"BERINGIA: CPU 0 started \(0\)")
    mcache = event(rb"mcache: [0-9]+ CPU\(s\)")
    network = event(rb"ifnet_attach:[^\r\n]+Proceeding\.", last=True)
    matched = event(rb"IOFindBSDRoot: IOResourceMatched IOBSD")
    expired = event(rb"(?:^|[\r\n])!BSD(?=[\r\n])")
    darwin = event(rb"(?:^|[\r\n])Starting Darwin\.\.\.(?=[\r\n])")
    for label, instant in (
        ("Beringia CPU 0", cpu), ("mcache", mcache), ("last ifnet proceeding", network),
        ("IOBSD matched", matched), ("!BSD", expired), ("md0", event(rb"BSD root: md0,")),
        ("HFS", event(rb"hfs: mounted XNULROOT ")), ("Starting Darwin...", darwin),
        ("PID 1 Mach IPC", event(rb"DP361 PID1 Mach IPC roundtrip complete"))):
        sec[label] = rel(instant)
    result["observed_intervals_s"] = {
        "cpu_to_mcache": span(cpu,mcache),
        "network_to_iobsd_match": span(network,matched),
        "network_to_bsd_timeout": span(network,expired)}
    result["no_nvram_path_seen"] = b"IORTC matched; no NVRAM backend, IONVRAM wait skipped" in boot
    result["iobsd_snapshot_seen"] = b"IOBSD present, IOResourceMatched recorded" in boot
    if expired is not None and matched is not None:
        result["problems"].append("both IOBSD match and timeout reported")
    # Replay the probe from this attempt's records.
    pj = run / "probe.json"
    if pj.exists():
        Probe = runpy.run_path(str(Path(__file__).with_name("ttybridge.py")), run_name="replay")["Probe"]
        kernel = any(kind == "k" for kind, _, _ in recs)
        try:
            claimed = json.loads(pj.read_text())
            if not isinstance(claimed, dict) or not isinstance(claimed.get("command"), str):
                raise ValueError("missing command")
            p = Probe(require_phase=b"kernel" if kernel else None, command=claimed["command"].encode())
        except (OSError, ValueError) as exc:
            result["problems"].append(f"invalid probe.json: {exc}")
            return result
        for kind, ns, data in recs:
            p.tick(ns)                  # as the bridge: time passes before a read
            if kind == "p":
                if p.state != "sending" or data != p.command:
                    result["problems"].append("unexpected probe input or command")
                    break
                p.sent(ns)
            elif p.state == "sending":
                result["problems"].append("no probe input immediately after first prompt")
                break
            elif kind == "d" and data == b"Starting XNU...":
                p.phase()
            elif kind == "i":
                p.owner_input(ns)
            elif kind == "o":
                p.output(data, ns)
        agree = (claimed.get("started_ns") == recs[0][1] and claimed.get("result") == p.result.decode()
                 and p.state == claimed.get("state") and all(v == claimed.get(k) for k, v in p.times.items()))
        if not agree:
            result["problems"].append(f"probe.json ({claimed.get('state')}) disagrees with the records ({p.state})")
        result["probe"] = p.state
        if p.state != "done":
            result["problems"].append("probe not completed: " + p.state)
        if p.state == "done" and agree:
            if t0:
                credits = at(out.find(CREDITS, t0[1]) + len(CREDITS))
                events = [t0[0], credits, prepared, p.times["prompt_last_byte_ns"]]
                if kernel:
                    events.insert(2, shown.get(b"Initializing hardware..."))
                    events.insert(4, shown.get(b"Starting XNU..."))
                if darwin is not None:
                    events.insert(-1, darwin)
                if None in events or events != sorted(events):
                    result["problems"].append("missing or out-of-order boot events")
            sec["first prompt, last byte"] = rel(p.times.get("prompt_last_byte_ns"))
            sec["probe command written"] = rel(p.times.get("command_sent_ns"))
            sec["result line and next prompt"] = rel(p.times.get("result_and_prompt_ns"))
    else:
        result["problems"].append("no probe")
    result["seconds_from_enter"] = sec
    result["valid"] = not result["problems"]
    result["note"] = ("KVM host receive times. GRUB load, Linux, serial transfer and manual pauses are not "
                      "separated; the physical-PC target is measured separately.")
    return result


if __name__ == "__main__":
    print(json.dumps(timeline(sys.argv[1]), indent=2))
