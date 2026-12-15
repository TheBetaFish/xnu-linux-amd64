#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Builds the physical Recovery reader xnu-display-fb. Claude (Anthropic), Astra 1.
# usage: build.sh MAILBOX_DIR OUT_FILE
#   MAILBOX_DIR = FUSION-NOVA/inputs/shared-monterey-entry-mailbox-20261211
# Owner-run inside the Astra toolroot (Debian GCC 14.2.0-19). Writes only OUT_FILE.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mb=$(cd "${1:?mailbox dir}" && pwd)
out=${2:?output file}
[[ ! -e $out ]] || { echo "refusing to overwrite $out" >&2; exit 1; }
(cd "$mb" && sha256sum --strict -c "$here/INPUTS.sha256")
svc=$mb/owned-entry-normal-20261212/recovery-runtime-20261212/service
inc=$(mktemp -d); trap 'rm -rf "$inc"' EXIT
cp "$mb/runtime-continuation/devices/display-channel.h" "$mb/system-integration/display/display.h" \
   "$mb/recovery-integration/display/xfb_present.h" "$svc"/{root_hostcall.h,reader.h} "$inc/"
mkdir -p "$inc/xnu/bsd/kern"; cp "$mb/system-integration/display/xnu/bsd/kern/xnufb.h" "$inc/xnu/bsd/kern/"
# Preserve the pinned main.c protocol and readiness code. Its one X11-only
# diagnostic belongs to the old backend; change only that literal locally.
python3 -I - "$svc/main.c" "$inc/main.c" <<'PY'
from pathlib import Path
import sys
source = Path(sys.argv[1]).read_bytes()
old = b'Need X11/XWayland, depth 24, native XRGB8888 and evdev key positions'
new = b'Physical display unavailable: /dev/fb0 must provide native 32-bit XRGB8888'
if source.count(old) != 1:
    raise SystemExit('pinned main.c display diagnostic differs')
Path(sys.argv[2]).write_bytes(source.replace(old, new))
PY
gcc -std=c11 -O2 -Wall -Wextra -Werror -fstack-protector-strong -D_FORTIFY_SOURCE=3 \
    -I"$inc" -I"$here" "$inc/main.c" "$here/host-fb.c" "$here/fbdev.c" "$svc/eight.c" \
    -pthread -lcrypto -lz -Wl,-z,relro,-z,now,-z,noexecstack -o "$out"
sha256sum "$out"
