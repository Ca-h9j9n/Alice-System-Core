# Source and relinking

`engine/` contains the xsystem4 and libsys4 sources used for the core, including the GLSL inputs. `third-party/` contains the library sources, and `build-reference/` contains the original cross-build recipes and toolchain files for reference. Paths in the reference recipes describe the original build workspace. `generated-parser/` contains the pre-generated Flex and Bison outputs that can be passed to CMake with `-DXSYS4_GENERATED_PARSER_DIR`.

For a source build, configure the engine with `-DXSYS4_LIBRETRO=ON -DSDL2_PIC_ARCHIVE=/path/to/libSDL2.a` and build with CMake. The SDL2 archive must be compiled with position-independent code. On native Linux, install the C development headers for SDL2, cglm, FreeType, libffi, libsndfile, libturbojpeg, libwebp, libpng, zlib, EGL, GLES and GLX. On the cross targets, point `-DXSYS4_CROSS_DEPS` at the prepared target prefix containing the static libraries and headers. Use the NDK toolchain for Android ARM64 (API 23), the MinGW-w64 POSIX toolchain for Windows, and the Bookworm AArch64 toolchain for Linux ARM64. Select `-DXSYS4_RGB30_HW=ON` and supply `-DXSYS4_EGL_LIBRARIES` for the RGB30 build.

## Relink the shipped core

Each `relink/<target>/` directory contains the linkable objects, static archives and a `relink.sh` command. To use a modified static libsndfile, build it with the target compiler, external Ogg, Vorbis, Opus and FLAC enabled, and MPEG disabled. Replace `lib/libsndfile.a` in that target's relink directory and run `./relink.sh`. The Linux x86_64 core loads `libsndfile.so.1` dynamically.

- Linux x86_64 uses a Debian 13 toolchain and the development libraries above.
- Linux ARM64 uses the Debian 12 (Bookworm) AArch64 toolchain. Set `ARM64_GL_LIBDIR` to the target directory containing `libEGL.so` and `libGLESv2.so`.
- Android ARM64 uses NDK r27d. Add its LLVM toolchain bin directory to PATH or set `CC` to its `aarch64-linux-android23-clang` driver.
- Windows x86_64 uses the MinGW-w64 POSIX compiler.

The scripts produce `xsystem4_libretro.so` or `xsystem4_libretro.dll` in the corresponding relink directory.

The supplied cross-target library archives are in `relink/<target>/lib` and their headers are in `dependency-headers/<target>/include`. To compile the engine against these archives, create a target prefix with the corresponding `include` directory and `lib` directory and configure CMake with `-DXSYS4_CROSS_DEPS` set to that prefix and `-DSDL2_PIC_ARCHIVE` set to its `lib/libSDL2.a`. FreeType and the audio/graphics library sources are included for rebuilding the prefix if needed.
