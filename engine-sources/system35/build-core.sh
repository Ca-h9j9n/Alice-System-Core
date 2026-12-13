#!/bin/sh
set -eu
root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
target=${1:?specify linux-x86_64, windows-x86_64, android-arm64 or linux-arm64-bookworm}
case "$target" in
    linux-x86_64) set -- ;;
    windows-x86_64)
        set -- "-DCMAKE_TOOLCHAIN_FILE=$root/toolchains/mingw-x86_64.cmake" ;;
    android-arm64)
        : "${ANDROID_NDK:?set ANDROID_NDK to the NDK r27d directory}"
        set -- "-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
          -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-23 -DANDROID_STL=c++_static ;;
    linux-arm64-bookworm)
        set -- "-DCMAKE_TOOLCHAIN_FILE=$root/toolchains/ARM64Toolchain.cmake" ;;
    *) echo "Unknown target: $target" >&2; exit 2 ;;
esac
build="${BUILD_DIR:-$root/build-$target}"
cmake -S "$root/engine" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_DISABLE_FIND_PACKAGE_Intl=ON -DXSYSTEM35_BUILD_LIBRETRO=ON \
  "-DXSYSTEM35_LIBRETRO_DEPS_SOURCE=$root/third-party" "$@"
cmake --build "$build" --target xsystem35 --parallel "${JOBS:-4}"
