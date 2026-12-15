#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Astra 1: the xnu.ko that belongs to the Astra Linux image, and its owner.ids.
# Claude (Anthropic) candidate. Owner only (the build host), after astra-owner-build.sh
# in the same work directory. Builds an external module against that Kbuild
# output; never loads it, never boots, never writes a device. It does not put
# the module into a medium: Recovery returns to the menu only after GPT has
# reviewed the qualified pair this recipe records.
#
#   astra-xnu-module.sh WORK_DIR LOADER_DIR R112_COMPONENTS PARENT_ISO OUT_DIR
#
# WORK_DIR         the finished astra-owner-build.sh directory (kbuild/, astra-owner.sha256),
#                  only read: the WSL module launcher mounts it read-only at the
#                  same path the build used (/work/build), so kbuild/source and
#                  every recorded path keep their meaning
# OUT_DIR          a new directory for xnu-pair/ and xnu-pair.sha256 (Claude,
#                  Astra 1 rev3: the pair no longer writes into the build output)
# LOADER_DIR       fusion-kext/owner/src/loader (as bound to /loader by the R112 recipe)
# R112_COMPONENTS  claude-20261214-r112-integration/components (r112-xnu_owned_input.h,
#                  r112-xnu_vector_input.h, r112-xnu.o)
# PARENT_ISO       build.100UHhXH/media/terminal.iso (Monterey kernel identity)
#
# Pair qualification, each a hard stop:
#  * Linux: kernel.release, UTS_RELEASE and "Linux version" in vmlinux are the
#    Astra release; vmlinux has one GNU build ID; Module.symvers exports the six
#    FKI symbols as plain vmlinux EXPORT_SYMBOL (MODVERSIONS is off).
#  * Loader inputs: the 46 files of docs/100UHhXH-loader-inputs.sha256, with the
#    two R112 headers, exactly as the R112 owner recipe composed /loader.
#  * xnu.o is byte-identical to the reviewed R112 object (54001b19): the loader
#    code does not depend on the Astra configuration (checked in the cloud: the
#    same toolchain gives the same xnu.o for e9d690b7 and the Astra config).
#    A different compiler or binutils fails here and is reported, not adapted.
#  * MODPOST first without the final link, then the module; undefined FKI
#    symbols equal docs/100UHhXH-fki-imports; no CRC sections; vermagic is
#    "<Astra release> SMP preempt "; name xnu, license as R112.
#  * owner.ids (Linux build ID, module build ID, Monterey SHA-256, xnu.ko
#    SHA-256) written once, read back and checked against the files.
# GPT-6 (OpenAI Codex), revision review 2026-12-14. Recheck producer
# receipts and the exact R112 export set. This is not runtime qualification.
set -euo pipefail
umask 077
fail() { printf 'astra-xnu-module: %s\n' "$*" >&2; exit 1; }
trap 'echo "astra-xnu-module: check failed at line $LINENO" >&2' ERR

[[ $# == 5 ]] || { echo "usage: $0 WORK_DIR LOADER_DIR R112_COMPONENTS PARENT_ISO OUT_DIR" >&2; exit 2; }
work=$(realpath -e -- "$1")
loader=$(realpath -e -- "$2")
comp=$(realpath -e -- "$3")
parent_iso=$(realpath -e -- "$4")
[[ -d $5 && ! -L $5 ]] || { echo "OUT_DIR must be an existing directory" >&2; exit 2; }
outdir=$(realpath -e -- "$5")
[[ $outdir != "$work" && $outdir != "$work"/* ]] || { echo "OUT_DIR must be outside the build output" >&2; exit 2; }
here=$(cd "$(dirname "$0")/.." && pwd)
source "$here/recipes/astra-env.sh"
release=7.3.5-lqx2-xnufusion-astra1
XNU_O=54001b1982ed7f04716cadcba085efe3f31bd3eae6bb0e7a65c20e85f8c88ea2
MONTEREY=e6ef620764340d1e6e15bbbdd9e2efd088e99b2fcf73b84030e215be2988125e
out=$work/kbuild
pair=$outdir/xnu-pair
[[ $(hostname -s) == "${XNULINUX_BUILD_HOST:?set the authorized build host}" ]] || { echo "designated owner host only" >&2; exit 1; }
[[ -d $work && -d $loader && -d $comp && -f $parent_iso ]] || fail "regular inputs required"
for f in "$pair" "$outdir/xnu-pair.sha256"; do
  [[ ! -e $f && ! -L $f ]] || fail "$f already exists, preserve this attempt"
done
for t in sha256sum gcc ld as make readelf nm modinfo xorriso cpio gzip python3; do
  command -v "$t" >/dev/null || fail "missing tool $t"
done
(cd "$here"; sha256sum --strict --quiet -c SHA256SUMS)
python3 -IB "$here/recipes/make-astra-media.py" --preflight-parent "$parent_iso"
inputs=$here/docs/100UHhXH-loader-inputs.sha256
imports=$here/docs/100UHhXH-fki-imports
printf '%s  %s\n' \
  51781b3b8543706bc1b8513153efea0db64a42d7d05b8323fe3f5acacb384fe7 "$inputs" \
  5eeacca06a9d065b4ac4f80317899d91133e5a7fb559ef4f935675f7e657f4dc "$imports" \
  "$XNU_O" "$comp/r112-xnu.o" | sha256sum --strict --quiet -c -

# A passing checksum of a partial manifest is not a complete owner build.
required=(astra-owner.source astra-owner.toolchain astra-owner.build-id resolved.config
  kbuild/.config kbuild/vmlinux kbuild/arch/x86/boot/bzImage kbuild/Module.symvers
  kbuild/include/config/kernel.release kbuild/include/generated/utsrelease.h
  kbuild/include/generated/autoconf.h kbuild/scripts/mod/modpost
  kbuild/drivers/fki/x86_64/.fki_common.o.cmd kbuild/drivers/fki/x86_64/.fki_x86_contig.o.cmd)
for f in "${required[@]}"; do
  [[ -s $work/$f && -f $work/$f ]] || fail "missing $work/$f"
  awk -v path="$f" 'NF == 2 && $2 == path { n++ } END { exit n != 1 }' "$work/astra-owner.sha256" ||
    fail "owner receipt does not identify $f exactly once"
done
# Bind the complete manifest to Miko's successful parent attempt. Read the
# fourteen files this module uses, not the unused 31 GB USB image or ISO.
python3 -IB "$here/recipes/verify-module-parent.py" "$work"
astra_toolchain | cmp - "$work/astra-owner.toolchain"
cmp "$work/resolved.config" "$out/.config"
src=$(sed -n 's/^source //p' "$work/astra-owner.source")
view=$(sed -n 's/^VIEW_SHA256=\([0-9a-f]\{64\}\)$/\1/p' "$here/recipes/compose-astra-source.sh")
[[ $view =~ ^[0-9a-f]{64}$ && $src == /* && -d $src && ! -e $src/.git ]] || fail "source view"
printf 'source %s\nview %s\n' "$src" "$view" | cmp - "$work/astra-owner.source"
[[ $(python3 -IB "$here/recipes/tree-digest.py" "$src") == "$view" ]] || fail "source digest"
[[ $(cat "$out/include/config/kernel.release") == "$release" ]] || fail "kernel release"
grep -Fxq "#define UTS_RELEASE \"$release\"" "$out/include/generated/utsrelease.h"
grep -aFq "Linux version $release " "$out/vmlinux"
grep -aFq "$release SMP preempt " "$out/vmlinux"
for sym in MODULES XNULINUX_FKI X86_FKI_INTERVAL X86_64 SMP PREEMPT_BUILD RANDSTRUCT_NONE; do
  grep -qx "CONFIG_${sym}=y" "$out/.config"
done
for sym in MODULE_UNLOAD MODVERSIONS PREEMPT_RT; do
  grep -qx "# CONFIG_${sym} is not set" "$out/.config"
done
for cmd in fki_common fki_x86_contig; do
  grep -Fq -- '-DXNULINUX_FUSION_LOADER_V2=1' "$out/drivers/fki/x86_64/.$cmd.o.cmd"
done
linux_id=$(readelf -n "$out/vmlinux" | awk '/Build ID:/{print $3}')
[[ $linux_id =~ ^[0-9a-f]{40}$ ]] || fail "Linux build ID"
printf 'linux build id %s\n' "$linux_id" | cmp - "$work/astra-owner.build-id"

# Count by symbol. Six rows alone could include a duplicate and a missing
# export, or omit additional fki_* symbols from the comparison.
check_fki_exports() {
  awk 'NR==FNR {need[$1]=1; next}
       $2 ~ /^fki_/ {
         if (!($2 in need) || ++seen[$2] != 1 || NF != 4 || $1 != "0x00000000" ||
             $3 != "vmlinux" || $4 != "EXPORT_SYMBOL") bad=1
         print
       }
       END {for (sym in need) if (seen[sym] != 1) bad=1; exit bad+0}' "$1" "$2"
}
printf '%s  %s\n' "$MONTEREY" "$comp/r112-kernel-x86_64.unstripped" | sha256sum --strict --quiet -c -
if [[ ${ASTRA_CHECK_ONLY:-0} == 1 ]]; then
    check_fki_exports "$imports" "$out/Module.symvers" >/dev/null
    echo "HFS 1065 module preflight OK"
    exit 0
fi
mkdir "$pair"
exec > >(tee "$pair/astra-xnu-module.log") 2>&1
readelf -h "$out/vmlinux" > "$pair/kernel.elf"
grep -Fq "X86-64" "$pair/kernel.elf"
check_fki_exports "$imports" "$out/Module.symvers" > "$pair/fki-versions" ||
  fail "FKI export set, type, namespace or CRC differs from R112"
# Copy only the pinned 46 sources. A stale external Makefile or object
# from another work directory must not change Kbuild's input set.
mkdir "$pair/loader"
while read -r digest rel; do
  case "$rel" in
    xnu-ko/xnu_owned_input.h|xnu-ko/xnu_vector_input.h) input="$comp/r112-${rel##*/}" ;;
    *) input="$loader/$rel" ;;
  esac
  [[ -f $input ]] || fail "missing loader input $input"
  install -D -m 0600 -- "$input" "$pair/loader/$rel"
done < "$inputs"
(cd "$pair/loader"; sha256sum --strict --quiet -c "$inputs")
args=(-C "$src" O="$out" ARCH=x86_64 CC=gcc LOCALVERSION=-xnufusion-astra1 PAHOLE=/nonexistent XNULINUX_FUSION_LOADER_V2=y)
mo=$pair/mo
mkdir "$mo"
ext=("${args[@]}" -j"$(nproc)" W=1 M="$pair/loader/xnu-ko" MO="$mo")
make "${ext[@]}" xnu.o >"$pair/loader.log" 2>&1
if grep -q 'warning:' "$pair/loader.log"; then echo "compiler warnings in the loader" >&2; exit 1; fi
cmp "$mo/xnu.o" "$comp/r112-xnu.o" || { echo "xnu.o differs from the reviewed R112 object (toolchain?)" >&2; exit 1; }
nm -u "$mo/xnu.o" | awk '$NF ~ /^(fki_|bh_)/ {print $NF}' | sort -u >"$pair/fki-imports"
cmp "$pair/fki-imports" "$here/docs/100UHhXH-fki-imports"
make "${ext[@]}" KBUILD_MODPOST_NOFINAL=1 modules >"$pair/modpost.log" 2>&1
[[ ! -e $mo/xnu.ko && -f $mo/Module.symvers && -s $mo/xnu.mod.c ]] || fail "incomplete MODPOST or early link"
make "${ext[@]}" modules >"$pair/module.log" 2>&1
ko=$mo/xnu.ko
[[ -s $ko ]] || fail "no final module"
if grep -Ei '(warning|error):' "$pair/modpost.log" "$pair/module.log"; then
  fail "inspect MODPOST and module diagnostics"
fi
cmp "$mo/xnu.o" "$comp/r112-xnu.o"
(cd "$pair/loader"; sha256sum --strict --quiet -c "$inputs")
readelf -h "$ko" >"$pair/module.elf"
grep -Fq "X86-64" "$pair/module.elf"
modinfo "$ko" >"$pair/module.info"
test "$(modinfo -F name "$ko")" = xnu
test "$(modinfo -F license "$ko")" = Proprietary
test "$(modinfo -F vermagic "$ko")" = "$release SMP preempt "
readelf -SW "$ko" >"$pair/module.sections"
if grep -Eq '[[:space:]](__versions|__version_ext_crcs|__version_ext_names)[[:space:]]' "$pair/module.sections"; then
  echo "unexpected symbol version sections" >&2; exit 1
fi
nm -u "$ko" | awk '$NF ~ /^(fki_|bh_)/ {print $NF}' | sort -u | cmp - "$here/docs/100UHhXH-fki-imports"
module_id=$(LC_ALL=C readelf -n "$ko" | awk '/Build ID:/{print $3}')
[[ $module_id =~ ^[0-9a-f]{40}$ ]] || { echo "module build ID" >&2; exit 1; }
# Verify original parent first, then bind the reviewed replacement.
xorriso -osirrox on -indev "$parent_iso" -extract /boot/runtime.cpio.gz "$pair/parent-runtime.cpio.gz" >/dev/null 2>&1
printf '%s  %s\n' a90663a644c5ab5660bbdc72eba8aa1d1ef78bb8c035822967d4e146ce789211 "$pair/parent-runtime.cpio.gz" |
  sha256sum --strict --quiet -c -
(cd "$pair" && gzip -dc parent-runtime.cpio.gz | cpio -i --quiet --to-stdout lib/firmware/xnu/kernel-x86_64.macho | sha256sum | cut -d' ' -f1) >"$pair/monterey.sha256"
[[ $(cat "$pair/monterey.sha256") == b841a0205a1da8cf94722611857ecca766141186e0d65a7668624d4b2b6f6d90 ]]
mv "$pair/monterey.sha256" "$pair/parent-monterey.sha256"
sha256sum < "$comp/r112-kernel-x86_64.unstripped" | cut -d' ' -f1 > "$pair/monterey.sha256"
[[ $(cat "$pair/monterey.sha256") == "$MONTEREY" ]]
# Preserve the read-only parent extract inside this private owner attempt.
# Recheck every used parent component after Kbuild. Do not reread the
# large, unused USB image a second time.
python3 -IB "$here/recipes/verify-module-parent.py" "$work" "$pair/parent.sha256"
install -m 0400 "$ko" "$pair/xnu.ko"
cmp "$ko" "$pair/xnu.ko"
module_sha=$(sha256sum <"$pair/xnu.ko" | cut -d' ' -f1)
printf '%s\n%s\n%s\n%s\n' "$linux_id" "$module_id" "$MONTEREY" "$module_sha" >"$pair/owner.ids"
chmod 0400 "$pair/owner.ids"
# Readback: every line against the files it names.
mapfile -t ids <"$pair/owner.ids"
[[ ${#ids[@]} == 4 && ${ids[0]} == $(LC_ALL=C readelf -n "$out/vmlinux" | awk '/Build ID:/{print $3}') &&
   ${ids[1]} == $(LC_ALL=C readelf -n "$pair/xnu.ko" | awk '/Build ID:/{print $3}') &&
   ${ids[2]} == "$MONTEREY" && ${ids[3]} == $(sha256sum <"$pair/xnu.ko" | cut -d' ' -f1) ]]
# One record that binds the pair to the proven image of the same Kbuild output.
python3 -IB - "$work" "$pair" "$linux_id" "$module_id" "$MONTEREY" "$module_sha" <<'PY'
import hashlib, json, sys
from pathlib import Path
work, pair = Path(sys.argv[1]), Path(sys.argv[2])
receipt = {}
for line in (work / "astra-owner.sha256").read_text().splitlines():
    digest, name = line.split(None, 1)
    receipt[name.strip()] = digest
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
record = dict(
    format="astra1-xnu-pair-1",
    release="7.3.5-lqx2-xnufusion-astra1",
    bzimage_sha256=receipt["kbuild/arch/x86/boot/bzImage"],
    vmlinux_sha256=receipt["kbuild/vmlinux"],
    module_symvers_sha256=receipt["kbuild/Module.symvers"],
    astra_owner_sha256=sha(work / "astra-owner.sha256"),
    linux_build_id=sys.argv[3], module_build_id=sys.argv[4],
    monterey_sha256=sys.argv[5], xnu_ko_sha256=sys.argv[6],
    xnu_o_sha256=sha(pair / "mo/xnu.o"),
    owner_ids_sha256=sha(pair / "owner.ids"))
for key in ("bzimage_sha256", "vmlinux_sha256"):
    if len(record[key]) != 64:
        raise SystemExit("owner receipt lacks " + key)
(pair / "pair.json").write_text(json.dumps(record, indent=2, sort_keys=True) + "\n")
PY
(cd "$outdir"; sha256sum xnu-pair/pair.json xnu-pair/parent.sha256 xnu-pair/mo/xnu.o xnu-pair/fki-imports xnu-pair/module.info xnu-pair/loader.log xnu-pair/modpost.log xnu-pair/module.log xnu-pair/xnu.ko xnu-pair/owner.ids xnu-pair/fki-versions >xnu-pair.sha256
 sha256sum --strict --quiet -c xnu-pair.sha256)
cat "$outdir/xnu-pair.sha256" "$pair/owner.ids"
echo "XNU PAIR BUILT FOR REVIEW  $pair (not packed, not loaded; Recovery stays out of the menu until reviewed)"
