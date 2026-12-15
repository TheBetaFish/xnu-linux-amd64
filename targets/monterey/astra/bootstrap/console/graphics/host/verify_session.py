#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the scripted DP361 XCB session from its recorded RGB bytes and event log."""
import json
import struct
import sys
from pathlib import Path
from decode import decode, sha


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def verify(run):
    path = Path(run)
    summary = json.loads((path/"RESULT.json").read_bytes())
    serial = (path/"serial.log").read_bytes()
    require(summary["serial"] == sha(serial), "serial hash")
    require(summary["qemu_exit"] == 0 and summary["graphical_session_closed"], "QEMU exit")
    expected = ["prompt.ppm", "identity.ppm", "motd.ppm", "selected.ppm"]
    stages = []
    captures = []
    keys = []
    buttons = []
    total = 0
    closed = False
    records = (path/"events.jsonl").read_text().splitlines()
    for line in records:
        r = json.loads(line)
        if "capture" in r:
            require(r["capture"] == expected[len(captures)] and len(captures) == len(stages), "frame order")
            decoded = decode(path/r["capture"])
            require(r["different"] == 0 and r["sha"] == decoded["pixels_sha256"], "XCB RGB mismatch")
            captures.append(decoded)
        if "input_stage" in r:
            stages.append(r["input_stage"])
            require(len(stages) == len(captures) and stages[-1] == len(stages)-1, "stage order")
        if "events" in r:
            events = r["events"]
            require(len(events) <= 8 and (not events or events[-1] == [0,0,0]), "split SYN packet")
            require(r["sent"] == b"".join(struct.pack("<HHi", *e) for e in events).hex(), "packet wire mismatch")
            total += len(events)
            for t,k,v in events:
                if t == 1 and k == 272:
                    buttons.append((len(stages),v))
                elif t == 1:
                    keys.append((len(stages),k,v))
        if "close" in r:
            require(r["close"] == "@CLOSE 0" and r["tiles"] == summary["tiles"], "fbserial close")
            closed = True
    require(closed and len(captures)==4 and len(stages)==4, "incomplete graphics session")
    require(buttons == [(3,1),(3,0)], "mouse press/release sequence")
    expected_keys = [(stage,code,value)
                     for stage,sequence in [(1,[23,32,28]),(2,[46,30,20,57,53,50,24,20,32,28]),(4,[18,45,23,20,28])]
                     for code in sequence for value in (1,0)]
    require(keys == expected_keys, "X11 command key sequence")
    prompt, identity, motd, selected = [frame["rows"] for frame in captures]
    require(len(prompt)==2 and prompt[-1]=="dsh$", "shell prompt")
    require(identity[0]==prompt[0] and identity[1]=="dsh$ id" and identity[-1]=="dsh$", "id command")
    require("uid=0 pid=" in identity[2] and "tty=80x25 canonical stdin stdout stderr" in identity[2], "id output")
    require(motd[:3] == identity[:3] and motd[3:] == ["dsh$ cat /motd",
            "Monterey DP361. This text came from a file on the HFS+ root.", "dsh$"], "motd output")
    require(selected==motd and captures[2]["inverted_xy"]==[[5,5]], "selection altered shell text")
    require(captures[-1]["inverted_xy"]==[[i,0] for i in range(1,15)]+[[5,5]], "drag cells")
    return dict(run=run,model=summary["model"],serial_sha256=sha(serial),matched_cells=8000,
                event_triples=total,command_keystrokes=len(keys)//2,selection_cells=14,
                selected_rows=selected,tiles=summary["tiles"],close=0)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit("usage: verify_session.py <trial2-style run directory> ...")
    for run in sys.argv[1:]:
        print(json.dumps(verify(run)))

