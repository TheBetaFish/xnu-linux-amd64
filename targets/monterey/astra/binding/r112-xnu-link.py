#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""R112 Finder metadata repair, derived from the Claude and Codex SIDT relink.
Reuse all seven verified SIDT objects. Only slot 1065 may change from 2167cdf5.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import tempfile

GUARD = runpy.run_path(str(Path(__file__).with_name('r112_guard.py')))
GUARD['require_checks']()

ROOT = Path('/workspace/FUSION-NOVA/inputs/astra-r94-parity-20261212/fusion-kext')            # fusion-kext
CAND = Path(__file__).resolve().parents[1]
DEST = CAND / 'components'
PARTS = ROOT / 'owner/components'
NX = ROOT / 'claude-20261214-pmap-integration/components'
PARENT_BUILD = ROOT / 'owner/evidence/owner-linux/build.Visv5leu'
WS = Path('/workspace')
OLD_PREFIX = __import__('os').environ['XNULINUX_LEGACY_PREFIX']
if not OLD_PREFIX.startswith('/') or not OLD_PREFIX.endswith('/') or OLD_PREFIX == '/':
    raise SystemExit('Expected the original source directory with a trailing slash')
PARENT = '950dcd930ab2bdf3f0128639bfda8d7bc61b4a51e9d65a4e457024ae5942adb7'
CLANG = '172fe7ae3a9a26c6a52adfc4b6f1f9c18e832c284d0ecf30f82d109bbabfcc0a'
LD = '9c5e352a849d835380497b97bf92dd60aa30e3428d212cc42591dfef57c5b7d0'
PINS = {
    NX / 'nx-link-verify.json': '55b76518f5267450fcdad49b939f52bc3da35e4de28e83d13cbcbd7107a8ef59',
    NX / 'nx-qualification.json': '848b609cf5898d8f6549896d0a51b64329f62f592feb3d49db5eff0b22c19f5a',
    PARTS / 'timer-objects.json': '71111727c6b28917e226608b39e23a71404dd026061dc2af1e1a1cf7da305116',
    PARTS / 'timer-link-extra.json': 'a6276f293a691046e3c6c84bdce038e26d55aa34f321e0f09d1117296758515f',
}
DEFINES = ['-DXNUFUSION_DEVELOPMENT=1']
# Objects of the six R112 units as linked into R112 b841a020, copied from
# claude-20261214-r112-integration/components/r112-link-verify.json. The same
# sources, argv, defines and toolchain must give the same bytes here.
R112_KERNEL = 'b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90'
R112_OBJECTS = {
    26: '83e0f81923d91277147e812f0b69313445700da019179a16da902ec4706e4ffe',
    960: '597d6af7fd58c0828bcad1b7b0a3588a8f6dfea152f946aa6678ac08dc8f11c0',
    962: '245ce97ccac0e63a1ecadc3d0ade5e342dbe96b55f9c3a149ad51031b3a5d934',
    893: '70f5a29f612dcc3f3faa97644c6f94d1181d82ddeee2ba4f1c3bd1eb5e3011ce',
    978: 'b4d124708247e5dc63903317ec65fbe675f687594457bb561cf7dd033f3ac28e',
    1117: 'd5e984f953d29a75c409e51762637c28f64a2ed0520737f732fff179d9951656',
}
COB = WS / 'XNULINUX-COOKBOOK/full-build-relocation-20261205'
BSP = WS / 'FUSION-NOVA/inputs/shared-monterey-entry-mailbox-20261211/bsp-runtime'
DT = WS / 'FUSION-NOVA/inputs/shared-monterey-entry-mailbox-20261211/owned-entry-normal-20261212/solution/continuous/build/run-3'
BSD = WS / 'xnufusion-linux-build/fki-common56-kbuild/gpt-monterey-shared-build-20261210/objects/962'
RT = BSP.parent / 'owned-entry-normal-20261212/integrated-continuous-runtime-20261212'
PLAN = COB / 'PLANS/1065'
SIDT = CAND.parent/'sidt-review/components'
UNITS = {
    1065: dict(recipe=PLAN/'RESULT.json',
               recipe_sha='eee86374df0261a1fc07cc02831e6ff3a4a128d0c9a8afd5cec10a9882b19017',
               source=PLAN/'tree/research/m1.5/full-kernel-build-2026-11-25/hfs-source-audit-01/source/core/hfs_catalog.c',
               source_sha='40f061082afa0067d7f8c02a096f86ff49bf933a811cf91069e3ac7bd22687ff',
               object_sha='63b4d424001683fd1bd52ce5816d05121ce5b7545b045204499973dea9856953',
               candidate='hfs_catalog.c',symbols=('_catrec_update','_cat_create')),
    723: dict(recipe=RT / 'monterey/723-trap-5b3fccd4d8.json',
              recipe_sha='1f3a54e20aaabe2f9184026a99958aa27a7df50bd934196401350a865d4ed520',
              source=RT / 'src/xnu/osfmk/i386/trap.c',
              source_sha='baea2ebf5a912a67e3095486ded69f7b2b1b276ebb96c66700a85eada2504dba',
              object_sha='2f9bf96ce53bed339999a0f1b1bf6345ee0c45673e5c45dc55219dccbba63e99',
              candidate='trap.c', symbols=('_user_trap',)),
    26: dict(recipe=ROOT.parent / 'components/hosted/compile-26.json',
              recipe_sha='49b360932dafd20dde15d56b3e3ad3a9d0198777fb7c542e52e88018ad413ae9',
              source=ROOT.parent / 'src/xnu/bsd/kern/bsd_init.c',
              source_sha='e8ad2d5a93ea90167182c1f1fcfb30b110a419dfd07b9ad9a7842c393b967af1',
              object_sha='7f988da0368f99f452cd2e1b1837a110570b0176c16fc6edb56cbda73525612f',
              candidate='bsd_init.c', symbols=('_bsdinit_task',)),
    960: dict(recipe=DT / 'objects-1/IOPlatformExpert.json',
              recipe_sha='1daf0133eba5aa192bc34b397917f4ab83c39713d13417c3a3bcee88ad31796f',
              source=DT / 'xnu/iokit/Kernel/IOPlatformExpert.cpp',
              source_sha='cf0564499047d4bdf068f0ecf2ed5420f2d1732cc9cc5e43499d379965ab7435',
              object_sha='3e6c47646596aaf3287b8bcf826238ab9b6474eb1f2d62f3d1a57a5034a8ca35',
              candidate='IOPlatformExpert.cpp', symbols=('_xnufusion_no_dt_nvram',)),
    962: dict(recipe=BSD / 'RESULT.json',
              recipe_sha='9d5e10aaeb3752f361d5eb10bd27ee9ff1924751239c7bdef84d67ec3913519b',
              source=BSD / 'tree/research/m2/boot-descriptors-dp108-v2/IOKitBSDInit.cpp',
              source_sha='75506bb04304d8af9dabde6cca97a9ba32d86e3fa0d1063cf59c7aba89d4d52a',
              object_sha='f24f941c432500d1e4673ff7c1a7176c3d0dee5ecc63c01fda365b99b24958b9',
              candidate='IOKitBSDInit.cpp', symbols=('_IOFindBSDRoot', '_IOSetRecoveryBoot')),
    893: dict(recipe=COB / 'PLANS/893/RESULT.json',
              recipe_sha='09b31fa0351cf63ab09d5cd6186034af7928af38c8874b34cef71acc11ae2c13',
              source=COB / 'PLANS/893/tree/research/m1/xnu/iokit/Kernel/IOStartIOKit.cpp',
              source_sha='5466908f4467993c45b8f7571649c54010a156c981b4e77d08369ba783b810a3',
              object_sha='9cb55265a4378cf50e94e329281f90825550956aab58ffc01c9d35bad411a0d5',
              candidate='IOStartIOKit.cpp', symbols=('_IOKitInitializeTime',)),
    978: dict(recipe=COB / '11/978/RESULT.json',
              recipe_sha='1ea3a14638a26bec909db12760e3596ae62b24bfc606a40f2a04f035623deb99',
              source=COB / '11/978/tree/research/m1.5/full-kernel-build-2026-11-25/ramdisk-root-media-01/IOService.cpp',
              source_sha='1fe73fd3d74309bdc769c55273ba0bd8368c363cac4634d9913871728be2a611',
              object_sha='70bd059fca2de8b5960a5fcbc9e810d6a7bb6346d6741043afce6ccedeeed0a7',
              candidate='IOService.cpp', symbols=('__ZN9IOService14doServiceMatchEj',)),
    1117: dict(recipe=BSP / 'build/run-final/compile-1117.json',
               recipe_sha='9a0b7686eb286d15bc4fcbb72747da1ae95e02acc6bd4b4774f94719b8fa538a',
               source=BSP / 'xnu/iokit/Kernel/BeringiaPlatform.cpp',
               source_sha='765eb9cccbcfaa1c0bc86b19f28fc99293f6fd4202c1c0cf3a036f6b3a37342a',
               object_sha='1ab17fc3cc11ddb94a16cf229aae694f0ad6c8a4f2f588f17f944b6758e97fd0',
               candidate='BeringiaPlatform.cpp', symbols=('_xnufusion_platform_nvram_absent',)),
}


def sha(path):
    with Path(path).open('rb') as src:
        return hashlib.file_digest(src, 'sha256').hexdigest()


def pin(path, digest):
    if sha(path) != digest:
        raise ValueError(f'Unexpected identity: {path}')


def read(path):
    return json.loads(Path(path).read_bytes())


def out(name):
    return DEST / ('r112-' + name)


def put(path, data):
    if path.is_symlink():
        raise ValueError(f'Unexpected symlink: {path}')
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        tmp.write(data)
    os.replace(tmp.name, path)


def save(name, value):
    put(out(name), (json.dumps(value, indent=2) + '\n').encode())


def local(value):
    return value.replace(OLD_PREFIX, str(WS) + '/')


def argument(args, flag, value):
    if args.count(flag) != 1:
        raise ValueError(f'Expected one {flag}')
    args[args.index(flag) + 1] = str(value)


def execute(args, cwd, logname):
    p = subprocess.run(args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    put(out(logname), p.stdout)
    if p.returncode:
        raise RuntimeError(f'{logname}: {args[0]} exited {p.returncode}: {p.stdout[-3000:]!r}')


def compile_unit(slot, unit, overlay):
    """Compile slot's retained argv; overlay=None rebuilds the original."""
    recipe = read(unit['recipe'])
    if slot in (26, 723, 960):
        assert not recipe.get('env') and 'index' not in recipe
    else:
        assert recipe['index'] == slot
    args = [local(a) for a in recipe['argv']]
    cwd = local(recipe['cwd'])
    pin(args[0], CLANG)
    assert args.count(str(unit['source'])) == 1
    if slot == 723:
        # The retained translation unit already maps beringia_hosted.h.
        base = WS / 'FUSION-NOVA/inputs/shared-linux-x86-mm-interval-20261211'
        header = base / 'build/monterey/header-723.json'
        assert args.count('-ivfsoverlay') == 1
        assert args[args.index('-ivfsoverlay') + 1] == str(header)
        pin(header, 'b139d3649ea5d571aa586b56de0d7619a27f0ddbec0647815bbf98f124688254')
        pin(base / 'xnu/EXTERNAL_HEADERS/beringia_hosted.h', 'ffc2227ccbe0c01dc23c89d7174ca081cbafa171d82e9802d759dbd427cbe461')
    else:
        assert '-ivfsoverlay' not in args
    tag = f'{slot}-{"candidate" if overlay else "original"}'
    argument(args, '-o', out(tag + '.o'))
    argument(args, '-MF', out(tag + '.d'))
    if overlay:
        # Development relink: the candidate units' traces compile in. A
        # production relink omits this define (recorded in the receipt).
        args += ['-ivfsoverlay', str(overlay), '-Werror=builtin-memcpy-chk-size']
        if slot in (960, 1117):
            args += ['-DXNUFUSION_R112_NO_NVRAM=1']
    save(tag + '-compile.json', dict(argv=args, cwd=cwd, recipe=str(unit['recipe'])))
    execute(args, cwd, tag + '-compile.log')
    return out(tag + '.o')


def main():
    if ROOT != Path.cwd():
        raise ValueError('Run from fusion-kext.')
    GUARD['require_lock']()
    pair = GUARD['platform_pair'](CAND)
    pin(CAND / 'xnu/trap.c', '0a25ee274eb367732af60f6cf1d47df98c6ba949b5dfdedf3e00fd16ec66eb5c')
    DEST.mkdir(exist_ok=True)
    stamp = out('link-verify.json')

    verify = read(NX / 'nx-link-verify.json')
    assert verify['candidate'] == PARENT
    for name, digest in verify['outputs'].items():
        pin(NX / name, digest)
    pin(PARENT_BUILD / 'private/lib/firmware/xnu/kernel-x86_64.macho', PARENT)
    objects = read(PARTS / 'timer-objects.json')
    rows = (NX / 'nx-link.filelist').read_text().splitlines()
    assert len(rows) == len(objects) == 1118
    for path, digest in PINS.items():
        pin(path, digest)
    # The R112 set is timer-objects.json with slot 667 replaced by nx-pmap.o.
    expected = dict(objects)
    [replaced] = [k for k in objects if k not in rows]
    assert replaced == str(PARTS / 'kalloc-seal.o') and objects[replaced] == verify['original_object']
    del expected[replaced]
    expected[rows[667]] = verify['object_sha256']
    for row in rows:
        pin(row, expected[row])
    extras = read(PARTS / 'timer-link-extra.json')
    for item in extras:
        pin(item['path'], item['sha256'])

    for slot, unit in UNITS.items():
        pin(unit['recipe'], unit['recipe_sha'])
        pin(unit['source'], unit['source_sha'])
        pin(rows[slot], unit['object_sha'])
        pin(local(read(unit['recipe'])['argv'][0]), CLANG)
    pin(read(NX / 'nx-link.json')['argv'][0], LD)
    # A repeated run reuses an existing relink only after every input above
    # (parent, link set, slot recipes and originals, tools) verified again,
    # and only with the exact candidate sources and recipes it was made from.
    if stamp.exists():
        done = read(stamp)
        for name, digest in done['outputs'].items():
            pin(out(name), digest)
        GUARD['fresh_relink'](done, CAND, Path(__file__).parent)
        if done.get('defines') != DEFINES:
            raise ValueError('existing relink used other defines')
        print('Verified existing R112 IOKit relink', done['candidate'])
        return

    pin(SIDT/'r112-link-verify.json','93e9b75dd4d2e8576d89bad58a91ba64543c878437d21f4dc35b07b85d163587')
    prior=read(SIDT/'r112-link-verify.json')
    assert prior['candidate']=='2167cdf574ea47878c45cfae4ba7cf468cb1784ff9bac10f98ded41ea87a8261'
    pin(SIDT/'r112-kernel-x86_64.unstripped',prior['candidate'])
    pin(SIDT/'r112-link.filelist',prior['outputs']['link.filelist'])
    baseline=(SIDT/'r112-link.filelist').read_text().splitlines()
    assert len(baseline)==len(rows)
    assert {i for i,x in enumerate(rows) if x!=baseline[i]}==set(UNITS)-{1065}==set(map(int,prior['slots']))
    pin(CAND/'xnu/hfs_catalog.c','108053fdc5e28056fc5b3506c618ba0d49c736ee628c332aaac2e09c55fd3d13')
    candidates = {}
    for slot, unit in UNITS.items():
        source = CAND / 'xnu' / unit['candidate']
        assert source.is_file() and not source.is_symlink() and sha(source) != unit['source_sha']
        if slot!=1065:
            entry=prior['slots'][str(slot)]
            pin(source,entry['source_sha256'])
            obj=SIDT/f'r112-{slot}-candidate.o'
            assert str(obj)==baseline[slot]
            pin(obj,entry['object_sha256'])
            if slot in R112_OBJECTS:
                pin(obj,R112_OBJECTS[slot])
            candidates[slot]=obj
            continue
        original = compile_unit(slot, unit, None)
        if sha(original) != unit['object_sha']:
            raise ValueError(f'slot {slot}: original source does not rebuild the linked object')
        overlay = out(f'{slot}-overlay.json')
        save(f'{slot}-overlay.json', {'version': 0, 'use-external-names': False, 'roots': [
            {'type': 'file', 'name': str(unit['source']), 'external-contents': str(source)}]})
        obj = compile_unit(slot, unit, overlay)
        assert sha(obj) != unit['object_sha']
        if slot in R112_OBJECTS and sha(obj) != R112_OBJECTS[slot]:
            raise ValueError(f'slot {slot}: candidate object differs from the R112 object; stop')
        defined = subprocess.check_output(['llvm-nm', '--defined-only', obj], text=True).split()
        for symbol in unit['symbols']:
            assert symbol in defined, (slot, symbol)
        candidates[slot] = obj

    new_rows = list(rows)
    for slot, obj in candidates.items():
        new_rows[slot] = str(obj)
    assert [i for i,row in enumerate(new_rows) if row!=baseline[i]]==[1065]
    assert sha(candidates[1065])!=UNITS[1065]['object_sha']
    put(out('link.filelist'), ('\n'.join(new_rows) + '\n').encode())
    spec = read(NX / 'nx-link.json')
    args = spec['argv']
    pin(args[0], LD)
    assert args[args.index('-undefined') + 1] == 'error' and not spec['env']
    for flag, name in (('-o', 'kernel-x86_64.unstripped'), ('-map', 'map.txt'), ('-filelist', 'link.filelist')):
        assert args[args.index(flag) + 1] == str(NX / ('nx-' + name))
        argument(args, flag, out(name))
    save('link.json', spec)
    execute(args, spec['cwd'], 'link.log')
    kernel = out('kernel-x86_64.unstripped')
    candidate = sha(kernel)
    assert candidate not in (PARENT,prior['candidate'])
    assert not subprocess.check_output(['llvm-nm', '-u', kernel]).strip()
    text = out('map.txt').read_text(encoding='latin1')
    for slot, unit in UNITS.items():
        [index] = re.findall(r'^\[\s*(\d+)\] ' + re.escape(str(candidates[slot])) + r'$', text, re.M)
        for symbol in unit['symbols']:
            assert re.search(r'^0x[0-9a-fA-F]+\s+0x[0-9a-fA-F]+\s+\[\s*' + index + r'\]\s+' +
                             re.escape(symbol) + r'$', text, re.M), symbol
    layout = runpy.run_path(str(ROOT / 'recipes/link-kalloc.py'))['layout']

    def rights(path):
        return {k: seg[4:] for k, seg in layout(path).items()}
    assert rights(kernel) == rights(NX / 'nx-kernel-x86_64.unstripped')
    qual = read(NX / 'nx-qualification.json')
    qual.update(size=kernel.stat().st_size, sha256=candidate)
    save('qualification.json', qual)
    names = ['kernel-x86_64.unstripped', 'map.txt', 'link.filelist', 'link.json', 'link.log', 'qualification.json']
    for slot in (1065,):
        names += [f'{slot}-{k}' for k in ('original.o', 'candidate.o', 'candidate.d', 'overlay.json',
                                          'original-compile.json', 'candidate-compile.json',
                                          'original-compile.log', 'candidate-compile.log')]
    save('link-verify.json', dict(
        parent=PARENT, candidate=candidate, map_sha256=sha(out('map.txt')),
        slots={str(s): dict(source=str(CAND / 'xnu' / u['candidate']),
                            source_sha256=sha(CAND / 'xnu' / u['candidate']),
                            original_source_sha256=u['source_sha'], original_object=u['object_sha'],
                            object_sha256=sha(candidates[s])) for s, u in UNITS.items()},
        recipes={n: sha(Path(__file__).with_name(n)) for n in ('r112-xnu-link.py', 'r112_guard.py')},
        r112_kernel=R112_KERNEL, reused_sidt_slots=sorted(map(int,prior['slots'])), sidt_kernel=prior['candidate'], changed_from_sidt=[1065],
        profile='development', defines=DEFINES, hfs_defines=[], platform_pair=pair, platform_slots=[960,1117],
        unchanged_objects=1118 - len(UNITS), undefined_symbols=[], segment_protections_preserved=True,
        outputs={n: sha(out(n)) for n in names}))
    print('R112 IOKit relink', candidate, 'map', sha(out('map.txt')))


if __name__ == '__main__':
    main()
