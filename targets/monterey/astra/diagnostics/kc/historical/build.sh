#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Call under the existing project lock, in a fresh build directory inside kc.
set -eu
here=$(realpath "$(dirname "$0")")
base=$(realpath "$here/../../bsp-runtime/build/loader-z649jfik/view")
output=$(realpath "$1")
case "$output" in "$here"/*) ;; *) exit 2 ;; esac
test -d "$output"
test ! -e "$output/read-payload"
cd "$base"
sha256sum -c <<'END'
57d3cdee10a525ad179311d91a5d6a14115b9b8c32f7d52253e66c6a251d48f0  fki-ko/fki.h
329ae28ded461c5f85b398b7938f9709a68be959c23371ddb90da4c1d492cfde  xnu-ko/macho.h
315ef42ce60eabecf5ab4adde6c7babb354d9f48971e0b541b2fb5f53edb5448  xnu-ko/xnu_payload.c
cb02c4adc00a5b3d72cb8ac4f630a03e07d09c80ce57a8863cca17c469fd5cc6  xnu-ko/xnu_payload.h
b342207d59b434013a2c2e52e575004b6e932ba3785581b07009be9bddc0e6dc  xnu-ko/xrt.h
END
export TMPDIR="$output"
set -x
cc -I xnu-ko -std=gnu11 -Wall -Wextra -Werror -O1 -fsanitize=undefined -fsanitize-undefined-trap-on-error \
    "$here/read-payload.c" xnu-ko/xnu_payload.c -o "$output/read-payload"
sha256sum "$output/read-payload"

