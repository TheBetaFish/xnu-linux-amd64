#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Derive a private paired vector manifest. Run after prepare-normal.py."""
import hashlib
import json
from pathlib import Path
import struct, re, subprocess
import sys

BASE = 0xffffff8000000000
PAGE = 4096
NAMES = {
    'PAGE_RECEIPT': ('_xnufusion_page_receipt', '__TEXT', '__text'),
    'HIGH_RECEIPT': ('_xnufusion_high_receipt', '__TEXT', '__text'),
    'KS_DISPATCH_USER': ('_ks_dispatch_user', '__TEXT', '__text'),
    'KS_DISPATCH_USER_END': ('_ks_dispatch_kernel_with_pop_rax', '__TEXT', '__text'),
    'TIMER': ('__intr_0xec', '__HIB', '__text'),
    'PF': ('_idt64_page_fault', '__HIB', '__text'),
    'GP': ('_idt64_gen_prot', '__HIB', '__text'),
    'UD': ('_idt64_invop', '__HIB', '__text'),
    'BP': ('_idt64_int3', '__HIB', '__text'),
    'CPU_DATA': ('_scdatas', '__DATA', '__data'),
    'KTSS64': ('_master_ktss64', '__HIB', '__desc'),
    'SCFSTKS': ('_scfstks', '__HIB', '__desc'),
    'DIRECT': ('_xnufusion_vstart_v1', '__TEXT', '__text'),
}


def check(condition, reason):
    if not condition:
        raise SystemExit(reason)


def digest(data):
    return hashlib.sha256(data).digest()


def bytes_c(data):
    return ', '.join('0x%02x' % x for x in data)


def name(b):
    return b.rstrip(b'\0').decode('ascii')



def user_abi(image):
    root = Path(__file__).resolve().parents[2]/'integrated-user-pair-20261212'
    unit = Path('/workspace/xnufusion-linux-build/fki-common56-kbuild/gpt-monterey-shared-build-20261210/objects/811')
    inputs = {
        'assym': unit/'config/assym.s',
        'traps': unit/'tree/research/m1/xnu/osfmk/i386/trap.h',
        'idt': root/'src/xnu/osfmk/x86_64/idt64.s'
    }
    header = root/'src/linux/drivers/fki/x86_64/exec/bsp_identity.h'
    wanted = set(re.findall(r'\bXNU_ASSYM_(\w+)', header.read_text()))
    [asm] = [Path(p) for p in (image.parent/'link.filelist').read_text().splitlines() if '/811-idt64-' in p]
    pp = json.loads(asm.with_name(asm.stem+'-cpp.json').read_text())
    check(Path(pp['cwd'])/'assym.s' == inputs['assym'] and str(inputs['idt']) in pp['argv'], 'wrong assembler input')
    inputs['asm_object'] = asm
    inputs['cpp'] = asm.with_suffix('.raw.s')
    check(str(inputs['assym']) in inputs['cpp'].read_text() or '"./assym.s"' in inputs['cpp'].read_text() or '"assym.s"' in inputs['cpp'].read_text(), 'assym not in preprocessing trace')
    abi = {}
    def constant(source, key):
        [v] = re.findall(r'^#define\s+' + key + r'[ \t]+(0x[0-9a-fA-F]+|[0-9]+)\b',
                         inputs[source].read_text(), re.M)
        return int(v, 0)
    for key in sorted(wanted - {'R64_SIZE'}):
        source = 'idt' if key.startswith('HNDL_') else 'traps' if key == 'T_SYSCALL' else 'assym'
        abi[key] = constant(source, key)
        if source == 'assym':
            check(abi[key] == constant(source, key + '_NUM'), 'mismatched ' + key)
    [obj] = [Path(p) for p in (image.parent/'link.filelist').read_text().splitlines()
             if '/682-rtclock-' in p and Path(p).parent == root/'selected']
    inputs['dwarf'] = obj
    def dwarf(option):
        return subprocess.check_output(['llvm-dwarfdump', option, str(obj)], text=True)
    [off] = re.findall(r'DW_AT_type\s+\((0x\w+) "structure "', dwarf('--name=x86_saved_state_t'))
    body = dwarf('--debug-info=' + off)
    check('DW_TAG_structure_type' in body, 'x86_saved_state_t type')
    [size] = re.findall(r'DW_AT_byte_size\s+\((0x\w+)\)', body)
    abi['R64_SIZE'] = int(size, 0)
    check(abi['R64_SIZE'] == abi['R64_TRAPNO'] + abi['ISF64_SIZE'] and
          abi['R64_TRAPNO'] == constant('assym', 'ISS64_OFFSET'), 'state geometry')
    for i, field in enumerate('TRAPNO TRAPFN ERR RIP CS RFLAGS RSP SS'.split()):
        check(constant('assym', 'ISF64_' + field) == 8*i and
              constant('assym', 'R64_' + field) == abi['R64_TRAPNO'] + 8*i, 'ISF ' + field)
    check(all(0 <= x < (65536 if k.startswith(('CPU_', 'TH_', 'KERNEL_', 'INTSTACK_')) else 256) for k, x in abi.items()), 'ABI field overflow')
    return abi, {k: [str(p), digest(p.read_bytes()).hex()] for k,p in inputs.items()}

def main():
    check(len(sys.argv) == 5, 'identity.py QUALIFICATION.json KERNEL GENERATED/xnu-ko/xnu_owned_input.h OUTPUT.h')
    record, image, pin, out = map(Path, sys.argv[1:])
    data = image.read_bytes()
    q = json.loads(record.read_text())
    h = digest(data)
    check(type(q.get('size')) is int and type(q.get('abi')) is int and q == {
        'profile': 'owned-entry-qualification', 'monterey': '8020.140.41',
        'abi': 9, 'size': len(data), 'sha256': h.hex()}, 'wrong qualification or image')
    expected = ('/* SPDX-License-Identifier: APSL-2.0 */\n'
                '/* Generated qualification input. Exclude from general distribution. */\n'
                '#define XNU_OWNED_SIZE %dUL\n'
                'static const u8 owned_digest[SHA256_DIGEST_SIZE] = {\n' % len(data))
    expected += ''.join('\t' + bytes_c(h[i:i + 8]) + ',\n' for i in range(0, 32, 8))
    check(pin.read_bytes() == (expected + '};\n').encode(), 'prepare-normal header mismatch')

    def unpack(fmt, offset):
        return struct.unpack_from('<' + fmt, data, offset)

    magic, cpu, _, kind, count, size, flags, _ = unpack('8I', 0)
    check((magic, cpu, kind) == (0xfeedfacf, 0x1000007, 2) and flags & 0x200000, 'x86_64 PIE required')
    end, pos = 32 + size, 32
    check(end <= len(data), 'commands truncated')
    cmds, segments, sections, header_fix = {}, {}, [], []
    for _ in range(count):
        cmd, n = unpack('II', pos)
        check(n >= 8 and n % 8 == 0 and pos + n <= end, 'invalid command bounds')
        if cmd in (2, 11, 27):
            check(cmd not in cmds and n == {2: 24, 11: 80, 27: 24}[cmd], 'duplicate or invalid command')
            cmds[cmd] = pos
        if cmd == 25:
            raw, va, length, off, filesz, maximum, prot, ns, _ = unpack('16sQQQQIIII', pos + 8)
            seg = name(raw)
            check(seg not in segments and n == 72 + ns * 80 and va >= BASE and va % PAGE == 0
                  and filesz <= length and off + filesz <= len(data) and va + length < BASE + 2**32
                  and prot & ~maximum == 0 and prot & 6 != 6, 'bad segment ' + seg)
            segments[seg] = va, length, off, filesz, maximum, prot
            header_fix.append(pos + 24)
            for idx in range(ns):
                p = pos + 72 + idx * 80
                raw, parent, addr, extent, file_at, _, _, _, attrs = unpack('16s16sQQIIIII', p)
                check(name(parent) == seg and va <= addr and addr + extent <= va + length, 'section bounds')
                sections.append((seg, name(raw), addr, extent, file_at, attrs))
                header_fix.append(p + 32)
        pos += n
    check(pos == end and set(cmds) == {2, 11, 27}, 'missing load commands')
    occupied = sorted((v, v + n) for v, n, *_ in segments.values() if n)
    check(all(a[1] <= b[0] for a, b in zip(occupied, occupied[1:])), 'overlapping segments')
    text, size, at, filesz, maximum, prot = segments['__TEXT']
    check(not at and end <= filesz and (maximum, prot) == (5, 5), 'invalid __TEXT')
    check(segments['__HIB'][4:] == (3, 3) and segments['__DATA'][4:] == (3, 3), 'wrong mutable segment')
    check(unpack('I', cmds[11] + 68)[0] == 0, 'external relocations')
    link = segments['__LINKEDIT']

    def backed(offset, n):
        check(link[2] <= offset <= offset + n <= link[2] + link[3], 'outside __LINKEDIT')

    sym, nsym, string, strings = unpack('4I', cmds[2] + 8)
    backed(sym, nsym * 16)
    backed(string, strings)
    defs = {}
    sought = {spec[0].encode(): key for key, spec in NAMES.items()}
    for i in range(nsym):
        index, typ, sect, _, value = unpack('IBBHQ', sym + i * 16)
        if typ & 0xe0:
            continue
        check(index < strings, 'bad n_strx')
        stop = data.find(b'\0', string + index, string + strings)
        check(stop >= 0, 'bad string')
        key = sought.get(data[string + index:stop])
        if key is None:
            continue
        check(key not in defs and typ == (0x0e if key.endswith('_RECEIPT') else 0x0f) and 0 < sect <= len(sections), 'ambiguous or nonexternal ' + key)
        seg, sec, addr, n, file_at, attrs = sections[sect - 1]
        base, _, offset, backed_bytes, _, _ = segments[seg]
        check((seg, sec) == NAMES[key][1:] and addr <= value < addr + n and (attrs & 255) == 0
              and file_at == offset + addr - base and addr + n <= base + backed_bytes
              and (sec != '__text' or attrs & 0x80000000), 'wrong section ' + key)
        if key.endswith('_RECEIPT'):
            pc = file_at + value - addr
            check(data[pc-3:pc+2] == bytes.fromhex('fb cd 80 fa 9d'), 'page service site')
        defs[key] = value - BASE
    check(defs.keys() == NAMES.keys() and len(set(defs.values())) == len(defs), 'missing or aliased symbol')

    # The loader overrides only __HIB,__text to RX. Its last executable page
    # includes padding. Bind that padding and all file-backed RX segments.
    hib = [s for s in sections if s[:2] == ('__HIB', '__text')]
    check(len(hib) == 1, 'ambiguous __HIB,__text')
    _, _, hstart, hsize, hoff, _ = hib[0]
    hspan = (hsize + PAGE - 1) & -PAGE
    check(hstart % PAGE == 0 and hoff + hspan <= segments['__HIB'][2] + segments['__HIB'][3], 'HIB extent')
    for s in sections:
        if s != hib[0] and s[3]:
            check(s[2] >= hstart + hspan or s[2] + s[3] <= hstart, 'shared HIB page')
    regions = [(hstart, hspan, hoff)]
    for va, length, at, filesz, maximum, prot in segments.values():
        if prot & 4 and length:
            check(maximum == prot == 5 and length == filesz and length % PAGE == 0, 'unexpected RX layout')
            regions.append((va, length, at))

    # Model exactly macho_x86_slide including the retired LC_DYSYMTAB fields.
    # SHA-256 covers all immutable runs. Every intervening fixup must match
    # the selected original value plus this grant's slide, modulo its width.
    table, num = unpack('II', cmds[11] + 72)
    backed(table, num * 8)
    check(num, 'no local relocations')
    reloc_base = next(seg[0] for seg in segments.values() if seg[5] & 2)
    fixes = [(text + v, 8) for v in header_fix]
    retired = text + cmds[11] + 72
    local = []
    for j in range(num):
        delta, info = unpack('iI', table + j * 8)
        width = 1 << ((info >> 25) & 3)
        check((info & 0xf9000000) == 0 and width in (4, 8), 'unsupported local relocation')
        a = reloc_base + delta
        check(occupied[0][0] <= a and a + width <= occupied[-1][1], 'local relocation outside image')
        if any(a < va + n and a + width > va for va, n, _ in regions):
            check(a >= text + end or a + width <= text, 'local relocation in header')
            local.append((a, width))
    fixes += local
    runs, words = [], []
    for va, n, at in sorted(regions):
        block = bytearray(data[at:at + n])
        if va == text:
            block[retired - text:retired - text + 8] = bytes(8)
        cursor = va
        for addr, width in sorted(fixes):
            if addr >= va + n or addr + width <= va:
                continue
            check(cursor <= addr and addr + width <= va + n, 'overlapping or split fixup')
            if cursor < addr:
                runs.append((cursor - BASE, addr - cursor, digest(block[cursor - va:addr - va])))
            value = int.from_bytes(block[addr - va:addr - va + width], 'little')
            words.append((addr - BASE, width, value))
            cursor = addr + width
        if cursor < va + n:
            runs.append((cursor - BASE, va + n - cursor, digest(block[cursor - va:])))
    check(len(words) == len(fixes) and sum(r[1] for r in runs + words) == sum(r[1] for r in regions),
          'incomplete coverage')
    lines = ['/* Private generated image metadata. Do not distribute. */', '#pragma once',
             '#define XNU_VECTOR_DIGEST { ' + bytes_c(h) + ' }',
             '#define XNU_VECTOR_HIB %#xULL' % (hstart - BASE),
             '#define XNU_VECTOR_HIB_BYTES %#xULL' % hsize,
             '#define XNU_VECTOR_LIMIT %#xULL' % (occupied[-1][1] - BASE)]
    lines += ['#define XNU_VECTOR_%s %#xULL' % (key, defs[key]) for key in NAMES]
    abi, sources = user_abi(image)
    check(defs['KS_DISPATCH_USER_END'] > defs['KS_DISPATCH_USER'], 'dispatch range')
    lines += ['#define XNU_ASSYM_%s %dU' % pair for pair in sorted(abi.items())]
    lines += ['#ifdef FKI_BSP_VECTOR_DATA',
              'static const struct { u32 offset, size; u8 hash[32]; } xnu_vector_spans[] = {']
    lines += ['\t{ %#x, %#x, { %s } },' % (a, n, bytes_c(b)) for a, n, b in runs]
    lines += ['};', 'static const struct { u32 offset, width; u64 value; } xnu_vector_fixups[] = {']
    lines += ['\t{ %#x, %d, %#xULL },' % row for row in words]
    lines += ['};', '#endif']
    with out.open('x') as f:
        f.write('\n'.join(lines) + '\n')
    print(json.dumps({'user_abi': abi, 'abi_sources': sources, 'selected': q, 'uuid': data[cmds[27]+8:cmds[27]+24].hex(),
                      'symbols': {NAMES[k][0]: hex(BASE + v) for k, v in defs.items()},
                      'rx_va_bytes_file': [[hex(x) for x in row] for row in sorted(regions)],
                      'rx_local_relocations': [[hex(a), n] for a, n in local],
                      'header_slides': len(header_fix), 'hash_spans': len(runs),
                      'header_sha256': digest(out.read_bytes()).hex()}, indent=2))


if __name__ == '__main__':
    main()
