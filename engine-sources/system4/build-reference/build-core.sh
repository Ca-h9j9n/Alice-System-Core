#!/usr/bin/env bash
set -euo pipefail
base=$1
target=$2
d="$base/build/cross"
prefix="$d/prefix-$target"
case "$target" in
  android-arm64)
    ndk=/home/user/Android/ndk/android-ndk-r27d
    opts=(-DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=23) ;;
  windows-x86_64)
    opts=(-DCMAKE_TOOLCHAIN_FILE="$d/win.cmake") ;;
  linux-arm64-bookworm)
    gl="$d/bookworm-apt/root/usr/lib/aarch64-linux-gnu"
    opts=(-DCMAKE_TOOLCHAIN_FILE="$d/arm.cmake" "-DXSYS4_EGL_LIBRARIES=$gl/libEGL.so;$gl/libGLESv2.so" "-DCMAKE_SHARED_LINKER_FLAGS=-Wl,-rpath-link,$gl" -DCMAKE_SKIP_RPATH=ON) ;;
esac
cmake -S "$base/xsystem4" -B "$d/core-$target" -G Ninja "${opts[@]}" -DCMAKE_BUILD_TYPE=Release -DXSYS4_LIBRETRO=ON \
  -DXSYS4_CROSS_DEPS="$prefix" -DSDL2_PIC_ARCHIVE="$prefix/lib/libSDL2.a" -DXSYS4_GENERATED_PARSER_DIR="$d/parser"
shift 2
cmake --build "$d/core-$target" -j 6 -- "$@"
