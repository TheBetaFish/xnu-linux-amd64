#!/usr/bin/env python3
# Astra 2026-12-15 OpenAI Codex. Isolated R112 + slots 723 and 1065 owner candidate.
# SPDX-License-Identifier: GPL-2.0-only
"""Bind the R112 IOKit relink to the Visv5leu worker and loader inputs.

Claude (Anthropic) candidate recipe, derived from
claude-20261214-pmap-integration/recipes/nx-binding.py (itself derived from
timer-binding.py). Parent: build.Visv5leu (XNU 950dcd93, loader xnu.o
a225b2eb, overlay tree ed77b37b, binding nx-binding.json 46789cab). The
candidate kernel comes from r112-xnu-link.py and is accepted only through its
r112-link-verify.json. Unlike the NX relink, the eight XNU units change
code size, so every link address after them can move: the gate returns, the
interrupt stack and the vector header are regenerated from the new image and
map, as timer-binding.py did for the timer relink. The ASSYM block must stay
identical (no structure layout changed). The loader base is owner/src/loader
with the NX headers, checked against build.Visv5leu/loader-inputs.sha256.
Outputs go only to hfs-review/components (r112- prefix).

Run from fusion-kext on the designated build host with the storage lock on fd 9, after r112-xnu-link.py:
    python3 -IB /workspace/FUSION-NOVA/testing/astra-recovery-20261215/hfs-review/recipes/r112-binding.py 9<…/.xnulinux-storage.lock
"""
import importlib.util
import json
import runpy
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path.cwd()
if ROOT != Path('/workspace/FUSION-NOVA/inputs/astra-r94-parity-20261212/fusion-kext'):
    raise ValueError('Run from fusion-kext')
OWNER = ROOT / 'owner'
NXC = ROOT / 'claude-20261214-pmap-integration' / 'components'
CAND = Path(__file__).resolve().parents[1]
DEST = CAND / 'components'
PARENT = OWNER / 'evidence/owner-linux/build.Visv5leu'
WORKER = Path('drivers/fki/x86_64/exec')
OLD = '950dcd930ab2bdf3f0128639bfda8d7bc61b4a51e9d65a4e457024ae5942adb7'
VERIFY_FILE = DEST / 'r112-link-verify.json'
VERIFY = json.loads(VERIFY_FILE.read_bytes())
NEW = VERIFY['candidate']
PARENT_XNU_O = 'a225b2eba557c084f9d91e237edeee57f65c03656c3f3ad050ee5fbf131b8725'
PARENT_TREE = 'ed77b37bdaa402adf2bc49adcf58fa0497c744d50b068db6b372b4a630712414'
PINS = {
    'nx-binding.json': '46789cab43e2d3fb8a49c46a5120000947b19929f616ef5583f4a9addf17ed3e',
    'nx-bsp_identity.h': '0e5a7e938e2798a3b2990ec1305d357544d6cf62530fc705e57b12a158aa1377',
    'nx-xnu_vector_input.h': '2b5acad76948b6c4a1ba09712d9d1e6c0f48ecdcb0ee1fbe3d2fb82e348c1d34',
    'nx-xnu_owned_input.h': '91f6b425d63a08133f618760c70e14d64b2a89194d4ed09439dcfdfb0c69fa36',
}
R112 = {name: VERIFY['outputs'][name] for name in
        ('kernel-x86_64.unstripped', 'map.txt', 'link.filelist', 'qualification.json')}
BASE = 0xffffff8000000000
GUARD = runpy.run_path(str(Path(__file__).with_name('r112_guard.py')))
GUARD['require_checks']()
GUARD['require_lock']()
GUARD['fresh_relink'](VERIFY, CAND, Path(__file__).parent)
spec = importlib.util.spec_from_file_location('loader_recipe', ROOT/'recipes/kalloc-loader.py')
recipe = importlib.util.module_from_spec(spec)
spec.loader.exec_module(recipe)
sha = recipe.sha
assert sha(recipe.generator) == '57fb29fcc222be5011219122872e9721b1ab24945828e6829ecd8a84a2dba793'

for name, pin in PINS.items():
    assert sha(NXC/name) == pin, name
for name, pin in R112.items():
    assert sha(DEST/('r112-' + name)) == pin, name
assert sha(PARENT/'nx-binding.json') == PINS['nx-binding.json']
old_binding = json.loads((NXC/'nx-binding.json').read_bytes())
assert old_binding['kernel'] == OLD and old_binding['outputs']['xnu.o'] == PARENT_XNU_O
assert VERIFY['parent'] == OLD and sorted(VERIFY['slots']) == ['1065', '1117', '26', '723', '893', '960', '962', '978']

def output(name):
    return DEST/('r112-' + name)

def save_once(path, data):
    if path.exists():
        if path.is_symlink() or path.read_bytes() != data:
            raise ValueError(f'candidate output changed: {path}')
    else:
        with path.open('xb') as dest:
            dest.write(data)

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

image = DEST/'r112-kernel-x86_64.unstripped'
digest = sha(image)
assert digest == NEW != OLD and json.loads((DEST/'r112-qualification.json').read_text())['sha256'] == digest
assert sha(PARENT/'private/lib/firmware/xnu/kernel-x86_64.macho') == OLD
assert sha(PARENT/'xnu.o') == PARENT_XNU_O and sha(PARENT/'tree.sha256') == PARENT_TREE
outdir = Path('/workspace/FUSION-NOVA/testing/kbuild-shared-runtime/p01/cloud/run/out')
mod = outdir/(PARENT/'module-directory').read_text().strip()
assert mod.name == 'terminal-loader-build.Visv5leu' and sha(mod/'xnu.o') == PARENT_XNU_O
links = link_symbols(DEST/'r112-map.txt')
stack = [hex(links[name] - BASE) for name in ('_low_intstack', '_low_eintstack')]
idle = gate_return(image, '_vstart')
halt = gate_return(image, '_xnufusion_bsp_halt')
id_header = PARENT/'overlay'/WORKER/'bsp_identity.h'
assert sha(id_header) == PINS['nx-bsp_identity.h']
assert sha(PARENT/'overlay'/WORKER/'xnu_vector_input.h') == PINS['nx-xnu_vector_input.h']
# The IOKit units precede the gates in the link order, so the link addresses can
# move. Replace exactly the four identity values, as timer-binding.py did.
identity = id_header.read_text()
for macro, oldval, newval in zip(('STACK_BEGIN', 'STACK_END', 'IDLE_RETURN', 'HALT_RETURN'),
        [*old_binding['stack'], old_binding['idle'], old_binding['halt']], [*stack, idle, halt]):
    old_line = '#define BH_LINK_' + macro + ' ' + oldval + 'ULL'
    assert identity.count(old_line) == 1, old_line
    identity = identity.replace(old_line, '#define BH_LINK_' + macro + ' ' + newval + 'ULL')
DEST.mkdir(exist_ok=True)

with tempfile.TemporaryDirectory(prefix='r112-bind-') as temp:
    tmp = Path(temp)
    x = tmp/'src/loader/xnu-ko'
    shutil.copytree(OWNER/'src/loader', x.parent)
    owned = x/'xnu_owned_input.h'
    vector = x/'xnu_vector_input.h'
    # Visv5leu built its loader from owner/src/loader with the two NX headers
    # bound over xnu-ko. Recreate exactly that.
    shutil.copyfile(NXC/'nx-xnu_owned_input.h', owned)
    shutil.copyfile(NXC/'nx-xnu_vector_input.h', vector)
    subprocess.run(['sha256sum','--strict','--quiet','-c',PARENT/'loader-inputs.sha256'],cwd=x.parent,check=True)
    abi_lines = lambda header: [l for l in header.read_text().splitlines() if l.startswith('#define XNU_ASSYM_')]
    old_abi = abi_lines(vector)
    owned.write_text(recipe.blob_header(image,digest))
    (tmp/'kernel-x86_64.unstripped').symlink_to(image)
    (tmp/'link.filelist').symlink_to(DEST/'r112-link.filelist')
    new_vec = tmp/'generated-vector.h'
    meta = json.loads(recipe.invoke([sys.executable,'-IB',recipe.generator,DEST/'r112-qualification.json',
                        tmp/'kernel-x86_64.unstripped',owned,new_vec],tmp))
    assert meta['selected']['sha256'] == digest and sha(new_vec) == meta['header_sha256']
    # XNU code only; no struct layout or assym input changed.
    assert len(old_abi) == 52 and abi_lines(new_vec) == old_abi
    new_vec.replace(vector)
    source_members = (OWNER/'fusion/xnu.mod').read_text().splitlines()
    assert source_members == ['./xnu_loader.o','./xnu_payload.o','./xnu_boot.o','./adt.o','./xnu_machine.o']
    shutil.copyfile(OWNER/'fusion/xnu.mod',tmp/'xnu.mod')
    for member in source_members:
        assert sha(mod/member) == old_binding['members'][member], member
        if member != './xnu_loader.o':
            shutil.copyfile(mod/member,tmp/member)
    imports = recipe.build_loader(tmp,x)
    assert imports == recipe.invoke(['nm','-u',PARENT/'xnu.o'],tmp)
    assert sha(tmp/'xnu_loader.o') != old_binding['members']['./xnu_loader.o']
    assert (tmp/'xnu.o').read_bytes().count(bytes.fromhex(digest)) == 1
    assert bytes.fromhex(OLD) not in (tmp/'xnu.o').read_bytes()
    test = (OWNER/'tests/layout.c').read_text()
    assert test.count('16ULL << 20, 256ULL << 20') == 1
    (tmp/'tests').mkdir()
    (tmp/'tests/layout.c').write_text(test.replace('16ULL << 20, 256ULL << 20','256ULL << 20, 256ULL << 20'))
    cc = json.loads((ROOT/'logs/kalloc-loader.json').read_bytes())['layout_argv']
    recipe.invoke(cc,tmp)
    placement = recipe.invoke(['./layout',image,hex(links['_xnufusion_vstart_v1']),
                               'rd=md0 serial=3','terminal.page'],tmp)
    fixups = meta['header_slides'] + len(meta['rx_local_relocations'])
    assert f"RX spans {meta['hash_spans']}, fixups {fixups}," in placement and 'slide 0x10000000' in placement
    (tmp/'bsp_identity.h').write_text(identity)
    outputs = {p.name:p for p in (owned,vector,tmp/'bsp_identity.h',tmp/'xnu_loader.o',tmp/'xnu.o')}
    result = dict(parent=OLD,kernel=digest,idle=idle,halt=halt,stack=stack,
                  inputs={'parent_xnu.o':PARENT_XNU_O,'map.txt':R112['map.txt'],
                          'identity.py':sha(recipe.generator),'link.filelist':R112['link.filelist'],
                          'nx-binding.json':PINS['nx-binding.json'],
                          'r112-link-verify.json':sha(VERIFY_FILE)},
                  outputs={name:sha(path) for name,path in outputs.items()},
                  members={member:sha(tmp/member) for member in source_members},
                  imports=[line.split()[-1] for line in imports.splitlines()],
                  placement=placement,slide='0x10000000',rx_spans=meta['hash_spans'],fixups=fixups,
                  recipes={n:sha(Path(__file__).with_name(n)) for n in ('r112-binding.py','r112_guard.py')})
    for name,path in outputs.items():
        save_once(output(name),path.read_bytes())
    save_once(output('binding.json'),(json.dumps(result,indent=2)+'\n').encode())
    print(placement.strip())
    print('Bound',digest,'loader',result['outputs']['xnu.o'],'gate returns',idle,halt)
