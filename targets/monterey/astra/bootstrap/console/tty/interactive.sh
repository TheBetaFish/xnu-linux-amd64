#!/bin/bash
# SPDX-License-Identifier: MIT
# Local-only DP361 fixture. No Linux terminal commands pass through a host shell.
set -euo pipefail
test -t 0 && test -t 1 || { echo 'Use a local terminal.' >&2; exit 1; }
cd "$(dirname "$(realpath "$0")")"
root=$(realpath ../../..)
test -f "$root/.xnulinux-storage.lock"
exec 9<>"$root/.xnulinux-storage.lock"
flock -w 12 9
umask 077
export TMPDIR="$PWD" PYTHONDONTWRITEBYTECODE=1
echo '988e66d622c8ce15cb0451db764bcaaaad24786fb32dbd8a07a7737b0569bd61  darwin/tty.iso' | sha256sum --strict -c -
echo 'Standalone DP361 test guest. Type exit in dsh, then Ctrl-A x to quit QEMU. Timeout after 5 min.'
exec timeout --foreground -k 3 300 qemu-system-x86_64 \
  -machine pc,accel=tcg -cpu Broadwell-v2 -smp 1 -m 512 \
  -cdrom darwin/tty.iso -boot d -display none -vga std \
  -chardev stdio,id=term,mux=on,signal=off -serial chardev:term \
  -monitor none -nic none -no-reboot
