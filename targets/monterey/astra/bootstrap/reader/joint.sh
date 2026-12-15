#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# From service/ under the workspace storage lock, after successful build.sh.
set -euo pipefail
umask 077
ulimit -c 0
out=$1
test "$(cat "$out/build.exit")" = 0
test ! -e "$out/joint.log"
exec >"$out/joint.log" 2>&1
trap 'echo "$?" > "$out/joint.exit"' EXIT
date -Is
sha256sum --strict -c INPUTS.sha256 "$out/sources.sha256" "$out/programs.sha256"
q=../../../recovery-integration
export TMPDIR="$(realpath "$out")" PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$(realpath "$q/user")"
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
digest=$(awk '/\/display-test$/ {print $1}' "$out/programs.sha256")
(cd "$out"; timeout -k 2s 75s xvfb-run -a -e joint.xlog -s "-screen 0 1280x1024x24 -nolisten tcp" python3 -Bu ../tests/transaction.py "$digest")
date -Is
