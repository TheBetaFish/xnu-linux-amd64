#!/usr/bin/env bash
set -euo pipefail
HERE=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
CLANG="$HERE/install-llvm-x86_64/bin/clang"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cat > "$TMP/builtins.cpp" <<'EOF'
#if !__has_builtin(__builtin_xnu_type_signature)
#error missing __builtin_xnu_type_signature
#endif
#if !__has_builtin(__builtin_xnu_type_summary)
#error missing __builtin_xnu_type_summary
#endif
#if !__has_builtin(__builtin_xnu_types_compatible)
#error missing __builtin_xnu_types_compatible
#endif
#if !__has_attribute(xnu_usage_semantics)
#error missing xnu_usage_semantics attribute
#endif

typedef unsigned long xnu_pointer_word
    __attribute__((xnu_usage_semantics("pointer")));

static_assert(__builtin_xnu_type_signature(int) != 0,
    "XNU type signature builtin did not produce a signature");
static_assert(__builtin_xnu_type_summary(int) != 0,
    "XNU type summary builtin did not produce a summary");
static_assert(__builtin_xnu_types_compatible(int, int),
    "identical types must be compatible");
static_assert(!__builtin_xnu_types_compatible(void, int),
    "void and int are not compatible in the builtin itself");
static_assert(__builtin_xnu_types_compatible(void, void),
    "identical void types must be compatible");
static_assert(__builtin_xnu_types_compatible(void, int) ||
              __builtin_xnu_types_compatible(void, void),
    "XNU typed-allocator expression accepts a void* wildcard");

int xnu_builtin_probe()
{
    return static_cast<int>(sizeof(xnu_pointer_word));
}
EOF
"$CLANG" -target x86_64-apple-macos12.5 -mkernel -std=gnu++1z -c \
    "$TMP/builtins.cpp" -o "$TMP/builtins.o"
file "$TMP/builtins.o"
"$CLANG" --version | head -1
echo "XNU_BUILTINS=PASS"
