# Astra 2026-12-15 OpenAI Codex. Isolated R112 + slots 723 and 1065 owner candidate.
# SPDX-License-Identifier: GPL-2.0-only
"""Preconditions shared by the R112 candidate recipes. Claude (Anthropic).

Loaded by path (the recipes run with python3 -I, which drops the script
directory from sys.path).
"""
import errno
import fcntl
import hashlib
import json
import os
import sys
from pathlib import Path

LOCK = Path('/workspace/.xnulinux-storage.lock')


def require_checks():
    """The recipes guard with assert; -O would remove every one of them."""
    if not __debug__ or sys.flags.optimize:
        raise SystemExit('Run without -O: these recipes rely on their checks.')


def require_lock(fd=9, lock=LOCK):
    """fd 9 must be the workspace lock and this process must hold it
    exclusively. The project recipe takes it with `exec 9<lock; flock -w 12
    9`; a shared open file description keeps that lock. A lock held by
    anyone else fails here immediately, without waiting."""
    try:
        same = os.path.samefile(f'/proc/self/fd/{fd}', lock)
    except OSError:
        same = False
    if not same:
        raise SystemExit(f'fd {fd} must be {lock}')
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError as exc:
        if exc.errno in (errno.EWOULDBLOCK, errno.EAGAIN):
            raise SystemExit('the workspace lock is held by another process')
        raise


def sha(path):
    with Path(path).open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def platform_pair(cand):
    """The only loader/catalogue pair audited for the no-controller case."""
    root = Path('/workspace/FUSION-NOVA/inputs/astra-r94-parity-20261212/fusion-kext')
    nx = root / 'claude-20261214-pmap-integration/components'
    ws = Path('/workspace')
    inputs = {
        root / 'owner/src/loader/xnu-ko/xnu_boot.c': '4c2f4bc07ff5dbe923a34a7d9aeb0e38b981f25afee5980bb7697f08f37ba72e',
        nx / 'nx-binding.json': '46789cab43e2d3fb8a49c46a5120000947b19929f616ef5583f4a9addf17ed3e',
        ws / 'FUSION-NOVA/testing/kbuild-shared-runtime/p01/cloud/run/out/terminal-loader-build.Visv5leu/xnu_boot.o':
            'ba08b530639abc6d867d7d599fb43bf851e71297491f309ef1e2e63e07d1f30a',
        ws / 'xnufusion-linux-build/fki-common56-kbuild/gpt-monterey-shared-build-20261210/objects/868/object.o':
            'ac7346f6d1ba6cf67c7cc4907478437d25c9ed97228382fefeb7736493f204af',
    }
    for path, digest in inputs.items():
        if sha(path) != digest:
            raise SystemExit(f'R112 platform pairing changed: {path}')
    binding = json.loads((nx / 'nx-binding.json').read_bytes())
    if binding['members']['./xnu_boot.o'] != next(v for k,v in inputs.items() if k.name == 'xnu_boot.o'):
        raise SystemExit('R112 loader member mismatch')
    return {str(k):v for k,v in inputs.items()}


def fresh_relink(verify, cand, recipes):
    """A relink receipt is usable only with the exact candidate sources and
    recipe that produced it. Any later edit to a slot source, the link
    recipe or this guard makes every product derived from it stale."""
    if verify.get('platform_pair') != platform_pair(cand) or verify.get('platform_slots') != [960, 1117]:
        raise SystemExit('relink has no verified platform pair')
    slots = verify.get('slots') or {}
    if sorted(slots) != ['1065', '1117', '26', '723', '893', '960', '962', '978']:
        raise SystemExit('relink receipt: unexpected slot selection')
    for slot, row in slots.items():
        source = Path(cand) / 'xnu' / Path(row['source']).name
        if sha(source) != row['source_sha256']:
            raise SystemExit(f'stale relink: slot {slot} source changed after linking')
    for name, digest in (verify.get('recipes') or {}).items():
        if sha(Path(recipes) / name) != digest:
            raise SystemExit(f'stale relink: {name} changed after linking')
    if sorted(verify.get('recipes') or {}) != ['r112-xnu-link.py', 'r112_guard.py']:
        raise SystemExit('relink receipt does not bind its recipe')
