#!/usr/bin/env python3
"""DP361, one real Darwin framebuffer client and the same display service."""
from pathlib import Path
import sys
d=Path(__file__).resolve().parent
s=(d/'dev1/boot.py').read_text()
s=s.replace("home=P(__file__).resolve().parent","home=P(__file__).resolve().parent/'dev1'")
s=s.replace("ix=0\n", """ix=0
        import struct
        sys.path.insert(0,str(home.parent/'host'))
        from screen import Screen
        from wire import Adapter
        view=Adapter(True)
        view.send=lambda message: proc.stdin.write(message) and proc.stdin.flush()
""")
s=s[:s.index("            if data.count(b'dsh$ ')")]+"""            if b'dsh$ ' in data and not ix:
                tx('fbserial')
                ix=1
            view.buffer+=b
            while b'\\n' in view.buffer:
                line,view.buffer=view.buffer.split(b'\\n',1)
                view.exchange(line.strip(b'\\r'))
            if view.closing and data.count(b'dsh$ ')>1 and ix==1:
                tx('exit')
                ix=2
            if ix and b'error -' in data and not view.display:
                break
        r.update(graphical_session_closed=view.closing,tiles=view.tiles,stage=view.stage)
        if view.display:
            view.display.close()
"""+s[s.index("        if proc.poll() is None:\n            snap('final')"):]
exec(compile(s,'fb-session.py','exec'))
