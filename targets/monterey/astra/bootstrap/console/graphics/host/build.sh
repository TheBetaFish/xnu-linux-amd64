#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# From graphics/host, with project storage lock held. No X server started.
set -eu
export TMPDIR="$PWD"
test ! -e libscreen.so
sha256sum ../../display/{display.c,display.h,xnu/bsd/kern/xnufb.h} adapter.c
gcc -std=c11 -Wall -Wextra -Werror -O2 -fPIC -shared -Wl,-z,defs -pthread \
    -I../../display adapter.c ../../display/display.c -lxcb -o libscreen.so
sha256sum libscreen.so
