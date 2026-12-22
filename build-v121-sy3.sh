#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
src="$root/engine-sources/system3"
build="${ALICE_BUILD_ROOT:-$root/build/system3}"
mkdir -p "$build"
target=${1:?}
case "$target" in
 linux-x86_64) cmake -S "$src/linux-x86_64/engine" -B "$build/$target" -G Ninja -DBUILD_TESTING=OFF -DSYSTEM3_LIBRETRO=ON -DCMAKE_BUILD_TYPE=Release ;;
 linux-arm64) cmake -S "$src/linux-arm64" -B "$build/$target" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=$src/linux-arm64/ARM64Toolchain.cmake" ;;
 android-arm64) cmake -S "$src/android-arm64" -B "$build/$target" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=${ANDROID_NDK:?set ANDROID_NDK}/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-21 -DANDROID_STL=c++_static ;;
 windows-x86_64) cmake -S "$src/windows-x86_64" -B "$build/$target" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=$src/windows-x86_64/mingw-x86_64.cmake" ;;
 *) exit 2 ;;
esac
cmake --build "$build/$target" --target system3_libretro -j "${JOBS:-4}"
