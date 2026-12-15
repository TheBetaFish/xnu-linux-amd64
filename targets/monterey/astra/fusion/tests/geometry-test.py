#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
# GPT-6 (OpenAI Codex). Compact layout and synthetic headers, no media creation.
import io, runpy, struct, zlib
from pathlib import Path
g = runpy.run_path(str(Path(__file__).resolve().parents[1]/'recipes/make-usb-image.py'))
sectors = g['image_sectors']
if sectors(48, 103 * 512, 512) != 103:
    raise AssertionError("an exact fit must not require final MiB padding")
if sectors(48, 4_000_000_000, 512) != 2048 or sectors(48) != 2048:
    raise AssertionError("target capacity must not pad the compact image")
for capacity, sector in ((47*512,512),(103*512+1,512),(103*512,4096)):
    try:
        sectors(48, capacity, sector)
    except SystemExit:
        pass
    else:
        raise AssertionError("capacity must be refused")
# Owner T's recorded ISO size; pure arithmetic, not an ISO/image read or build.
iso_bytes, fat_mib, entry_count = 71_786_496, 896, 176
start = -(-(iso_bytes // 512) // 2048) * 2048
array_sectors = -(-entry_count * 128 // 512)
minimum = start + fat_mib * 2048 + array_sectors + 1
compact = sectors(minimum, 31_029_460_992, 512)
if (start, compact * 512) != (141312, 1_012_924_416):
    raise AssertionError("known ISO plus 896 MiB FAT must occupy 966 MiB")
print(f"LAYOUT ISO={iso_bytes} FAT={fat_mib}MiB image={compact * 512} bytes (966 MiB)")

space = g['check_recovery_space']
if space("        932 000 000 bytes free\n") != 932_000_000:
    raise AssertionError("mtools free-space count")
for listing in ("600 000 000 bytes free\n", "free space unavailable\n"):
    try:
        space(listing)
    except SystemExit:
        pass
    else:
        raise AssertionError("insufficient or unverified FAT free space accepted")

# 106 KiB in memory. Match the hybrid's separated 176-entry arrays, and give
# GPT5 a nonzero GUID so corruption of its identity is covered on both sides.
total = 207
arr = bytearray(entry_count * 128)
arr[4 * 128:4 * 128 + 16] = g['BASIC_DATA']
arr[4 * 128 + 16:4 * 128 + 32] = bytes.fromhex('112233445566778899aabbccddeeff00')
struct.pack_into('<QQ', arr, 4 * 128 + 32, 64, 72)
h = dict(sig=b'EFI PART', rev=65536, hsize=92, cur=1, alt=total-1, first=64,
         last=total-array_sectors-2, guid=b'1'*16, entries=20, count=entry_count,
         esize=128, ecrc=zlib.crc32(arr))
image = bytearray(total*512)
image[512:1024] = g["pack_header"](h)
image[20*512:64*512] = arr
backup_entries = total-array_sectors-1
image[backup_entries*512:-512] = arr
image[-512:] = g["pack_header"](dict(h,cur=total-1,alt=1,entries=backup_entries))
class Fixture:
    st_size = len(image)
    def stat(self):
        return self
    def open(self, mode):
        if mode != "rb":
            raise AssertionError("read-only fixture")
        return io.BytesIO(image)
verify = lambda: g["verify_headers"](Fixture(),h,arr,total)
verify()
for at in (512, 20*512 + 4*128 + 16, backup_entries*512 + 4*128 + 16, -512):
    image[at] ^= 1
    try:
        verify()
    except SystemExit:
        pass
    else:
        raise AssertionError("changed header or entries accepted")
    image[at] ^= 1
print("PASS compact target sizing, 966 MiB layout, 3 invalid geometries, FAT free-space gate,")
print("     both separated GPT arrays and headers, 4 damaged headers/GPT5 GUIDs refused")
