#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Preflight repack of the Visv5leu runtime archive with the prepared
controller and relay, in a private copy. No lock, no write outside TMP.

Claude (Anthropic), R112 candidate, revision 3. Runs the generated stage's
own runtime_pair() (build, then readback) on a copy of the parent's
media/readback/boot/runtime.cpio.gz, with the stamped terminal.py and
console.py from stage-SET/controller (and, for waits, the relinked XNU).
Checks with the project's pack.py check(): same members, order, modes and
layout; exactly the expected members changed. Then validates the produced
archive and stage-SET/boot/init with boot-chain-test's package validator
and prints the command for the full boot-chain run over that archive.

Run from P after `r112-SET-owner-stage.py prepare development`:
  python3 -IB claude-20261214-r112-integration/tests/repack-test.py SET TMP
"""
import gzip, json, runpy, shutil, sys
from pathlib import Path

NAME = 'claude-20261214-r112-integration'
change_set, tmp = sys.argv[1], Path(sys.argv[2])  # optional third: --mirror
if change_set not in ('cleanup', 'waits') or tmp.exists():
    sys.exit(__doc__)
cand = Path(NAME).resolve()
g = runpy.run_path(str(cand / f'recipes/r112-{change_set}-owner-stage.py'), run_name='repack_test')
if '--mirror' in sys.argv:
    # Cloud mirror without the Kbuild output: pack.py check() only (pinned
    # by the stage), no gen_init_cpio. Reported as a mirror run.
    print('MIRROR RUN: pack_api() gen_init_cpio identity not checked')
    p = g['OWNER'] / 'boot/pack.py'
    assert g['sha'](p) == '445a22713499d0558c9a98bcb7ac5e00bedff19af7e5fb6e3d0c249935b413aa'
    api = runpy.run_path(str(p))
else:
    api = g['pack_api']()
parent = Path('owner/evidence/owner-linux/build.Visv5leu/media/runtime.cpio.gz.json')
e = tmp / 'build.TESTTEST'
(e / 'private/lib/firmware/xnu').mkdir(parents=True)
(e / 'private/opt/xnulinux').mkdir(parents=True)
(e / 'media/stage/boot').mkdir(parents=True)
shutil.copyfile(g['FIRM'], e / 'private' / g['FW_KEY'])
for name, src in g['CONTROLLER'].items():
    shutil.copyfile(src, e / 'private' / name)
g['runtime_pair'](api, e, True)
(e / 'media/readback/boot').mkdir(parents=True)
shutil.copyfile(e / 'media/stage/boot/runtime.cpio.gz', e / 'media/readback/boot/runtime.cpio.gz')
g['runtime_pair'](api, e, False)
old, new = json.loads(parent.read_text()), json.loads((e / 'media/runtime.cpio.gz.json').read_text())
changed = sorted(k for k in old if old[k] != new[k])
want = sorted(['opt/xnulinux/console.py', 'opt/xnulinux/terminal.py'] +
              (['lib/firmware/xnu/kernel-x86_64.macho'] if change_set == 'waits' else []))
chain = runpy.run_path(str(cand / 'tests/boot-chain-test.py'), run_name='validator')
archive = e / 'media/readback/boot/runtime.cpio.gz'
init = cand / f'stage-{change_set}/boot/init'
chain['validate_package'](archive.read_bytes(), init.read_bytes(), cand)
ok = changed == want and old.keys() == new.keys()
print(json.dumps(dict(set=change_set, members=len(new), changed=changed, expected=want,
                      archive=str(archive), init=str(init), ok=ok), indent=2))
print('next: python3 -IB', cand / 'tests/boot-chain-test.py', cand, '--package', archive, init)
sys.exit(0 if ok else 1)
