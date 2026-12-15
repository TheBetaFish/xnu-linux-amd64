#!/usr/bin/env bash
# Initial private packaging stage derived from the original Linux build workflow.
# No kernel compilation, package installation, FKI activation or physical I/O.
set -euo pipefail
BASE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
NOVA="$(dirname -- "$BASE")"
ROOT="$BASE/root"
STAGE="$BASE/stage"
OUT="$BASE/Nova-Linux-foundation.iso"
# Public input verification has no dependency on the historical stage or a local user root.
if [[ $# == 0 ]]; then
    exec python3 "$BASE/check-fusion-inputs.py" "$NOVA/.." --public
elif [[ $# == 2 && $1 == --public-stage ]]; then
    exec python3 "$BASE/verify-stage.py" "$2"
elif [[ $# != 1 || $1 != --private-foundation ]]; then
    echo 'Usage: assemble-linux-foundation.sh [--public-stage DIRECTORY | --private-foundation]' >&2
    exit 2
fi
KVER=7.3.5-2-liquorix-amd64
exec 9<>"$NOVA/../.xnulinux-storage.lock"
flock -n -x 9 || { echo 'STOP: workspace is locked.' >&2; exit 1; }
[[ ! -e "$OUT" && ! -e "$OUT.partial" ]]
[[ "$(du -sx -B1 "$NOVA" | cut -f1)" -lt $((4*1024*1024*1024)) ]]
umask 077
work=$(mktemp -d -- "$BASE/.assembly.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
verify=(python3 "$BASE/verify-stage.py" "$STAGE" --private-foundation --snapshot "$work/stage")
if [[ ! -e "$STAGE/boot/initramfs.cpio.zst" ]]; then
    [[ "$(find "$ROOT/lib/modules/$KVER/kernel" -type f -name '*.ko.zst' | wc -l)" -eq 6825 ]]
    depmod -b "$ROOT" -F "$ROOT/boot/System.map-$KVER" "$KVER" > "$BASE/depmod.log" 2>&1
    gcc -O2 "$NOVA/linux/usr/gen_init_cpio.c" -o "$BASE/gen_init_cpio"
    printf 'nod /dev/console 0600 0 0 c 5 1\nnod /dev/null 0666 0 0 c 1 3\n' > "$BASE/initramfs-nodes.list"
    {
        ( cd "$ROOT"; find . -xdev -print0 | LC_ALL=C sort -z | cpio -o --null --format=newc --owner=0:0 2>"$BASE/cpio.log" )
        "$BASE/gen_init_cpio" "$BASE/initramfs-nodes.list"
    } | nice -n 15 ionice -c3 zstd -q -1 -T1 -o "$work/initramfs.cpio.zst"
    verify+=(--assembled-initramfs "$work/initramfs.cpio.zst")
fi
"${verify[@]}"
# Standard GNU GRUB BIOS/UEFI hybrid image.
nice -n 15 ionice -c3 grub-mkrescue -o "$OUT.partial" -volid XNUNOVA_BASE "$work/stage" > "$BASE/grub-build.log" 2>&1
[[ -s "$OUT.partial" && "$(stat -c %s "$OUT.partial")" -lt $((1024*1024*1024)) ]]
if [[ -f "$work/initramfs.cpio.zst" ]]; then
    ln -- "$work/stage/boot/initramfs.cpio.zst" "$STAGE/boot/initramfs.cpio.zst"
fi
mv -- "$OUT.partial" "$OUT"
( cd "$BASE"; sha256sum Nova-Linux-foundation.iso > Nova-Linux-foundation.iso.sha256 )
xorriso -indev "$OUT" -report_el_torito plain -report_system_area plain > "$BASE/boot-layout.txt" 2>&1
printf 'ISO: %s\n' "$OUT"
du -h "$OUT"
printf 'Nova total: '
du -sh "$NOVA"
printf 'LINUX_FOUNDATION_PACKAGED (not XNU runtime qualification)\n'
