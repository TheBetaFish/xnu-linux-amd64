#!/bin/bash
# Local DP361 optical media only. No module load or network.
set -euo pipefail
umask 077
cd "$(dirname "$(realpath "$0")")"
root=$(realpath ../../..)
test -f "$root/.xnulinux-storage.lock"
exec 9<>"$root/.xnulinux-storage.lock"
flock -w 12 9
test "$#" -le 2
test -n "${DISPLAY:-}" || { echo "Start from your X11 or XWayland session." >&2; exit 1; }
test "$(stat -f -c %T .)" = ext2/ext3
df -B1 . | awk 'NR==2{exit !($3+134217728 < 214748364800 && $4>16240345088)}'
export PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PWD"
sha256sum --strict --quiet -c interactive.SHA256
exec python3 -B live.py "${1:-intel}" "${2:-desktop}"
