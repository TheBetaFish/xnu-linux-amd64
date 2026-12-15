#!/bin/bash
# Local userspace model. No guest, kernel object, module, device or media.
set -euo pipefail
cd "$(dirname "$0")"
umask 077
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
base=../../linux-overlay/drivers/fki/x86_64/exec/cpu.c
echo "779c21d40ce0a629d6898578f2a6f7cde9ada042c5ce7d3c1bc4939c2564804e  $base" | sha256sum --strict -c -
patch --fuzz=0 --batch --silent -o "$w/cpu.c" "$base" maps-reason.patch
echo "481ed34f081ca94a5f0a3e5cc99c1033abe7261ddf7201cd0100aafecbb553f9  $w/cpu.c" | sha256sum --strict -c -
gcc -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Werror maps-host-check.c -o "$w/model"
"$w/model" > "$w/log"
grep -F 'seq=12 rc=-116 called=0 gen_ok=0' "$w/log"
grep -F 'seq=13 rc=-116 called=1 gen_ok=1' "$w/log"
grep -x 'fails=0' "$w/log"
