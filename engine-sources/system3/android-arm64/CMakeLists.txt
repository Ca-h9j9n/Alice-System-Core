cmake_minimum_required(VERSION 3.22)
project(System3LibretroAndroid LANGUAGES C CXX)

if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
  message(FATAL_ERROR "Configure with the Android NDK toolchain and ANDROID_ABI=arm64-v8a")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)

set(workspace "${CMAKE_CURRENT_LIST_DIR}/..")
set(engine "${workspace}/engine")
set(libretro "${workspace}/libretro-common")
set(sdl "${workspace}/third-party/sdl2")
set(freetype_source "${workspace}/third-party/freetype")
set(harfbuzz_source "${workspace}/third-party/harfbuzz")
set(ttf "${workspace}/third-party/sdl2-ttf")

# The frontend owns audio, input, and the display. SDL only renders to surfaces.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
foreach(feature AUDIO HIDAPI SENSOR POWER MISC FILESYSTEM LOCALE OPENGL OPENGLES VULKAN)
  set(SDL_${feature} OFF CACHE BOOL "" FORCE)
endforeach()
# SDL's Android glue still references these drivers even without SDLActivity.
set(SDL_JOYSTICK ON CACHE BOOL "" FORCE)
set(SDL_HAPTIC ON CACHE BOOL "" FORCE)
add_subdirectory("${sdl}" sdl EXCLUDE_FROM_ALL)

# Build the font stack from the same source snapshots used by the Linux core.
foreach(feature ZLIB BZIP2 PNG HARFBUZZ BROTLI)
  set(FT_DISABLE_${feature} ON CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${freetype_source}" freetype EXCLUDE_FROM_ALL)
set(HB_HAVE_FREETYPE ON CACHE BOOL "" FORCE)
set(HB_BUILD_SUBSET OFF CACHE BOOL "" FORCE)
add_subdirectory("${harfbuzz_source}" harfbuzz EXCLUDE_FROM_ALL)

add_library(system3_ttf STATIC "${ttf}/SDL_ttf.c")
target_include_directories(system3_ttf PUBLIC "${ttf}" PRIVATE "${harfbuzz_source}/src")
target_compile_definitions(system3_ttf PRIVATE TTF_USE_HARFBUZZ=1)
target_link_libraries(system3_ttf PUBLIC SDL2::SDL2-static freetype harfbuzz)

add_library(system3_ymfm STATIC
  "${engine}/deps/ymfm/src/ymfm_opn.cpp"
  "${engine}/deps/ymfm/src/ymfm_adpcm.cpp"
  "${engine}/deps/ymfm/src/ymfm_ssg.cpp"
)
target_include_directories(system3_ymfm PUBLIC "${engine}/deps/ymfm/src")

set(core_sources
  src/libretro/libretro.cpp
  src/libretro/libretro_engine.cpp
  src/libretro/libretro_error.cpp
  src/libretro/libretro_input.cpp
  src/libretro/libretro_time.cpp
  src/config.cpp
  src/fileio.cpp
  src/encoding.cpp
  src/texthook.cpp
  src/fm/makofm.cpp
  src/fm/mako_ymfm.cpp
  src/generic/nact_generic.cpp
  src/generic/mako.cpp
  src/sys/ags.cpp
  src/sys/ags_cursor.cpp
  src/sys/ags_draw.cpp
  src/sys/ags_gl3.cpp
  src/sys/ags_gm3.cpp
  src/sys/ags_pms.cpp
  src/sys/ags_text.cpp
  src/sys/ags_vsp.cpp
  src/sys/ags_vsp2l.cpp
  src/sys/dri.cpp
  src/sys/game_id.cpp
  src/sys/msgskip.cpp
  src/sys/nact.cpp
  src/sys/nact_gakuenking.cpp
  src/sys/nact_input.cpp
  src/sys/nact_sys1.cpp
  src/sys/nact_sys2.cpp
  src/sys/nact_sys3.cpp
  src/sys/nact_text.cpp
  src/sys/nact_window.cpp
  src/sys/scenario.cpp
  src/sys/music_decoder.cpp
)
list(TRANSFORM core_sources PREPEND "${engine}/")

# Android needs frontend-owned SDL startup and filesystem access without SDLActivity.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${engine}/src/libretro/libretro_video.cpp")
file(READ "${engine}/src/libretro/libretro_video.cpp" video_source)
set(video_start "    SDL_InitMainThread();")
string(FIND "${video_source}" "${video_start}" video_start_pos)
if(video_start_pos EQUAL -1)
  message(FATAL_ERROR "SDL startup in the source baseline has changed")
endif()
string(REPLACE "${video_start}" "    SDL_SetMainReady();\n${video_start}" video_source "${video_source}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/libretro_video.cpp" CONTENT "${video_source}" @ONLY)

add_library(system3_libretro SHARED
  ${core_sources}
  resource_android.cpp
  "${CMAKE_CURRENT_BINARY_DIR}/libretro_video.cpp"
  "${libretro}/libco/aarch64.c"
)
target_compile_definitions(system3_libretro PRIVATE SYSTEM3_LIBRETRO SYSTEM3_SDL_VERSION=2 RESOURCE_PATH="")
target_include_directories(system3_libretro PRIVATE
  "${engine}/src" "${engine}/src/sys" "${engine}/src/libretro"
  "${engine}/deps/dr_libs" "${engine}/deps/stb" "${libretro}/include"
)
target_link_libraries(system3_libretro PRIVATE system3_ymfm system3_ttf m dl)
target_link_options(system3_libretro PRIVATE
  "LINKER:--no-undefined"
  "LINKER:--version-script=${CMAKE_CURRENT_LIST_DIR}/libretro.exports"
  "LINKER:-z,max-page-size=16384"
)
set_property(TARGET system3_libretro APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/libretro.exports")
set_target_properties(system3_libretro PROPERTIES PREFIX "")
