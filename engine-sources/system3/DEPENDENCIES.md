# Linux build inputs / Linuxビルド入力

The Linux commands in [BUILD.md](BUILD.md) use reference archives under `build-inputs/`. These archives and the headers beside them are the actual Linux release link inputs, with the exception of Debian's system libraries and its x86_64 SDL2_ttf archive. All five ARM64 libraries have corresponding source in this archive.

[BUILD.md](BUILD.md) のLinux向けコマンドは `build-inputs/` の参照用ライブラリを使用します。Debianのシステムライブラリとx86_64用SDL2_ttfを除き、配布版のリンクに使用した静的ライブラリとヘッダーを収録しています。ARM64用ライブラリ5件の対応ソースも含みます。

| Input / 入力 | Source / ソース | Release settings / 配布版設定 |
| --- | --- | --- |
| Linux x86_64 SDL2 PIC | `third-party/sdl2-x86_64` | `dependency-options/linux-x86_64-sdl2.cmake` |
| Linux x86_64 SDL2_ttf | `third-party/sdl2-ttf` | Debian `libsdl2-ttf-dev 2.24.0+dfsg-2` |
| Linux ARM64 SDL2 PIC | `third-party/sdl2` | `dependency-options/linux-arm64-sdl2.cmake` |
| Linux ARM64 FreeType PIC | `third-party/freetype` | `dependency-options/linux-arm64-freetype.cmake` |
| Linux ARM64 HarfBuzz PIC | `third-party/harfbuzz` | `dependency-options/linux-arm64-harfbuzz.cmake` and FreeType interop |
| Linux ARM64 SDL2_ttf PIC | `third-party/sdl2-ttf` | `dependency-options/linux-arm64-sdl2-ttf.cmake` and reference SDL2 configuration |
| Linux ARM64 ymfm PIC | `engine/deps/ymfm` | GCC 12, C++17, `-O3 -DNDEBUG -march=armv8-a -fPIC -Wno-array-bounds` |

## Refresh the x86_64 SDL2 archive / x86_64 SDL2の再生成

Use Debian 13. The CMake cache script records the available backend options. Install the development packages for the SDL backends you want CMake to detect. Keep using the supplied reference archive when replaying the original release build.

```sh
cmake -S third-party/sdl2-x86_64 -B build/sdl2-x86_64 -G Ninja \
  -C dependency-options/linux-x86_64-sdl2.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/sdl2-x86_64 --target SDL2-static
cmake -S linux-x86_64/engine -B build/linux-x86_64 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  -DSYSTEM3_X86_64_SDL2_ARCHIVE="$PWD/build/sdl2-x86_64/libSDL2.a"
cmake --build build/linux-x86_64 --target system3_libretro
```

DebianのSDL2_ttfをソースから再生成する場合は対応するDebianソースの `debian/rules` を使います。生成した静的ライブラリは `SYSTEM3_X86_64_SDL2_TTF_ARCHIVE` で指定できます。

## Refresh the ARM64 static archives / ARM64静的ライブラリの再生成

Use Debian 12 amd64 and its AArch64 cross compiler. Build the dependencies in the order SDL2, FreeType, HarfBuzz, SDL2_ttf and ymfm. Each reference directory also contains the headers used when compiling the core.

```sh
toolchain="$PWD/linux-arm64/ARM64Toolchain.cmake"
common="-DCMAKE_BUILD_TYPE=Release"

cmake -S third-party/sdl2 -B build/sdl2-arm64 -G Ninja \
  -C dependency-options/linux-arm64-sdl2.cmake "$common" -DCMAKE_TOOLCHAIN_FILE="$toolchain"
cmake --build build/sdl2-arm64 --target SDL2-static

cmake -S third-party/freetype -B build/freetype-arm64 -G Ninja \
  -C dependency-options/linux-arm64-freetype.cmake "$common" -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DBUILD_SHARED_LIBS=OFF -DCMAKE_C_VISIBILITY_PRESET=hidden
cmake --build build/freetype-arm64 --target freetype

cmake -S third-party/harfbuzz -B build/harfbuzz-arm64 -G Ninja \
  -C dependency-options/linux-arm64-harfbuzz.cmake "$common" -DCMAKE_TOOLCHAIN_FILE="$toolchain" \
  -DBUILD_SHARED_LIBS=OFF \
  -DFREETYPE_LIBRARY="$PWD/build/freetype-arm64/libfreetype.a" \
  -DFREETYPE_INCLUDE_DIR_ft2build="$PWD/build-inputs/linux-arm64/freetype/include" \
  -DFREETYPE_INCLUDE_DIR_freetype2="$PWD/build-inputs/linux-arm64/freetype/include"
cmake --build build/harfbuzz-arm64 --target harfbuzz
```

Build SDL2_ttf directly from its release translation unit using the same include directories and feature flags as the archived CMake build. This avoids resolving a host SDL package when cross-compiling.

```sh
inputs="$PWD/build-inputs/linux-arm64"
mkdir -p build/arm64-archives
aarch64-linux-gnu-gcc -O3 -DNDEBUG -march=armv8-a -fPIC -fvisibility=hidden \
  -DBUILD_SDL -DSDL_BUILD_MAJOR_VERSION=2 -DSDL_BUILD_MINOR_VERSION=24 \
  -DSDL_BUILD_MICRO_VERSION=0 -DTTF_USE_HARFBUZZ=1 \
  -I third-party/sdl2-ttf -I "$inputs/sdl2/include" \
  -I "$inputs/harfbuzz/include" -I "$inputs/freetype/include" \
  -include "$inputs/sdl2/SDL_config.h" -c third-party/sdl2-ttf/SDL_ttf.c \
  -o build/arm64-archives/SDL_ttf.o
aarch64-linux-gnu-ar rcsD build/arm64-archives/libSDL2_ttf.a build/arm64-archives/SDL_ttf.o

ymfm="$PWD/engine/deps/ymfm/src"
for part in opn adpcm ssg; do
  aarch64-linux-gnu-g++ -std=c++17 -O3 -DNDEBUG -march=armv8-a -fPIC \
    -Wno-array-bounds -I "$ymfm" -c "$ymfm/ymfm_$part.cpp" \
    -o "build/arm64-archives/ymfm_$part.o"
done
aarch64-linux-gnu-ar rcsD build/arm64-archives/libymfm.a \
  build/arm64-archives/ymfm_opn.o build/arm64-archives/ymfm_adpcm.o \
  build/arm64-archives/ymfm_ssg.o
```

Copy the reference input tree to a new directory and substitute the rebuilt libraries in its corresponding component folders. If you change the SDL2 options, also use its matching generated `SDL_config.h` in `sdl2/SDL_config.h` and update the SDL2 headers if required. Pass that new directory as `-DSYSTEM3_ARM64_STATIC_INPUTS=/absolute/path` and `-DSYSTEM3_VERIFY_REFERENCE_INPUTS=OFF` to the ARM64 core’s CMake command. The reference verification defaults to enabled so the normal build uses the original dependency inputs.

再生成したライブラリを使うときは、参照用入力を別ディレクトリにコピーし、同名の静的ライブラリと必要な生成ヘッダーを差し替えます。ARM64コアのCMake実行時に `SYSTEM3_ARM64_STATIC_INPUTS` で配置先を指定し、`SYSTEM3_VERIFY_REFERENCE_INPUTS=OFF` を設定してください。元の配布版ビルドを再現する場合は、同梱の入力と既定の照合設定を使います。
