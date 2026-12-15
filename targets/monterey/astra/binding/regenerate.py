#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only AND MIT
"""Derive private binding headers from either verified R112 link.
This offline step does not authorize a link, boot, or redistribution.
Based on identity.py (MIT), kalloc-loader.py and r112-binding.py (GPL-2.0-only).
Agent GPT-6 (OpenAI Codex), portable input resolution and full-output verification.
"""
import argparse,os,shutil,tempfile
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



def blob_header(image, digest):
    body = ",\n".join("\t" + ", ".join("0x" + digest[i:i+2] for i in range(j, j+16, 2))
                       for j in range(0, 64, 16))
    return ("/* SPDX-License-Identifier: APSL-2.0 */\n"
            "/* Generated qualification input. Exclude from general distribution. */\n"
            f"#define XNU_OWNED_SIZE {image.stat().st_size}UL\n"
            "static const u8 owned_digest[SHA256_DIGEST_SIZE] = {\n" + body + ",\n};\n")

def gate_return(image, name):
    dis = subprocess.check_output(['llvm-objdump', '--disassemble-symbols=' + name, image], text=True)
    [(instruction, after)] = re.findall(r'\bsti\s*\n([0-9a-f]+):\s+cd 80\s+int\s+\$0x80\s*\n([0-9a-f]+):\s+fa\s+cli', dis)
    assert int(after, 16) == int(instruction, 16) + 2
    return hex(int(after, 16) - BASE)

def link_symbols(mapfile):
    targets = {'_low_intstack', '_low_eintstack', '_xnufusion_vstart_v1'}
    result = {}
    for row in mapfile.read_text(encoding='latin1').splitlines():
        fields = row.split()
        if fields and fields[-1] in targets and fields[0].startswith('0x'):
            assert fields[-1] not in result
            result[fields[-1]] = int(fields[0], 16)
    assert result.keys() == targets
    return result

def user_abi(inputs,wanted):
    obj=inputs['dwarf']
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

def derive(record,image,pin,out,inputs,wanted):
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
    abi, sources = user_abi(inputs,wanted)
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
    return (json.dumps({'user_abi': abi, 'abi_sources': sources, 'selected': q, 'uuid': data[cmds[27]+8:cmds[27]+24].hex(),
                      'symbols': {NAMES[k][0]: hex(BASE + v) for k, v in defs.items()},
                      'rx_va_bytes_file': [[hex(x) for x in row] for row in sorted(regions)],
                      'rx_local_relocations': [[hex(a), n] for a, n in local],
                      'header_slides': len(header_fix), 'hash_spans': len(runs),
                      'header_sha256': digest(out.read_bytes()).hex()}, indent=2))



HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
BSP='linux-overlay/drivers/fki/x86_64/exec/'
XKO='loader/xnu-ko/'
PINS={
    # Image, qualification, canonical map and the three distinct output digests.
    'parent':(
        'b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90',
        'e9fdbbd42e280e56e1fc4a448e1349fae3408d95a941e8095922af98fc7d6465',
        '80e181c8058082e9d2626290c4472b1675d1f461ead6acdfb25045b6cc4cd4c8',
        '8fd24cbe64ce563d2dd7ff5418417762a834d54a8d34b926dfcb46ed262980e2',
        'd23d226408e65721368c614ef2b0a82b50ec30839f613544eb76583d2a7c8740',
        '66688e435e499916e0d8d596a840202436812ac66ccb820e7295529c85326c95'),
    'hfs':(
        'e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e',
        '7815775321295177c9bda44acc291fa1d6ad52b75841cca2d7363fb61e21bcc7',
        'b6a8aedf3d699d5d18d1f116bb02eb4dfff854fba3e5aed79150f93e35d95ea2',
        'c52f0cc442c3fce2a51184ee054699f3a5e56e7f9a428e7320fe21ab6d132501',
        '9eb92a2307b920eea28bb6a307b0fcac503e34c30ce50f59a0147030389ca1df',
        '5034a24b46d62750fbba1aee2106941aeaebda1c2662266196e88d8aac268114')
}
PARENT_SLOTS={
    723:'2f9bf96ce53bed339999a0f1b1bf6345ee0c45673e5c45dc55219dccbba63e99',
    1065:'63b4d424001683fd1bd52ce5816d05121ce5b7545b045204499973dea9856953'
}

def sha(p):
    check(p.is_file() and not p.is_symlink(),'Not a regular input: '+str(p))
    return digest(p.read_bytes()).hex()

def exact(p,h):
    check(sha(p)==h,'Input mismatch: '+str(p))
    return p

def validate_map(m,fl,pin):
    # ld64 omits 20 object paths that contribute no live symbols.
    # Use their original slot numbers for comparison across directories.
    prefix,body=m.read_bytes().split(b'# Sections:\n',1)
    rows=prefix.decode().splitlines()
    check(rows[0].startswith('# Path: ') and rows[1:4]==[
        '# Arch: x86_64','# Object files:','[  0] linker synthesized'],'wrong map')
    check(re.fullmatch(r'\[\s*1\] .*/symbolsets\.plist',rows[4]),'wrong link metadata entry')
    slots={p:i for i,p in enumerate(fl)}
    canonical=[]
    for i,line in enumerate(rows[5:],2):
        row=re.fullmatch(r'\[\s*(\d+)\] (.*)',line)
        check(row and int(row[1])==i and row[2] in slots,'wrong object table')
        canonical.append(slots[row[2]])
    check(digest(json.dumps(canonical).encode()+b'\n'+body).hex()==pin,'map mismatch')

def collect(objects,tree):
    obj=objects[811]
    inputs={
        'assym':exact(ROOT/'include/50b636a01f86/assym.s','50b636a01f8666b6d367a6a2635c487dedf0e4fee496cfaa064f13c5a6c2ca58'),
        'traps':exact(ROOT/'upstream/xnu/osfmk/i386/trap.h','1057ee294ea10ddf36adfca40dc11912e001a10ebbe8f85b412c7a5bf5b17c97'),
        'idt':exact(tree/'xnu/osfmk/x86_64/idt64.s','7dfff5f26bb0ae4cbb496857afabd10df2597a2186851b78a4b8a4c3ccd9ef6d'),
        'dwarf':objects[682],'asm_object':obj
    }
    if obj.name=='object.o':
        layout=json.loads((ROOT/'compile/layout.json').read_bytes())
        top=obj.parent/'workspace'
        cdir,sdir=[top/layout['strings'][i] for i in layout['layouts'][811][0][:2]]
        check(all(p.resolve().is_relative_to(top.resolve()) for p in (cdir,sdir)),'slot paths')
        exact(cdir/'assym.s',sha(inputs['assym']))
        exact(sdir/'idt64.s',sha(inputs['idt']))
        trace=obj.parent/'preprocessed.s'
        sha(trace)
        canonical=trace.read_bytes().replace(os.fsencode(top),b'/workspace')
        check(digest(canonical).hex()=='7b1c0d81cdbd58730fb8f1dcf81d2ca09edde10ef9d992cad2045978867707de','811 trace changed')
    else:
        argvfile=exact(obj.with_name(obj.stem+'-cpp.json'),'341a920af177a0048542680bba055d298c8855ac7f13fb096584f360ac7663d5')
        pp=json.loads(argvfile.read_bytes())
        exact(Path(pp['cwd'])/'assym.s',sha(inputs['assym']))
        [idt]=[Path(x) for x in pp['argv'] if x.endswith('/idt64.s')]
        exact(idt,sha(inputs['idt']))
        trace=exact(obj.with_suffix('.raw.s'),'7b1c0d81cdbd58730fb8f1dcf81d2ca09edde10ef9d992cad2045978867707de')
    check(re.search(r'^# \d+ "(?:\./)?assym\.s"',trace.read_text(),re.M),'assym missing in slot 811 trace')
    inputs['cpp']=trace
    return inputs

def main():
    check(__debug__,'Optimized Python mode is not supported')
    os.umask(0o077)
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--profile',choices=PINS,required=True)
    for k in ('tree','link','out'):
        ap.add_argument('--'+k,required=True,type=Path)
    args=ap.parse_args()
    kind=args.profile
    kernel,qsha,mapsha,bsha,osha,vsha=PINS[kind]
    folder=args.link.resolve(strict=True)
    out=args.out.absolute()
    check(not out.exists() and not out.is_symlink(),'Output already exists')
    checkout=next((p for p in ROOT.parents if (p/'.git').exists()),ROOT)
    check(not out.resolve().is_relative_to(checkout),'Keep private output outside the checkout')
    image=exact(folder/'r112-kernel-x86_64.unstripped',kernel)
    m=folder/'r112-map.txt'
    f=folder/'r112-link.filelist'
    sha(m);sha(f)
    fl=f.read_text().splitlines()
    check(len(fl)==len(set(fl))==1118,'wrong object list')
    units=json.loads((ROOT/'compile/recipes.json').read_bytes())['units']
    check([r['slot'] for r in units]==list(range(1118)),'slot coverage')
    overrides=PARENT_SLOTS if kind=='parent' else {}
    objects=[exact(Path(path),overrides.get(i,units[i]['object_sha256'])) for i,path in enumerate(fl)]
    validate_map(m,fl,mapsha)
    inputs=collect(objects,args.tree.resolve(strict=True))
    check(not subprocess.check_output(['llvm-nm','-u',image]).strip(),'undefined symbols')
    links=link_symbols(m)
    values=[hex(links[n]-BASE) for n in ('_low_intstack','_low_eintstack')]
    values.extend(gate_return(image,n) for n in ('_vstart','_xnufusion_bsp_halt'))
    tmpl=exact(HERE/'bsp_identity.h.in','660c70f7d5a01a0d16ca5339c85a53e2fbf1302cdf1312fe34ef4dfc12b35b57').read_text()
    for key,value in zip(('STACK_BEGIN','STACK_END','IDLE_RETURN','HALT_RETURN'),values):
        marker='@'+key+'@'
        check(tmpl.count(marker)==1,'template mismatch')
        tmpl=tmpl.replace(marker,value)
    wanted=set(re.findall(r'\bXNU_ASSYM_(\w+)',tmpl))
    check(len(wanted)==52,'ABI field count')
    expected={BSP+'bsp_identity.h':bsha,XKO+'xnu_owned_input.h':osha,
              BSP+'xnu_vector_input.h':vsha,XKO+'xnu_vector_input.h':vsha}
    if kind=='parent':
        check(expected==json.loads((HERE/'required-generated.json').read_bytes()),'parent pins')
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        temp=Path(temp)
        record=folder/'r112-qualification.json'
        if not record.exists() and not record.is_symlink():
            # link.py produces the input image and map without a historical record.
            # Only accept a record identical to the previously verified bytes.
            record=temp/'qualification.json'
            record.write_text(json.dumps(dict(profile='owned-entry-qualification',
                monterey='8020.140.41',abi=9,size=image.stat().st_size,sha256=kernel),indent=2)+'\n')
        exact(record,qsha)
        stage=temp/'private'
        for d in (BSP,XKO):(stage/d).mkdir(parents=True)
        (stage/BSP/'bsp_identity.h').write_text(tmpl)
        owned=stage/XKO/'xnu_owned_input.h'
        owned.write_text(blob_header(image,kernel))
        vec=stage/XKO/'xnu_vector_input.h'
        meta=json.loads(derive(record,image,owned,vec,inputs,wanted))
        check(meta['selected']['sha256']==kernel and meta['header_sha256']==vsha,'wrong vector')
        check(meta['hash_spans']==69 and meta['header_slides']+len(meta['rx_local_relocations'])==66,'coverage')
        check(meta['symbols']['_xnufusion_vstart_v1']==hex(links['_xnufusion_vstart_v1']),'entry mismatch')
        block=''.join('#define XNU_ASSYM_%s %dU\n'%kv for kv in sorted(meta['user_abi'].items()))
        check(digest(block.encode()).hex()=='6f78ecabc34a27b5cebe72e49628a7ba16292d61d282b1f3b9b0879123fcf02e','ABI mismatch')
        shutil.copyfile(vec,stage/BSP/vec.name)
        for name,pin in expected.items():exact(stage/name,pin)
        exact(image,kernel)
        out.mkdir(mode=0o700)
        for name,pin in expected.items():
            (out/name).parent.mkdir(exist_ok=True,parents=True)
            with (out/name).open('xb') as w:w.write((stage/name).read_bytes())
            exact(out/name,pin)
    print(kind,'verified 1118 objects, 52 ABI fields, 69 spans, 66 fixups, four private headers')

if __name__=='__main__':
    main()
