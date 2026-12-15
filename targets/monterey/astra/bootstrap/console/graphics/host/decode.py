#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read an actual xnu-display PPM as Monterey 8 by 16 fixed-width cells."""
from pathlib import Path
import hashlib, json, re, sys

def sha(data):
    return hashlib.sha256(data).hexdigest()

font_path = Path(__file__).resolve().parents[4]/'upstream/xnu/osfmk/console/iso_font.c'
font_data = font_path.read_bytes()
if sha(font_data) != '48e6340485eaeb2c2a283927f374a511d5e016de69e6ef87377f35fab7370500':
    raise ValueError('unexpected ISO font')
source = font_data.split(b'unsigned char iso_font[256 * 16] = {', 1)[1].split(b'};',1)[0]
font = bytes(int(v,16) for v in re.findall(rb'0x[0-9a-fA-F]{2}', source))
if len(font) != 4096:
    raise ValueError('font byte count')
glyphs = {}
for code in range(32,127):
    glyph = font[16*code:16*(code+1)]
    for inverse in (False,True):
        key = bytes(x^255 for x in glyph) if inverse else glyph
        glyphs.setdefault(key,[]).append((chr(code),inverse))

def decode(path):
    raw = Path(path).read_bytes()
    if not raw.startswith(b'P6\n640 400\n255\n') or len(raw) != 15 + 640*400*3:
        raise ValueError(f'{path}: bad PPM')
    pixels = raw[15:]
    colors = {b'\x10\x1a\x25':0, b'\xd3\xf1\xee':1}
    rows = []
    inverse_cells = []
    for y in range(25):
        cells = []
        for x in range(80):
            glyph = bytearray()
            for i in range(16):
                p = ((y*16+i)*640+x*8)*3
                glyph.append(sum(colors[pixels[p+j*3:p+j*3+3]] << j for j in range(8)))
            match = glyphs.get(bytes(glyph),[])
            if len(match) != 1:
                raise ValueError(f'{path} x={x},y={y}, glyph={glyph.hex()}, matches={match}')
            ch,inverse = match[0]
            cells.append(ch)
            if inverse:
                inverse_cells.append([x,y])
        rows.append(''.join(cells).rstrip())
    while rows and not rows[-1]:
        rows.pop()
    return dict(file=str(path),ppm_sha256=sha(raw),pixels_sha256=sha(pixels),iso_font_sha256=sha(font_data),
                rows=rows,inverted_xy=inverse_cells,matched_cells=2000)

if __name__ == '__main__':
    if len(sys.argv)==1:
        raise SystemExit('usage: decode.py file.ppm [file.ppm ...]')
    for path in sys.argv[1:]:
        print(json.dumps(decode(path)))

