#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Run under the project lock. Output directory must not already exist.
set -euo pipefail
cd "$(dirname "$0")"
umask 077
ulimit -c 0
out=$1
[[ "$out" =~ ^[a-zA-Z0-9][a-zA-Z0-9._-]*$ ]]
mkdir "$out"
kernel=../build/run-recovery/kernel-x86_64.unstripped
expected=b8255d4f8f95a5592130d517951fac9c31f89e0f1a1df4d372f5403d2edf7ae8
args=(--kernel "$kernel" --sha256 "$expected")
python3 -B kcselect.py hosted "${args[@]}" >"$out/hosted.json"
while IFS= read -r bundle; do args+=(--bundle "$bundle"); done <targets.txt
status=0
python3 -B kcselect.py fusion "${args[@]}" --require-collection >"$out/fusion.json" || status=$?
test "$status" = 3
printf 'fusion --require-collection exit=%s\n' "$status" >"$out/expected-hold.log"
python3 -B - "$kernel" "$expected" "$out" <<'PY'
import sys,json
from pathlib import Path
import inventory as inv
import chains,kcselect
kpath=Path(sys.argv[1])
inv.pin(kpath,sys.argv[2])
out=Path(sys.argv[3])
for profile in ['hosted','fusion']:
    result=json.loads((out/(profile+'.json')).read_text())
    base=json.loads(Path(profile+'.json').read_text())
    chosen=result.pop('selected_source_built_payload')
    base.pop('selected_source_built_payload')
    inv.check(base==result and chosen['sha256']==sys.argv[2],'unexpected integration delta')
    print(profile,chosen)
before=inv.verify_inputs()
report=chains.analyze(inv.member('boot'),inv.member('pageable'),kpath.read_bytes())
inv.check(before==inv.state(),'changed media')
(out/'chains.json').write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
inv.check((out/'chains.json').read_bytes()==Path('chains-first.json').read_bytes(),'new name or geometry differences')
print('Both format 11 sequences match upstream for this input. Same placement and external name counts as R95.')
PY
