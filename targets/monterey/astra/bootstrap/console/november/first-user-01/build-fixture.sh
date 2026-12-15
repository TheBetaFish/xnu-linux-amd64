#!/bin/sh
set -eu
cd "$(dirname "$0")"
clang -target x86_64-apple-macos12 -c init.S -o init.o
"${XNU_BUILD_ROOT:?}"/research/m1-reassess/prefix/bin/x86_64-apple-darwin-ld -static -arch x86_64 -macosx_version_min 12.0 -e _start -pagezero_size 0x100000000 -o init.unsigned init.o
python3 sign.py
test ! -e root-reproduced.hfs
cp ../hfs-file-read-01/root-xpwn.hfs root-reproduced.hfs
tool=../hfs-file-read-01/xpwn-build/hfsplus
"$tool" root-reproduced.hfs mkdir /sbin
"$tool" root-reproduced.hfs add init /sbin/launchd
"$tool" root-reproduced.hfs chmod 755 /sbin/launchd
"$tool" root-reproduced.hfs ls /sbin
"$tool" root-reproduced.hfs extract /sbin/launchd extracted-reproduced
cmp init extracted-reproduced
fsck.hfsplus -fn root-reproduced.hfs
sha256sum init root-reproduced.hfs
