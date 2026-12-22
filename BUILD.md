# Building Alice System Core / ビルド手順

## 日本語

`engine-sources/` に同梱3エンジンの対応ソースと依存ソースを収録しています。`payloads/` には公開版の組み立てに使ったエンジンのバイナリを収録しています。ゲームデータはビルドに不要です。

Linux x86_64ではDebian 13、Linux ARM64ではBookwormのAArch64クロスツールチェーン、AndroidではNDK r27d、WindowsではMinGW-w64 POSIX版を使用します。Androidは `ANDROID_NDK` にNDKのパスを設定してください。ソースのルートで `./build-packaged-core.sh <target>` を実行すると、`build/<target>/` に `alice_system_libretro.so` または `alice_system_libretro.dll` ができます。

## English

`engine-sources/` contains the corresponding engine and dependency sources. `payloads/` contains the engine binaries used to assemble this release. No game data is needed for building.

```sh
./build-packaged-core.sh linux-x86_64
./build-packaged-core.sh linux-arm64-bookworm
ANDROID_NDK=/path/to/android-ndk-r27d ./build-packaged-core.sh android-arm64
./build-packaged-core.sh windows-x86_64
```

Run one command for the target you want. Use GCC on Debian 13 for Linux x86_64, the Bookworm AArch64 cross toolchain for Linux ARM64, NDK r27d for Android, or the MinGW-w64 POSIX toolchain for Windows. The core is written to `build/<target>/`.

### Rebuilding or replacing an engine

See each engine's `BUILD.md` under `engine-sources/`. Those documents also describe the standalone builds, so use their compiler settings and the following options for this release.

- **System 3** uses the included font changes. For the Linux x86_64 build, add `-DCMAKE_CXX_FLAGS=-fno-gnu-unique` to the engine configure command so the dynamic loader can unload the engine.
- **System 3.5** includes the threaded mixer and shared-font changes. The included CMake build binds the internal Libretro calls on ELF targets.
- **System 4** includes the shared-font changes. For Linux x86_64 use the matching `third-party/jpeg` source to build `turbojpeg-static` with `-DCMAKE_POSITION_INDEPENDENT_CODE=ON -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DWITH_SIMD=OFF`, then pass the archive to the engine configure step using `-DTJ_LIB=/absolute/path/to/libturbojpeg.a`. Use the RGB30 hardware option for the Bookworm ARM64 target.

To replace a statically linked libsndfile, see `engine-sources/system4/BUILD.md` and the matching directory under `engine-sources/system4/relink/`. That directory includes the linkable objects, archives and script. Replace its `lib/libsndfile.a` and run `./relink.sh`. Linux x86_64 uses the system's shared libsndfile. To embed any rebuilt engine, use:

```sh
./build.sh <target> /path/to/system3-core /path/to/system35-core /path/to/system4-core
```

The release source archive includes `payloads/` for `build-packaged-core.sh`.
When building from a Git checkout, extract that directory from the matching
source archive or pass the three engine binaries to `build.sh` directly.
