# SPDX-License-Identifier: GPL-2.0-only
# Codex (OpenAI), build host. Xvfb-only process adapter for the DP361 serial test.
from pathlib import Path
import ctypes as C
import struct
import time


class Screen:
    WIDTH, HEIGHT = 640, 400

    def __init__(self):
        lib = self.lib = C.CDLL(str(Path(__file__).resolve().with_name("libscreen.so")))
        p, u, i, z = C.c_void_p, C.c_uint, C.c_int, C.c_size_t
        signatures = {
            "screen_start": (p, []), "screen_end": (None, [p]),
            "screen_mode": (i, [p]), "screen_find": (i, [p]),
            "screen_tile": (i, [p,u,u,u,u,C.c_char_p,z]),
            "screen_events": (i, [p,p]), "screen_event": (i, [p,i,u,i,i]),
            "screen_rgb": (i, [p,p,z])
        }
        for name, signature in signatures.items():
            fn = getattr(lib, name)
            fn.restype, fn.argtypes = signature
        self.ptr = lib.screen_start()
        if not self.ptr:
            raise RuntimeError("XCB needs a private native 24-bit Xvfb display")
        self.queue = []
        self.pending = None

    def _call(self, name, *args):
        if not self.ptr:
            raise ValueError("closed Screen")
        rc = getattr(self.lib, "screen_"+name)(self.ptr, *args)
        if rc < 0:
            raise OSError(-rc, "screen_"+name)
        return rc

    def mode(self):
        self._call("mode")
        self.queue.clear()
        # Keep a reference for verification only. capture always returns XCB pixels.
        self.pending = bytearray(b"\x10\x1a\x25"*(self.WIDTH*self.HEIGHT))
        for y in range(0, self.HEIGHT, 3):
            h = min(3, self.HEIGHT-y)
            raw = bytes((self.WIDTH//8)*h)
            self._call("tile", 0, y, self.WIDTH, h, raw, len(raw))

    def blit(self, x, y, w, h, bits):
        if self.pending is None:
            raise ValueError("mode not set")
        if not (0 <= x < self.WIDTH and 0 <= y < self.HEIGHT and
                0 < w <= self.WIDTH-x and 0 < h <= self.HEIGHT-y and w*h <= 1920):
            raise ValueError("bad tile rectangle")
        raw = bytes(bits)
        stride = (w+7)//8
        if len(raw) != stride*h:
            raise ValueError("bad tile payload length")
        self._call("tile", x, y, w, h, raw, len(raw))
        for j in range(h):
            start = 3*((y+j)*self.WIDTH+x)
            row = raw[j*stride:(j+1)*stride]
            self.pending[start:start+3*w] = b"".join(_RGB[b] for b in row)[:3*w]

    def poll(self):
        if not self.queue:
            buf = C.create_string_buffer(64*8)
            n = self._call("events", buf)
            self.queue.extend(struct.iter_unpack("<HHi", buf.raw[:8*n]))
        # DP361 validates the final SYN_REPORT, even at the serial batch limit.
        n = min(8, len(self.queue))
        while n and self.queue[n-1] != (0, 0, 0):
            n -= 1
        if self.queue and not n:
            raise ValueError("single AFK event frame exceeds serial validation capacity")
        events = self.queue[:n]
        del self.queue[:n]
        return events

    def wait_window(self, timeout=2.0):
        end = time.monotonic()+timeout
        while not self._call("find"):
            if time.monotonic() >= end:
                raise TimeoutError("xnu-display window not mapped")
            time.sleep(0.01)
        return True

    def key(self, code, down):
        if not 0 < code <= 247:
            raise ValueError("evdev code out of X11 range")
        self._call("event", 2 if down else 3, code+8, 0, 0)

    def move(self, x, y):
        self._call("event", 6, 0, x, y)

    def button(self, number, down, x, y):
        if number not in (1, 2, 3, 4, 5):
            raise ValueError("X button")
        self._call("event", 4 if down else 5, number, x, y)

    def type_text(self, text):
        for ch in text:
            if ch == "\n":
                ch = "\r"
            code, shift = _MAP[ch]
            if shift:
                self.key(42, True)
            self.key(code, True)
            self.key(code, False)
            if shift:
                self.key(42, False)

    def capture(self, path, timeout=2.0):
        self.wait_window(timeout)
        buf = C.create_string_buffer(self.WIDTH*self.HEIGHT*3)
        end = time.monotonic()+timeout
        while True:
            self._call("rgb", buf, len(buf))
            pixels = buf.raw
            if pixels == self.pending:
                break
            if time.monotonic() >= end:
                raise TimeoutError("XCB readback differs from submitted tiles")
            time.sleep(0.012)
        with Path(path).open("xb") as output:
            output.write(b"P6\n640 400\n255\n")
            output.write(pixels)
        return path

    def close(self):
        if self.ptr:
            self.lib.screen_end(self.ptr)
            self.ptr = None


_RGB = [b"".join(b"\xd3\xf1\xee" if b & 1 << i else b"\x10\x1a\x25"
                 for i in range(8)) for b in range(256)]
_MAP = {}
for start, a, b in [
    (2, "1234567890-=", "!@#$%^&*()_+"),
    (16, "qwertyuiop[]", "QWERTYUIOP{}"),
    (30, "asdfghjkl;'"+"`", "ASDFGHJKL:\"~"),
    (43, "\\zxcvbnm,./", "|ZXCVBNM<>?")
]:
    for j, (lo, hi) in enumerate(zip(a,b,strict=True)):
        _MAP[lo] = start+j, False
        _MAP[hi] = start+j, True
_MAP.update({"\r": (28,False), "\t": (15,False), " ": (57,False), "\b": (14,False)})
