cmake_minimum_required(VERSION 3.14)
project(System3LibretroARM64 LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux"
   OR NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64"
   OR NOT CMAKE_CROSSCOMPILING)
  message(FATAL_ERROR "ARM64 Linux cross compiler required")
endif()

if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
  message(FATAL_ERROR "Release configuration required")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_SKIP_RPATH ON)

set(SYSTEM3_ARM64_STATIC_INPUTS "${CMAKE_CURRENT_SOURCE_DIR}/../build-inputs/linux-arm64"
    CACHE PATH "ARM64 static archives and headers")
option(SYSTEM3_VERIFY_REFERENCE_INPUTS "Require the original ARM64 link inputs" ON)
if(SYSTEM3_VERIFY_REFERENCE_INPUTS)
# Verify the saved link inputs before replaying the release build.
file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/../engine/CMakeLists.txt" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "71e9f512ae88856bb8b1f401985be8079f1c8918f8a04d2736704e654631ddeb")
  message(FATAL_ERROR "SHA256 mismatch: CMakeLists.txt")
endif()

file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/../libretro-common/libco/aarch64.c" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "a4c33b258f31c8f5cdd96ab7fa803db05e76e5dfe4b71211dcbe940a19f2d7be")
  message(FATAL_ERROR "SHA256 mismatch: aarch64.c")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2/libSDL2.a" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "a3187e60404984cddca6d65514041956a62898fb640f2c73c2b039b33b62a205")
  message(FATAL_ERROR "SHA256 mismatch: libSDL2.a")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2/SDL_config.h" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "8fe4d61aa6d376a1108c6f392d2f174c539a7c205a9492f8f15683bacbcc048e")
  message(FATAL_ERROR "SHA256 mismatch: SDL_config.h")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2_ttf/libSDL2_ttf.a" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "2f51b6f7c4011b17d2326298609aad7734ae001f115b29ecdfac2106f77399ee")
  message(FATAL_ERROR "SHA256 mismatch: libSDL2_ttf.a")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/freetype/libfreetype.a" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "29e6e18cfa1d1a5b7282cb2682d425cf42ef3947fda0543c05d1eb560815bdc4")
  message(FATAL_ERROR "SHA256 mismatch: libfreetype.a")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/harfbuzz/libharfbuzz.a" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "d3f8a1482057271291c4aa6cc2ff61d2119389d53fea70f71060f261581b861e")
  message(FATAL_ERROR "SHA256 mismatch: libharfbuzz.a")
endif()

file(SHA256 "${SYSTEM3_ARM64_STATIC_INPUTS}/ymfm/libymfm.a" ACTUAL_SHA256)
if(NOT ACTUAL_SHA256 STREQUAL "c0c5c8af3ec333c746ffff36bb85a909bb8faaf8bd822bda8697ab639c13b9ca")
  message(FATAL_ERROR "SHA256 mismatch: libymfm.a")
endif()

endif()

add_library(system3_libretro SHARED
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro_engine.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro_error.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro_input.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro_time.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro/libretro_video.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../libretro-common/libco/aarch64.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/config.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/fileio.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/resource.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/encoding.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/texthook.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/fm/makofm.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/fm/mako_ymfm.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/generic/nact_generic.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/generic/mako.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_cursor.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_draw.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_gl3.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_gm3.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_pms.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_text.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_vsp.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/ags_vsp2l.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/dri.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/game_id.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/msgskip.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_gakuenking.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_input.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_sys1.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_sys2.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_sys3.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_text.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/nact_window.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/scenario.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys/music_decoder.cpp"
)

target_compile_definitions(system3_libretro PRIVATE
  SYSTEM3_LIBRETRO
  SYSTEM3_SDL_VERSION=2
  RESOURCE_PATH=""
)

target_include_directories(system3_libretro PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/sys"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/src/libretro"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/deps/dr_libs"
  "${CMAKE_CURRENT_SOURCE_DIR}/../engine/deps/stb"
  "${CMAKE_CURRENT_SOURCE_DIR}/../libretro-common/include"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2/include"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2_ttf/include"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/freetype/include"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/harfbuzz/include"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/ymfm/include"
)

target_compile_options(system3_libretro PRIVATE
  -pthread
  -include
  "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2/SDL_config.h"
)

target_link_libraries(system3_libretro PRIVATE
  "${SYSTEM3_ARM64_STATIC_INPUTS}/ymfm/libymfm.a"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2_ttf/libSDL2_ttf.a"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/sdl2/libSDL2.a"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/harfbuzz/libharfbuzz.a"
  "${SYSTEM3_ARM64_STATIC_INPUTS}/freetype/libfreetype.a"
  m
  dl
)

target_link_options(system3_libretro PRIVATE
  "-pthread"
  "-Wl,-Bsymbolic"
  "-Wl,--exclude-libs,libSDL2.a"
  "-Wl,--exclude-libs,libSDL2_ttf.a"
  "-Wl,--exclude-libs,libfreetype.a"
  "-Wl,--exclude-libs,libharfbuzz.a"
  "-Wl,--exclude-libs,libymfm.a"
  "-Wl,--no-undefined"
  "-Wl,-z,text"
)

set_target_properties(system3_libretro PROPERTIES
  PREFIX ""
  OUTPUT_NAME "system3_libretro"
  POSITION_INDEPENDENT_CODE ON
  SKIP_BUILD_RPATH ON
  INSTALL_RPATH ""
)

# Host GCC may link newer glibc defaults. Pin these calls to Bookworm symbols.
target_sources(system3_libretro PRIVATE "${CMAKE_CURRENT_LIST_DIR}/bookworm_compat.c")
target_link_options(system3_libretro PRIVATE
  "-Wl,--wrap=__isoc23_sscanf" "-Wl,--wrap=__isoc23_strtol"
  "-Wl,--wrap=fmod" "-Wl,--wrap=fmodf")
