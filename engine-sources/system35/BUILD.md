# Build System 3.5 Libretro / ビルド手順

Extract the corresponding source archive and run these commands from this directory. The source directories under `third-party/` are the build inputs. The build needs CMake, Ninja and the compiler for the selected target. Game files are unnecessary.

同梱のソースアーカイブを展開し、そのルートで実行します。依存ソースは `third-party/` にあります。ゲームデータは不要です。Linux ARM64はDebian 12 Bookwormのamd64環境でBookwormのクロスコンパイラを使います。

```sh
# On Debian 13, Linux x86_64
./build-core.sh linux-x86_64

# On Debian 13, MinGW-w64 POSIX x86_64 toolchain
./build-core.sh windows-x86_64

# On Debian 13, NDK r27d
ANDROID_NDK=/absolute/path/to/android-ndk-r27d ./build-core.sh android-arm64

# Inside a Debian 12 Bookworm amd64 environment with gcc-aarch64-linux-gnu
./build-core.sh linux-arm64-bookworm
```

The output is in `build-<target>/src/`. Copy the matching binary, `engine/src/libretro/xsystem35_libretro.info` and the fonts under `engine/fonts/` as described in the binary ZIP. The output filename used during compilation is `xsystem35_libretro`. The packaged basename is `system35_libretro`.

A modified dependency can be substituted in its corresponding directory under `third-party/`. Use a new build directory after changing inputs. Native system libraries and the compiler toolchains are supplied by the build host or SDK.

The source archive omits upstream precompiled Visual Studio sample libraries. The documented CMake builds compile every bundled dependency from source.
