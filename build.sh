#!/usr/bin/env bash
set -euo pipefail
src=$(cd -- "$(dirname -- "$0")" && pwd)
target=${1:?specify a target}
cd "$src"
build="${ALICE_BUILD_ROOT:-$src/build}/$target"
mkdir -p "$build/payload"
if (( $# == 4 )); then
    cp -- "$2" "$build/payload/sy3"
    cp -- "$3" "$build/payload/s35"
    cp -- "$4" "$build/payload/sy4"
fi
cd "$build"
section='.section .rodata.alice,"a",%progbits'
align=16384
ext=so
flags=(-fPIC -fvisibility=hidden -Wl,--version-script="$src/exports.map" -Wl,-z,noexecstack -ldl)
case "$target" in
    linux-x86_64) cc=gcc ;;
    linux-arm64-bookworm) cc=aarch64-linux-gnu-gcc ;;
    android-arm64)
        cc="${ANDROID_NDK:?set ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android23-clang"
        flags+=(-Wl,-z,max-page-size=16384)
        ;;
    windows-x86_64)
        cc=x86_64-w64-mingw32-gcc-posix
        section='.section .rdata,"dr"'
        align=16
        ext=dll
        flags=(-static-libgcc)
        ;;
    *) exit 2 ;;
esac
{
    printf '%s\n' "$section"
    for engine in sy3 s35 sy4; do
        printf '.balign %s\n.globl %s_start, %s_end\n' "$align" "$engine" "$engine"
        if [[ "$ext" == so ]]; then
            printf '.hidden %s_start, %s_end\n' "$engine" "$engine"
        fi
        printf '%s_start:\n.incbin "payload/%s"\n%s_end:\n' "$engine" "$engine" "$engine"
    done
} > payloads.S
"$cc" -std=gnu11 -O2 -Wall -Wextra -Werror -shared "$src/core.c" "$src/module.c" payloads.S \
    -o "alice_system_libretro.$ext" "${flags[@]}"
