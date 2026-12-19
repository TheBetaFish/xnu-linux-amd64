#!/bin/bash
# Exact-context dry-run only. Does not edit source or build/load a kernel.
set -euo pipefail
cd "$(dirname "$0")/../.."
patch --dry-run --batch --fuzz=0 -p1 -d linux-overlay < diagnostics/recovery/reason-codes.patch
echo "PASS_PATCH_CONTEXT_ONLY"
