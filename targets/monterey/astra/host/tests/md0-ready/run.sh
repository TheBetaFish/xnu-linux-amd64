#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Recovery reader readiness (40000 ms) against the unchanged D service
# sources with a fake rootd. Claude (Anthropic), Astra 1. Cloud or any host;
# no device, no module, no guest. Usage: run.sh D_SERVICE_DIR
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
svc=$1
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
(cd "$svc"; sha256sum --strict -c - <<SUMS
6dbf86ea6efcaa6af2036480ca20577bc4c30554cba335c7bae58c2a94daa293  md0_session.c
32fe4e9338443b7faf21bc536c597d102e0e7aa81b8cc52096c5855331948534  md0_deferred.c
99cafc5f369b22856e490aa01addcdc492e8390fa2ec906310cb18b8c783031c  md0_deferred.h
SUMS
)
cp "$svc"/md0_session.c "$svc"/md0_deferred.c "$svc"/md0_deferred.h "$here"/md0_session.h "$here"/driver.c "$w"/
gcc -O2 -Wall -Wextra -Werror -I"$w" -o "$w/driver" "$w"/driver.c "$w"/md0_session.c "$w"/md0_deferred.c
case_() {   # name FAKE DELAY ready_ms expect_rc lo_ms hi_ms
  local out
  out=$(FAKE=$2 FAKE_DELAY=$3 FAKE_LIFE=5 FAKE_LOG="$w/$1.argv" "$w/driver" "$here/fake-rootd" recovery \
        /run/xnufusion/data/com.apple.recovery.boot/BaseSystem.dmg /run/xnufusion/21G83.map "$4")
  local rc=${out#rc=}; rc=${rc%% *}
  local el=${out#*elapsed_ms=}; el=${el%% *}
  local verdict=FAIL
  [[ $rc == "$5" ]] && (( el >= $6 && el <= $7 )) && verdict=ok
  printf '%-34s %-48s %s\n' "$1" "$out" "$verdict"
  [[ $verdict == ok ]]
}
# ETIMEDOUT=-110 EPROTO=-71; a reader that dies before ready: EOF without
# the marker is -EPROTO (zero-length first packet) or -110 if nothing came.
pids=()
case_ ready-immediately   ready 0     40000 0     0     1500 > "$w/1" & pids+=($!)
case_ ready-at-10s        ready 10    40000 0     10000 11500 > "$w/2" & pids+=($!)
case_ ready-at-39s        ready 39    40000 0     39000 40000 > "$w/3" & pids+=($!)
case_ ready-after-40s     ready 41    40000 -110  40000 40500 > "$w/4" & pids+=($!)
case_ dies-before-ready   die   2     40000 -71   2000  3500 > "$w/5" & pids+=($!)
case_ wrong-marker        garbage 0   40000 -71   0     1500 > "$w/6" & pids+=($!)
case_ raw-keeps-10s       ready 11    10000 -110  10000 10500 > "$w/7" & pids+=($!)
out=$(FAKE=ready FAKE_DELAY=0 FAKE_LIFE=2 "$w/driver" "$here/fake-rootd" recovery m p 40000 10000)
printf '%-34s %s\n' reader-dies-during-run "$out"
[[ $out == watch=1\ after_ms=*\ rc=0\ * ]] || { echo FAIL; fail_watch=1; }
fail=${fail_watch:-0}
for p in "${pids[@]}"; do wait "$p" || fail=1; done
cat "$w"/[1-7]
echo "argv: $(cat "$w/ready-immediately.argv")"
[[ $(cat "$w/ready-immediately.argv") == "--ready-fd 3 recovery /run/xnufusion/data/com.apple.recovery.boot/BaseSystem.dmg /run/xnufusion/21G83.map" ]] || fail=1

# Invalid combinations are refused before any process starts.
[[ $(FAKE_LOG="$w/never" "$w/driver" /bin/true recovery-cow a b 40000) == rc=-22* ]] || fail=1
echo "$( ((fail)) && echo FAIL || echo PASS )"
exit $fail
