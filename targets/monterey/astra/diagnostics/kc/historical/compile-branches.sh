#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
cd "$(dirname "$0")"
umask 077
test ! -e native/branches.so
export TMPDIR="$PWD/native"
capstone=/usr/lib/x86_64-linux-gnu/libcapstone.so.5
echo "6db7eb6c4b7899a9f7b236e63f0aec33940fb6c7029384e33d69807e4d5fc201  $capstone" | sha256sum -c -
set -x
cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fsanitize-undefined-trap-on-error \
   -fPIC -shared branches.c "$capstone" -o native/branches.so
sha256sum native/branches.so
python3 -B -c 'import branches;branches.selftest()'

