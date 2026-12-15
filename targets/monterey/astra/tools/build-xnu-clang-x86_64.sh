#!/usr/bin/env bash
set -euo pipefail

HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
LLVM="$HERE/llvm-project-xnu"
PATCH="$HERE/unixnu-reference/scripts/linux/llvm-xnu-builtin-type.patch"
BUILD="$HERE/build-llvm-x86_64"
PREFIX="$HERE/install-llvm-x86_64"
EXPECTED_COMMIT=58c46bae21181fb4240cf964461bea738d96d50e

actual=$(git -C "$LLVM" rev-parse HEAD)
[[ "$actual" == "$EXPECTED_COMMIT" ]] || {
    echo "Unexpected LLVM commit: $actual" >&2
    exit 2
}
git -C "$LLVM" apply --reverse --check "$PATCH" >/dev/null || {
    echo "The pinned UniXNU XNU-builtin patch is not applied." >&2
    exit 2
}

cmake -G Ninja -S "$LLVM/llvm" -B "$BUILD" \
    -DLLVM_ENABLE_PROJECTS=clang \
    -DLLVM_TARGETS_TO_BUILD=X86 \
    -DCMAKE_BUILD_TYPE=Release \
    -DLLVM_ENABLE_ASSERTIONS=ON \
    -DLLVM_INCLUDE_TESTS=OFF \
    -DLLVM_INCLUDE_EXAMPLES=OFF \
    -DLLVM_INCLUDE_BENCHMARKS=OFF \
    -DCLANG_ENABLE_STATIC_ANALYZER=OFF \
    -DCLANG_ENABLE_ARCMT=OFF \
    -DLLVM_PARALLEL_LINK_JOBS=1 \
    -DCMAKE_C_COMPILER=/usr/bin/clang \
    -DCMAKE_CXX_COMPILER=/usr/bin/clang++ \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"

nice -n 8 ninja -C "$BUILD" -j4 install-clang install-clang-resource-headers

"$PREFIX/bin/clang" --version
