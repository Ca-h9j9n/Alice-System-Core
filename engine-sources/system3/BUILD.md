# Build instructions / ビルド手順

[English](#english) · [日本語](#日本語)

## English

Extract `system3-libretro-source.tar.gz` from the same GitHub Release and run the commands below from its `system3-libretro-source` directory. The archive contains the source snapshots, platform build files, third-party source and the static archives used to link the Linux release builds. Android and Windows build their dependencies from source. See [the license notices](LICENSES/THIRD_PARTY.md) for provenance and the source archive's `DEPENDENCIES.md` for regenerating Linux build inputs.

Install CMake, Ninja and Python 3 on the build host. The source archive's build commands use no game files.

### Linux x86_64 — Debian 13

Install the native GCC/G++ toolchain, pkg-config, `libsdl2-dev` and `libsdl2-ttf-dev`. These Debian packages bring in the development dependencies used by the core, including FreeType and HarfBuzz.

```sh
cmake -S linux-x86_64/engine -B build/linux-x86_64 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/linux-x86_64 --target system3_libretro
```

Output is `build/linux-x86_64/system3_libretro.so`. The release used SDL2 2.32.4 and SDL2_ttf 2.24.0.

### Linux ARM64 — Debian 12 Bookworm

Use a Debian 12 amd64 build environment with `gcc-aarch64-linux-gnu` and `g++-aarch64-linux-gnu`. An amd64 Bookworm container or chroot also works. This environment matters for the glibc requirements of the plumOS build.

```sh
cmake -S linux-arm64 -B build/linux-arm64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/linux-arm64/ARM64Toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux-arm64 --target system3_libretro
```

Output is `build/linux-arm64/system3_libretro.so`. This target defaults to the included reference static archives.

### Android ARM64 — Debian 13 and Android NDK r27d

Set `SYSTEM3_ANDROID_NDK` to the absolute path to your NDK r27d installation.

```sh
cmake -S android-arm64 -B build/android-arm64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$SYSTEM3_ANDROID_NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-21 \
  -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release
cmake --build build/android-arm64 --target system3_libretro
```

Output is `build/android-arm64/system3_libretro.so`.

### Windows x86_64 — Debian 13 and MinGW-w64

Install the x86_64 POSIX-threaded MinGW-w64 GCC/G++ toolchain and its binutils (`gcc-mingw-w64-x86-64-posix`, `g++-mingw-w64-x86-64-posix`, `binutils-mingw-w64-x86-64`).

```sh
cmake -S windows-x86_64 -B build/windows-x86_64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/windows-x86_64/mingw-x86_64.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/windows-x86_64 --target system3_libretro
```

Output is `build/windows-x86_64/system3_libretro.dll`. The Windows-specific edits are applied to source copies in the build directory.

## 日本語

GitHub Releaseから `system3-libretro-source.tar.gz` を取得し、展開先の `system3-libretro-source` を作業ディレクトリにします。アーカイブには対応ソース、プラットフォーム別ビルド設定、依存ソース、Linux配布版のリンクに使用した静的ライブラリを収録しています。AndroidとWindowsでは依存ライブラリをソースからビルドします。依存の出典は[ライセンス一覧](LICENSES/THIRD_PARTY.md)、Linux用ビルド入力の再生成方法はソースアーカイブ内の `DEPENDENCIES.md` を参照してください。

全環境でCMake、Ninja、Python 3を用意します。ゲームデータはビルドに不要です。各ターゲットのコマンドは上の英語セクションに記載しています。

| 対象 | ビルド環境と必要なもの | 出力 |
| --- | --- | --- |
| Linux x86_64 | Debian 13。GCC/G++、pkg-config、`libsdl2-dev`、`libsdl2-ttf-dev` | `build/linux-x86_64/system3_libretro.so` |
| Linux ARM64 | Debian 12 Bookwormのamd64環境。`gcc-aarch64-linux-gnu`、`g++-aarch64-linux-gnu` | `build/linux-arm64/system3_libretro.so` |
| Android ARM64 | Debian 13、Android NDK r27d。NDKの絶対パスを `SYSTEM3_ANDROID_NDK` に設定 | `build/android-arm64/system3_libretro.so` |
| Windows x86_64 | Debian 13、MinGW-w64のx86_64 POSIX版GCC/G++、binutils | `build/windows-x86_64/system3_libretro.dll` |

Linux ARM64はplumOS互換性を保つためBookworm環境でビルドしてください。コンテナやchrootでも構いません。Windows固有の変更はビルドディレクトリ内のソースコピーに反映されます。
