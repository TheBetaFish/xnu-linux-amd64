#!/bin/sh
set -eu
cd "$(dirname "$0")"
test "$(git -C xpwn rev-parse HEAD)" = 20c32e5c12d1b22a9d55a59a0ff6267f539b77f4
mkdir -p xpwn-build
gcc -O2 -fcommon -Ixpwn/includes xpwn/common/abstractfile.c xpwn/common/base64.c xpwn/hfs/btree.c xpwn/hfs/catalog.c xpwn/hfs/extents.c xpwn/hfs/xattr.c xpwn/hfs/fastunicodecompare.c xpwn/hfs/flatfile.c xpwn/hfs/hfslib.c xpwn/hfs/rawfile.c xpwn/hfs/utility.c xpwn/hfs/volume.c xpwn/hfs/hfscompress.c xpwn/hfs/hfs.c -lz -o xpwn-build/hfsplus
test ! -e root-reproduced.hfs
cp ../hfs-static-root-replay-01/root.hfs root-reproduced.hfs
printf 'XNULINUX x86_64: first real file read.\n' > probe-reproduced.txt
xpwn-build/hfsplus root-reproduced.hfs add probe-reproduced.txt /probe.txt
xpwn-build/hfsplus root-reproduced.hfs ls /
xpwn-build/hfsplus root-reproduced.hfs extract /probe.txt extracted-reproduced.txt
cmp probe-reproduced.txt extracted-reproduced.txt
fsck.hfsplus -fn root-reproduced.hfs
# Timestamps may differ; compare content, then record each image hash.
sha256sum root-reproduced.hfs probe-reproduced.txt extracted-reproduced.txt
