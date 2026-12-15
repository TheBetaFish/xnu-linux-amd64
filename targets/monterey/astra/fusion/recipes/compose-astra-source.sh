#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Composed Linux source view of build.100UHhXH, reproduced for Astra 1.
# Claude (Anthropic) candidate. Owner tool (the build host) or cloud check. Writes only
# NEW_DIR. Reads the zen-kernel repository and the build overlay; never builds.
#
#   compose-astra-source.sh ZEN_GIT_DIR OVERLAY_DIR NEW_DIR
#
# ZEN_GIT_DIR  a git repository containing commit 093781a37 (tag v7.3.5-lqx2),
#              for example FUSION-NOVA/linux (HEAD 093781a37, its index equals
#              that commit's tree)
# OVERLAY_DIR  owner/evidence/owner-linux/build.100UHhXH/overlay (54 files)
#
# The R112 owner build compiled from a symlink view of FUSION-NOVA/linux with
# the overlay files bound over it and drivers/fki replaced as a whole. This
# reproduces the same bytes as a plain directory: `git archive` of the commit,
# then exactly the 54 overlay files. It is deliberately not a git work tree:
# with CONFIG_LOCALVERSION_AUTO=y, scripts/setlocalversion would append
# "-dirty" to the release inside a modified work tree.
# The result is pinned as a whole (VIEW_SHA256 over every path, mode, symlink
# target and content), not only by the 54 overlay digests.
set -euo pipefail
[[ $# == 3 ]] || { echo "usage: $0 ZEN_GIT_DIR OVERLAY_DIR NEW_DIR" >&2; exit 2; }
zen=$(realpath -e -- "$1")
overlay=$(realpath -e -- "$2")
[[ -n $3 && ! -e $3 && ! -L $3 ]] || { echo "$3 exists; use a new directory" >&2; exit 1; }
here=$(cd "$(dirname "$0")/.." && pwd -P)
source "$here/recipes/astra-env.sh"
commit=093781a37fe2de7f455949068c46dfa4105c9222
VIEW_SHA256=e22731ea1518e0d3b8b0a627be5c2396ccf4335e7a7031a8a7151c2965aa7a17
manifest=$here/docs/100UHhXH-tree.sha256
[[ -f $manifest && $(sha256sum <"$manifest" | cut -d' ' -f1) == 28439c856fe935e2fb08fb7d30c4beedc365cd93298f4dd38dae4119d2d62c29 ]] ||
  { echo "wrong R112 overlay manifest" >&2; exit 1; }
[[ -d $overlay && -d $zen ]] || exit 1
[[ $(git -C "$zen" rev-parse --verify "$commit^{commit}") == "$commit" ]] ||
  { echo "commit $commit not in $zen" >&2; exit 1; }
# The overlay holds exactly the 54 manifest files, nothing else.
diff <(cd "$overlay" && find . \( -type f -o -type l \) -printf '%P\n' | LC_ALL=C sort) \
     <(awk '{print $2}' "$manifest" | LC_ALL=C sort) >/dev/null ||
  { echo "overlay content differs from docs/100UHhXH-tree.sha256" >&2; exit 1; }
(cd "$overlay" && sha256sum --strict --quiet -c "$manifest")
mkdir -p -- "$(dirname -- "$3")"
mkdir -- "$3"
out=$(realpath -e -- "$3")
mkdir "$out/src"
git -C "$zen" -c tar.umask=0022 archive --format=tar "$commit" | tar --no-same-owner -xp -C "$out/src"
[[ ! -e $out/src/drivers/fki ]] || { echo "base already has drivers/fki" >&2; exit 1; }
while read -r _ rel; do
  install -D -m 0644 -- "$overlay/$rel" "$out/src/$rel"
done <"$manifest"
(cd "$out/src" && sha256sum --strict --quiet -c "$manifest")
[[ ! -e $out/src/.git ]]
digest=$(python3 -I "$here/recipes/tree-digest.py" "$out/src")
[[ $digest == "$VIEW_SHA256" ]] || { echo "composed view $digest, expected $VIEW_SHA256" >&2; exit 1; }
[[ $(make -s -C "$out/src" kernelversion) == 7.3.5-lqx2 ]]
echo "$digest  composed-view" >"$out/view.sha256"
echo "COMPOSED VIEW $digest  $out/src"
