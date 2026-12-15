#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# From display/ under project storage lock. Pick a fresh output directory.
set -eu
test "${1:-}" != ""
mkdir -- "$1"
export TMPDIR="$(realpath "$1")"
cc=(gcc -std=c11 -Wall -Wextra -Werror -g -O2 -pthread -I../userspace)
common=(display.c ../userspace/root_hostcall.c -lxcb -lcrypto -lz)
set -x
"${cc[@]}" main.c "${common[@]}" -o "$1/xnu-display"
"${cc[@]}" tests.c "${common[@]}" -lX11 -o "$1/check"
"${cc[@]}" -O1 -no-pie -fsanitize=address,undefined -fno-omit-frame-pointer tests.c "${common[@]}" -lX11 -o "$1/check-san"
sha256sum display.c display.h main.c tests.c build.sh xnu/bsd/kern/xnufb.h ../userspace/root_hostcall.{c,h} "$1"/{check,check-san,xnu-display} > "$1/build.sha256"
