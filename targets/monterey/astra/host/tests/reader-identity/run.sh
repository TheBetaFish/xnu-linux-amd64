#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Claude (Anthropic), Astra 1 rev3. Usage: run.sh <recovery-runtime-20261212/service>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
svc=$1
w=$(mktemp -d); trap 'rm -rf "$w"' EXIT
(cd "$svc"; sha256sum --strict -c - <<SUMS
eebeeb3e12ada19f02bed875c65d844ab34df1b336cb8f273029fc97212fe106  eight.c
ef46e244653c846c075dd7c87765e160267f22af38d94f5e86c8bbf57183b76a  root_hostcall.h
SUMS
)
gcc -std=c11 -Wall -Wextra -Werror -O2 -I"$svc" -o "$w/identity" "$here/identity.c" "$svc/eight.c" -lcrypto -lz
"$w/identity" "$w"
