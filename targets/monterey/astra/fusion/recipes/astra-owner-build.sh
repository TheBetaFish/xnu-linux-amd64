#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Astra 1 owner build on the build host: physical-console Linux image, Astra ISO and
# USB image file. Claude (Anthropic) candidate. Owner only; on the designated build host only
# (MASTER-06 section 7). Writes only into NEW_WORK_DIR. Does not boot, does
# not write a disk, does not install anything, does not load a module.
#
#   astra-owner-build.sh LINUX_SOURCE BASE_CONFIG PARENT_ISO NEW_WORK_DIR USB_BYTES LOGICAL_SECTOR [FAT_MIB]
#
# LINUX_SOURCE  NEW_DIR/src from recipes/compose-astra-source.sh: zen-kernel
#               093781a37 (v7.3.5-lqx2) plus the 54 build.100UHhXH overlay
#               files, a plain directory (no .git: setlocalversion would add
#               "-dirty"), pinned as a whole by tree-digest.py
# BASE_CONFIG   build.100UHhXH .config (e9d690b7)
# PARENT_ISO    build.100UHhXH/media/terminal.iso (5c6e54ba)
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd -P)
source "$here/recipes/astra-env.sh"
# --check-host does not make reservations, inspect devices, create a work
# directory, build, or claim that the the build host Windows volume has enough space.
expected=
check_host() {
  local allow_mismatch=$1 t missing=0
  for t in make gcc ld as bison flex bc perl nm modinfo cpio gzip grub-mkrescue xorriso mkfs.fat mmd mcopy grub-script-check python3 readelf; do
    if ! command -v "$t" >/dev/null; then echo "missing tool: $t" >&2; missing=1; fi
  done
  toolchain=$(astra_toolchain) || missing=1
  expected=$(printf '%s\n' 'gcc (Debian 14.2.0-19) 14.2.0' \
    'GNU ld (GNU Binutils for Debian) 2.44' 'GNU assembler (GNU Binutils for Debian) 2.44')
  if [[ $toolchain != "$expected" ]]; then
    printf 'Toolchain differs from R112. Expected:\n%s\nFound:\n%s\n' "$expected" "$toolchain" >&2
    [[ $allow_mismatch == 1 ]] || return 1
  fi
  [[ $missing == 0 ]]
}
if [[ $# == 1 && $1 == --check-host ]]; then
  check_host 0
  printf '%s\n' "$toolchain" "Host tools only. Build inputs, storage, locks and reservation not checked."
  exit 0
fi
[[ $# == 6 || $# == 7 ]] || { echo "usage: $0 LINUX_SOURCE BASE_CONFIG PARENT_ISO NEW_WORK_DIR USB_BYTES LOGICAL_SECTOR [FAT_MIB]" >&2; exit 2; }
case "${ASTRA_STOP_BEFORE_BUILD-0}" in
  0|1) check_only=${ASTRA_STOP_BEFORE_BUILD-0} ;;
  *) echo "ASTRA_STOP_BEFORE_BUILD must be 0 or 1" >&2; exit 2 ;;
esac
src=$(realpath -e -- "$1")
base=$(realpath -e -- "$2")
parent_iso=$(realpath -e -- "$3")
[[ -n $4 && ! -e $4 && ! -L $4 ]] || { echo "need a new work directory" >&2; exit 1; }
work=$(realpath -m -- "$4")
usb_bytes=$5 logical=$6 fat_mib=${7:-2048}
[[ $logical == 512 && $usb_bytes =~ ^[1-9][0-9]{9,12}$ ]] && (( usb_bytes % 512 == 0 )) ||
  { echo "supply exact device bytes and a 512-byte logical sector" >&2; exit 1; }
[[ $fat_mib =~ ^[1-9][0-9]{3,6}$ ]] && (( fat_mib >= 1024 && fat_mib < 2096000 )) ||
  { echo "invalid FAT size in MiB" >&2; exit 1; }
(( usb_bytes > (fat_mib + 2) * 1024 * 1024 + $(stat -c %s -- "$parent_iso") )) ||
  { echo "insufficient room on selected image" >&2; exit 1; }
release=7.3.5-lqx2-xnufusion-astra1
[[ -d $(dirname "$work") && ! -e $work && -f $base && -f $parent_iso ]] ||
  { echo "need regular inputs and a new work directory under an existing directory" >&2; exit 1; }
[[ "$work/" != "$src/"* && "$work/" != "$here/"* && "$src$work" != *[[:space:]:]* ]] ||
  { echo "use separate Kbuild paths without whitespace or colons" >&2; exit 1; }
[[ -d $src/drivers/fki ]] || { echo "$src has no drivers/fki" >&2; exit 1; }
[[ $(hostname -s) == "${XNULINUX_BUILD_HOST:?set the authorized build host}" ]] || { echo "unauthorized build host (MASTER-06 section 7)" >&2; exit 1; }
check_host "$check_only"
(cd "$here"; sha256sum --strict --quiet -c SHA256SUMS)
[[ $(sha256sum <"$base" | cut -d' ' -f1) == e9d690b710703e4c4739350f18ebe0a226da3e2e4de528cb06cb9282c6a5260f ]] ||
  { echo "wrong R112 base configuration" >&2; exit 1; }
# R112 is a composed source view. K/out and a bare drivers/fki directory
# do not establish the identity of the 54 owner overlay inputs.
(cd "$src"; sha256sum --strict --quiet -c "$here/docs/100UHhXH-tree.sha256")
[[ ! -e $src/.git && ! -L $src/.git ]] || { echo "$src is a git work tree; compose a plain view" >&2; exit 1; }
view=$(sed -n 's/^VIEW_SHA256=\([0-9a-f]\{64\}\)$/\1/p' "$here/recipes/compose-astra-source.sh")
[[ $view =~ ^[0-9a-f]{64}$ ]] || { echo "missing or ambiguous source digest" >&2; exit 1; }
actual_view=$(python3 -IB "$here/recipes/tree-digest.py" "$src")
[[ $actual_view == "$view" ]] ||
  { echo "source view is not the composed build.100UHhXH view" >&2; exit 1; }
python3 -IB "$here/recipes/make-astra-media.py" --preflight "$parent_iso"
grub-script-check "$here/boot/grub.cfg"
read -r blocks unit < <(stat -f -c "%a %S" "$(dirname "$work")")
# A temporary FAT image and its copy can coexist. The separate owner
# reservation must still account for actual the build host backing-volume headroom.
need_mib=$(( 12 * 1024 + fat_mib + (usb_bytes + 1048575) / 1048576 ))
(( blocks * unit >= need_mib * 1024 * 1024 )) || { echo "need $need_mib MiB free next to $work" >&2; exit 1; }
mkdir "$work"
exec > >(tee "$work/astra-owner-build.log") 2>&1
printf '%s\n' "$toolchain" >"$work/astra-owner.toolchain"
printf 'source %s\nview %s\n' "$src" "$view" >"$work/astra-owner.source"
"$here/recipes/resolve-physical-config.sh" "$src" "$base" "$work/kbuild"
got=$(make -s -C "$src" O="$work/kbuild" ARCH=x86_64 CC=gcc LOCALVERSION=-xnufusion-astra1 PAHOLE=/nonexistent XNULINUX_FUSION_LOADER_V2=y kernelrelease)
[[ $got == "$release" ]] || { echo "kernelrelease $got, expected $release" >&2; exit 1; }
for sym in CPU_SUP_INTEL CPU_SUP_AMD USER_RETURN_NOTIFIER MODULES XNULINUX_FKI X86_FKI_INTERVAL X86_FKI_INTERVAL_ENTRY MITIGATION_PAGE_TABLE_ISOLATION MITIGATION_RETHUNK DEBUG_ENTRY VT VT_CONSOLE INPUT_EVDEV DEVTMPFS; do
  grep -qx "CONFIG_${sym}=y" "$work/kbuild/.config" || { echo "missing CONFIG_$sym" >&2; exit 1; }
done
if grep -Eq '^CONFIG_X86_FKI_(ENTRY|XROOT)_SELFTEST=y$' "$work/kbuild/.config"; then exit 1; fi
cp "$work/kbuild/.config" "$work/resolved.config"
if [[ $check_only == 1 ]]; then
  if [[ "$toolchain" != "$expected" ]]; then
    echo "TOOLCHAIN MISMATCH: check only, not eligible for owner build"
  fi
  echo "CHECKED: inputs, composed view, resolved configuration and kernelrelease; no image built"
  exit 0
fi
nice -n 10 make -s -C "$src" O="$work/kbuild" ARCH=x86_64 CC=gcc LOCALVERSION=-xnufusion-astra1 PAHOLE=/nonexistent XNULINUX_FUSION_LOADER_V2=y -j"$(nproc)" bzImage modules \
  >"$work/kbuild.log" 2>&1 || { echo "bzImage build failed; see $work/kbuild.log" >&2; tail -40 "$work/kbuild.log" >&2; exit 1; }
cmp "$work/resolved.config" "$work/kbuild/.config"
(cd "$src"; sha256sum --strict --quiet -c "$here/docs/100UHhXH-tree.sha256")
actual_view=$(python3 -IB "$here/recipes/tree-digest.py" "$src")
[[ $actual_view == "$view" ]]
astra_toolchain | cmp - "$work/astra-owner.toolchain"
for f in vmlinux Module.symvers include/config/kernel.release include/generated/utsrelease.h \
         include/generated/autoconf.h scripts/mod/modpost; do
  [[ -s $work/kbuild/$f ]] || { echo "missing Kbuild output: $f" >&2; exit 1; }
done
[[ $(cat "$work/kbuild/include/config/kernel.release") == "$release" ]]
grep -Fxq "#define UTS_RELEASE \"$release\"" "$work/kbuild/include/generated/utsrelease.h"
for f in fki_common fki_x86_contig; do
  grep -Fq -- '-DXNULINUX_FUSION_LOADER_V2=1' "$work/kbuild/drivers/fki/x86_64/.$f.o.cmd" ||
    { echo "missing loader V2 flag for $f" >&2; exit 1; }
done
k=$work/kbuild/arch/x86/boot/bzImage
python3 -I - "$k" "$release" <<'EOF'
import sys
d = open(sys.argv[1], "rb").read()
off = int.from_bytes(d[0x20e:0x210], "little") + 0x200
got = d[off:d.index(b"\0", off)].decode().split()[0]
assert d[0x202:0x206] == b"HdrS" and got == sys.argv[2], got
EOF
build_id=$(LC_ALL=C readelf -n "$work/kbuild/vmlinux" | awk '/Build ID:/{print $3}')
[[ $build_id =~ ^[0-9a-fA-F]{40}$ ]] || { echo "missing or ambiguous Linux build ID" >&2; exit 1; }
printf 'linux build id %s\n' "$build_id" | tee "$work/astra-owner.build-id"
python3 -I "$here/recipes/make-astra-media.py" "$parent_iso" "$k" "$work/media"
python3 -I "$here/recipes/make-usb-image.py" "$work/media/xnu-fusion-astra1-monterey-x86_64.iso" "$fat_mib" \
  "$work/xnu-fusion-astra1-usb.img" "$usb_bytes" "$logical" | tee "$work/usb-image.log"
(cd "$work"; sha256sum astra-owner.source kbuild/.config kbuild/arch/x86/boot/bzImage kbuild/vmlinux kbuild/Module.symvers \
   astra-owner.toolchain resolved.config kbuild/include/config/kernel.release kbuild/include/generated/utsrelease.h \
   kbuild/include/generated/autoconf.h kbuild/scripts/mod/modpost \
   kbuild/drivers/fki/x86_64/.fki_common.o.cmd kbuild/drivers/fki/x86_64/.fki_x86_contig.o.cmd \
   astra-owner.build-id media/astra-media.sha256 media/astra-members.json \
   media/xnu-fusion-astra1-monterey-x86_64.iso xnu-fusion-astra1-usb.img > astra-owner.sha256
 sha256sum --strict --quiet -c astra-owner.sha256)
cat "$work/astra-owner.sha256"
echo "ASTRA USB IMAGE READY  $work/xnu-fusion-astra1-usb.img (not written to any device)"
