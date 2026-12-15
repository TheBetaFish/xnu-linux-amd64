#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Run from controller-next/ under the existing storage lock, supplying a fresh output.
set -euo pipefail
umask 077
ulimit -c 0
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
s=../../fusion-dp361-v2-20261212/reader/service
d=../../recovery-runtime-20261212/service/out
m=../../../system-integration
mkdir "$1"
export TMPDIR=$(realpath "$1")
sha256sum --strict -c <<END
32fe4e9338443b7faf21bc536c597d102e0e7aa81b8cc52096c5855331948534  $s/md0_deferred.c
99cafc5f369b22856e490aa01addcdc492e8390fa2ec906310cb18b8c783031c  $s/md0_deferred.h
6dbf86ea6efcaa6af2036480ca20577bc4c30554cba335c7bae58c2a94daa293  $s/md0_session.c
a28d13abe891865921ab6be9612ef6edb2db5e4f3a9628884efb393988aaba89  $s/md0_session.h
e7e6da84e2d45c3d392a4aa08cbec8a809425e3602558ef135a440ab3d901ef5  $d/rootd
8af235a0399ea938b271494c2a73a862fbb49912d23ee93b1b75c87302745ff4  $m/console.py
11065987fa01cf66db241ad9228a89aee57eef0c271e993c493167e11764aa73  $m/tty/darwin/root.hfs
END
hostname
date -Is
gcc --version
python3 -V
set -x
patch -s -o "$1/console.py" --batch --fuzz=0 "$m/console.py" <console.patch
relay=$(sha256sum "$1/console.py" | cut -d' ' -f1)
gcc -O2 -std=c11 -fPIC -shared -fstack-protector-strong -D_FORTIFY_SOURCE=3 -Wall -Wextra -Werror -Wl,-z,relro,-z,now,-z,defs "$s/md0_session.c" "$s/md0_deferred.c" -o "$1/md0.so"
pin=$(sha256sum "$1/md0.so" | cut -d' ' -f1)
sed "s/@MD0_SHA@/$pin/; s/@RELAY_SHA@/$relay/" terminal.py.in > "$1/terminal.py"
python3 -IB checks.py "$1"
sha256sum "$1/"{md0.so,terminal.py,console.py}
