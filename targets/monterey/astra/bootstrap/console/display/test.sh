#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# From display/ with the project storage lock held. Private X server only.
set -eu
export TMPDIR="$(realpath "$1")"
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
ulimit -c 0
for program in check check-san; do
    timeout -k 1s 7s xvfb-run -a -e "$1/$program-x.log" -s "-screen 0 1024x768x24 -nolisten tcp" \
        "$1/$program" "$2" "$3" > "$1/$program.log" 2>&1 || {
        r=$?
        printf '%s\n' "$r" > "$1/$program.rc"
        cat "$1/$program.log" "$1/$program-x.log"
        exit "$r"
    }
    printf '0\n' > "$1/$program.rc"
    cat "$1/$program.log"
done
