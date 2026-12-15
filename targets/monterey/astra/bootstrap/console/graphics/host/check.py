# SPDX-License-Identifier: GPL-2.0-only
import time, hashlib
from pathlib import Path
from screen import Screen
s = Screen()
try:
    s.mode()
    s.wait_window()
    s.blit(10, 20, 8, 1, b'\x41')
    s.blit(520, 384, 120, 16, b'\x85'*240)
    s.capture('tile-check.ppm')
    p = Path('tile-check.ppm').read_bytes()
    assert p[:15] == b'P6\n640 400\n255\n'
    i = 15 + (20*640+10)*3
    assert p[i:i+6] == b'\xd3\xf1\xee\x10\x1a\x25'
    print('XCB capture verified', hashlib.sha256(p).hexdigest())
    s.type_text("A1!\r")
    s.move(639,399)
    s.button(1,True,639,399)
    s.move(114,7)
    s.button(1,False,114,7)
    time.sleep(.12)
    events = []
    for _ in range(20):
        part = s.poll()
        if not part:
            break
        assert len(part) <= 8 and part[-1] == (0,0,0)
        print('frame batch',len(part))
        events.extend(part)
    print(events)
    assert (1,30,1) in events and (1,42,1) in events and (1,28,0) in events
    assert (3,0,32767) in events and (1,272,1) in events and (1,272,0) in events
    assert s.poll() == []
    print('XCB input verified',len(events))
finally:
    s.close()
