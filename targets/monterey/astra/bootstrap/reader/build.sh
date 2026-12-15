#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Run from service/ with the workspace storage lock held. Codex (OpenAI GPT-6), build host.
set -euo pipefail
umask 077
ulimit -c 0
out=$1
mkdir "$out"
exec >"$out/build.log" 2>&1
trap 'echo "$?" > "$out/build.exit"' EXIT
set -x
date -Is
hostname
gcc --version
python3 --version
q=../../../recovery-integration
p=../../../system-integration
export TMPDIR="$(realpath "$out")" PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
sha256sum --strict -c INPUTS.sha256
patch --batch --dry-run -p1 -R <service.patch
sha256sum build.sh joint.sh *.h *.c tests/* service.patch > "$out/sources.sha256"
cc=(gcc -std=c11 -Wall -Wextra -Werror -g -I. -I"$p/display" -I"$q/display")
flags=(-O2 -fstack-protector-strong -D_FORTIFY_SOURCE=3)
san=(-O1 -no-pie -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
for unit in rootd main host eight; do
    "${cc[@]}" "${flags[@]}" -MMD -c "$unit.c" -o "$out/$unit.o"
done
"${cc[@]}" "${flags[@]}" "$out"/{rootd,eight}.o -lcrypto -lz -o "$out/rootd"
"${cc[@]}" "${flags[@]}" "$out"/{main,host,eight}.o -pthread -lxcb -lcrypto -lz -o "$out/xnu-display"
for unit in rootd main; do
    "${cc[@]}" "${san[@]}" -Dopen=test_open -Dfstat=test_fstat -MMD -c "$unit.c" -o "$out/$unit-test.o"
    nm -u "$out/$unit-test.o" >"$out/$unit.imports"
    grep -w test_open "$out/$unit.imports"
    grep -w test_fstat "$out/$unit.imports"
    if grep -E '[[:space:]](__open_2|open|open64|openat)$' "$out/$unit.imports"; then exit 1; fi
done
"${cc[@]}" "${san[@]}" -MMD -c host.c -o "$out/host-test.o"
"${cc[@]}" "${san[@]}" -MMD -c tests/adapter.c -o "$out/adapter.o"
"${cc[@]}" "${san[@]}" -Dread=test_read -Dwrite=test_write -MMD -c eight.c -o "$out/eight-test.o"
nm -u "$out/eight-test.o" >"$out/wire.imports"
grep -w test_read "$out/wire.imports"
grep -w test_write "$out/wire.imports"
"${cc[@]}" "${san[@]}" "$out"/{rootd-test,eight-test,adapter}.o -lcrypto -lz -o "$out/reader-test"
"${cc[@]}" "${san[@]}" "$out"/{main-test,host-test,eight-test,adapter}.o -pthread -lxcb -lcrypto -lz -o "$out/display-test"
sha256sum "$out"/{rootd,xnu-display,reader-test,display-test} > "$out/programs.sha256"
cat "$out/programs.sha256"
read -r pin img < <(tail -1 INPUTS.sha256)
test "$pin" = 184319e0491c68cd9f2cf2a79b531c31ac04fa1d10431bec30a61460bd125064
img=$(realpath "$img")
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1
for mode in headless display; do
    (cd "$out"; timeout -k 2s 20s xvfb-run -a -e "$mode.xlog" -s "-screen 0 1280x1024x24 -nolisten tcp" python3 -Bu ../tests/lifetime.py "$img" "$pin" "$mode") >"$out/$mode.log" 2>&1
    tail -1 "$out/$mode.log"
done
echo "$pin  $img" | sha256sum --strict -c
date -Is
