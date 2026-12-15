#!/bin/bash
# Resolve the Astra 1 physical-platform kernel configuration (owner, the build host).
# Claude (Anthropic) candidate. Reads the pinned R112 development .config, applies
# config/physical-libreboot-console.fragment with the kernel's own merge_config.sh
# and olddefconfig into a NEW, empty output directory, and refuses unless every
# fragment symbol resolved as requested. Never touches the canonical Kbuild out.
# A full build from the result is a separate owner decision (MASTER-06 section 7).
# Usage: resolve-physical-config.sh LINUX_SOURCE BASE_CONFIG NEW_OUTPUT_DIR
set -euo pipefail
[[ $# == 3 ]] || { echo "usage: $0 LINUX_SOURCE BASE_CONFIG NEW_OUTPUT_DIR" >&2; exit 2; }
src=$(realpath -e -- "$1")
base=$(realpath -e -- "$2")
[[ -f $base && -n $3 && ! -L $3 ]] || { echo "need a regular config and new output directory" >&2; exit 1; }
out=$(realpath -m -- "$3")
here=$(cd "$(dirname "$0")/.." && pwd -P)
source "$here/recipes/astra-env.sh"
frag=$here/config/physical-libreboot-console.fragment
[[ $(sha256sum <"$base" | cut -d' ' -f1) == e9d690b710703e4c4739350f18ebe0a226da3e2e4de528cb06cb9282c6a5260f ]] || { echo "base config is not e9d690b7" >&2; exit 1; }
[[ "$out/" != "$src/"* && "$src$out" != *[[:space:]:]* ]] ||
  { echo "use separate Kbuild paths without whitespace or colons" >&2; exit 1; }
[[ ! -e $out ]] || { echo "$out exists; use a new directory" >&2; exit 1; }
[[ $(make -s -C "$src" kernelversion) == 7.3.5-lqx2 ]] || { echo "unexpected kernel source" >&2; exit 1; }
mkdir -p -- "$(dirname -- "$out")"
mkdir -- "$out"
cp "$base" "$out/.config"
(cd "$out"; "$src/scripts/kconfig/merge_config.sh" -m -O "$out" "$out/.config" "$frag") >"$out/merge.log"
make -s -C "$src" O="$out" ARCH=x86_64 CC=gcc PAHOLE=/nonexistent olddefconfig
bad=0
while IFS= read -r line; do
  case $line in CONFIG_*=*) ;; *) continue ;; esac
  sym=${line%%=*} want=${line#*=}
  if [[ $want == n ]]; then
    grep -qx "# $sym is not set" "$out/.config" || { echo "unresolved: $line" >&2; bad=1; }
  else
    grep -Fxq "$line" "$out/.config" || { echo "unresolved: $line ($(grep -E "^(# )?$sym[= ]" "$out/.config"))" >&2; bad=1; }
  fi
done <"$frag"
[[ $bad == 0 ]] || exit 1
grep -q '=m$' "$out/.config" && { echo "modules selected; the initramfs carries none" >&2; exit 1; }
# Toolchain-independent identity: only compiler, assembler, linker, Rust and
# OpenSSL capability lines may differ from the reviewed resolution (the base
# e9d690b7 differs between Debian gcc 14.2.0-19/binutils 2.44 and Ubuntu gcc
# 14.2.0/binutils 2.42 in exactly these lines).
norm='^CONFIG_(CC_VERSION_TEXT|AS_VERSION|LD_VERSION|RUSTC_[A-Z0-9_]*|OPENSSL_SUPPORTS_[A-Z0-9_]*)='
grep -Ev "$norm" "$out/.config" >"$out/config.normalized"
diff -u "$here/docs/astra1-resolved.config.normalized" "$out/config.normalized" >"$out/config.normalized.diff" ||
  { echo "resolved configuration differs from the reviewed one beyond toolchain lines:" >&2; cat "$out/config.normalized.diff" >&2; exit 1; }
[[ $(sha256sum <"$out/config.normalized" | cut -d' ' -f1) == f9a8b91e4c7d975cc19ab9d17ad4066454b0f0d7343d781686114627ad4c7714 ]]
sha256sum "$out/.config"
