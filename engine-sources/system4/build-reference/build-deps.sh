#!/usr/bin/env bash
set -euo pipefail
d=$1
old=$2
target=$3
prefix="$d/prefix-$target"
stage="$d/deps-$target"
mkdir -p "$stage" "$prefix/include/SDL2" "$prefix/lib"
src="$d/src"
oldsrc="$old/system35-libretro-source/third-party"
oldbuild="$old/build-$target"
case "$target" in
  android-arm64)
    ndk=/home/user/Android/ndk/android-ndk-r27d
    bin="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
    tool=(-DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=23)
    cc="$bin/aarch64-linux-android23-clang"; ar="$bin/llvm-ar"; ranlib="$bin/llvm-ranlib"
    host=aarch64-linux-android ;;
  windows-x86_64)
    tool=(-DCMAKE_TOOLCHAIN_FILE="$d/win.cmake")
    cc=x86_64-w64-mingw32-gcc-posix; ar=x86_64-w64-mingw32-ar; ranlib=x86_64-w64-mingw32-ranlib
    host=x86_64-w64-mingw32 ;;
  linux-arm64-bookworm)
    tool=(-DCMAKE_TOOLCHAIN_FILE="$d/arm.cmake")
    cc=aarch64-linux-gnu-gcc; ar=aarch64-linux-gnu-ar; ranlib=aarch64-linux-gnu-ranlib
    host=aarch64-linux-gnu ;;
esac
cp -f "$oldbuild/libzlib.a" "$prefix/lib/libz.a"
cp -f "$oldsrc/zlib"/zlib.h "$oldsrc/zlib"/zconf.h "$prefix/include/"
cp -f "$oldbuild/freetype/libfreetype.a" "$prefix/lib/"
cp -a "$oldsrc/freetype/include/." "$prefix/include/"
cp -a "$oldsrc/SDL2/include/." "$prefix/include/SDL2/"
cp -f "$oldbuild/sdl2/libSDL2.a" "$prefix/lib/"
cp -a "$oldsrc/SDL2_mixer/external/ogg/include/ogg" "$prefix/include/"
cp -a "$oldsrc/SDL2_mixer/external/opus/include/." "$prefix/include/"
mkdir -p "$prefix/include/opus"
cp -a "$oldsrc/SDL2_mixer/external/opus/include/." "$prefix/include/opus/"
cp -f "$oldbuild/sdl2_mixer/external/ogg/include/ogg/config_types.h" "$prefix/include/ogg/"
cp -f "$oldbuild/sdl2_mixer/external/ogg/libogg.a" "$oldbuild/sdl2_mixer/external/opus/libopus.a" "$prefix/lib/"
cp -a "$d/../sysroot/usr/include/cglm" "$prefix/include/"
common=("${tool[@]}" -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF)
build() {
    local pkg=$1
    shift
    printf '\n=== %s ===\n' "$pkg"
    cmake -S "$src/$pkg" -B "$stage/$pkg" -G Ninja "${common[@]}" "$@"
    cmake --build "$stage/$pkg" -j 5
    cmake --install "$stage/$pkg"
}
build jpeg -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DWITH_SIMD=OFF
build png -DPNG_SHARED=OFF -DPNG_TESTS=OFF -DZLIB_LIBRARY="$prefix/lib/libz.a" -DZLIB_INCLUDE_DIR="$prefix/include"
build webp -DWEBP_BUILD_ANIM_UTILS=OFF -DWEBP_BUILD_CWEBP=OFF -DWEBP_BUILD_DWEBP=OFF -DWEBP_BUILD_GIF2WEBP=OFF -DWEBP_BUILD_IMG2WEBP=OFF -DWEBP_BUILD_VWEBP=OFF -DWEBP_BUILD_WEBPINFO=OFF -DWEBP_BUILD_WEBPMUX=OFF -DWEBP_BUILD_LIBWEBPMUX=OFF -DWEBP_BUILD_EXTRAS=OFF
build vorbis -DOGG_LIBRARY="$prefix/lib/libogg.a" -DOGG_INCLUDE_DIR="$prefix/include"
build flac -DWITH_OGG=OFF -DBUILD_CXXLIBS=OFF -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOCS=OFF -DINSTALL_MANPAGES=OFF
build sndfile -DENABLE_MPEG=OFF -DENABLE_EXTERNAL_LIBS=ON -DBUILD_PROGRAMS=OFF -DBUILD_EXAMPLES=OFF -DINSTALL_MANPAGES=OFF \
  -DOGG_LIBRARY="$prefix/lib/libogg.a" -DOGG_INCLUDE_DIR="$prefix/include" \
  -DVorbis_Vorbis_LIBRARY="$prefix/lib/libvorbis.a" -DVorbis_Vorbis_INCLUDE_DIR="$prefix/include" \
  -DVorbis_Enc_LIBRARY="$prefix/lib/libvorbisenc.a" -DVorbis_Enc_INCLUDE_DIR="$prefix/include" \
  -DVorbis_File_LIBRARY="$prefix/lib/libvorbisfile.a" -DVorbis_File_INCLUDE_DIR="$prefix/include" \
  -DFLAC_LIBRARY="$prefix/lib/libFLAC.a" -DFLAC_INCLUDE_DIR="$prefix/include" \
  -DOPUS_LIBRARY="$prefix/lib/libopus.a" -DOPUS_INCLUDE_DIR="$prefix/include/opus"
mkdir -p "$stage/ffi"
(cd "$stage/ffi" && CC="$cc" AR="$ar" RANLIB="$ranlib" CFLAGS="-O2 -fPIC" "$src/ffi/configure" --host="$host" --prefix="$prefix" --libdir="$prefix/lib" --disable-shared --enable-static --disable-docs --disable-multi-os-directory && make -j5 && make install)
case "$target" in
  android-arm64)
    mkdir -p "$stage/ucontext" "$prefix/include/libucontext"
    cp -a "$src/ucontext/." "$stage/ucontext/"
    make -C "$stage/ucontext" ARCH=aarch64 FREESTANDING=yes CC="$cc" AR="$ar" CFLAGS="-O2 -fPIC" libucontext.a
    cp "$stage/ucontext/libucontext.a" "$prefix/lib/"
    cp "$src/ucontext/include/libucontext/libucontext.h" "$src/ucontext/arch/aarch64/include/libucontext/bits.h" "$prefix/include/libucontext/"
    ;;
  windows-x86_64)
    mkdir -p "$prefix/include/GL"
    cp "$src/glew/include/GL/"*.h "$prefix/include/GL/"
    "$cc" -O2 -DGLEW_STATIC -I"$prefix/include" -c "$src/glew/src/glew.c" -o "$stage/glew.o"
    "$ar" rcs "$prefix/lib/libglew32.a" "$stage/glew.o"
    ;;
esac
ls "$prefix/lib/"*.a
