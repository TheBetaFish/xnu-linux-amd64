#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Component test for devices/fb (physical display backend). Claude (Anthropic),
# Astra 1. Cloud or any Linux host. No device node, VT, module or guest.
# usage: run.sh INCLUDE_DIR PINNED_XCB_HOST_C
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
fb=$here/../../../fusion/devices/fb
inc=${1:?include dir with display.h xfb_present.h display-channel.h root_hostcall.h reader.h eight.c main.c xnu/bsd/kern/xnufb.h}
pinned=${2:?pinned runtime-continuation/devices/host.c}
echo "ebf2b63cbf8f541aaabb32ff1fc17129cf03e3b16a9f7cb983803ce6f3fa5f39  $pinned" | sha256sum -c --strict
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
extract() { awk -v tag="$1" '$0 ~ "---- copied from host.c lines "tag" ----"{on=1;next} on && /---- end copy ----/{exit} on' "$fb/host-fb.c"; }
diff <(sed -n 46,79p "$pinned") <(extract 46-79) && echo "PASS: transaction helpers identical to pinned host.c 46-79"
diff <(sed -n 167,326p "$pinned") <(extract 167-326) && echo "PASS: preview..display_serve identical to pinned host.c 167-326"
cc=(gcc -std=c11 -O2 -g -Wall -Wextra -Werror -I"$inc" -I"$fb")
"${cc[@]}" -fstack-protector-strong -D_FORTIFY_SOURCE=3 "$inc/main.c" "$fb/host-fb.c" "$fb/fbdev.c" "$inc/eight.c" \
    -pthread -lcrypto -lz -o "$w/xnu-display-fb"
if ldd "$w/xnu-display-fb" | grep -Eq 'libxcb|libX11|wayland'; then echo "FAIL: X11/Wayland linked"; exit 1; fi
echo "PASS: production reader main.c+host-fb.c+fbdev.c+eight.c builds -Werror without X11 or Wayland"
sha256sum "$w/xnu-display-fb"
"${cc[@]}" -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all \
    "$here/fb-test.c" "$fb/host-fb.c" "$here/fake-fbdev.c" "$inc/eight.c" -pthread -lcrypto -lz -o "$w/fb-test"
mkdir "$w/run"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$w/fb-test" "$w/run"
