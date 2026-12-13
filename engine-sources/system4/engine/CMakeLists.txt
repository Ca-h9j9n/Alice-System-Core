# CMakeLists.txt for Android build

cmake_minimum_required(VERSION 3.14)
project(xsystem4 LANGUAGES C)
set(CMAKE_C_STANDARD 11)

option(XSYS4_LIBRETRO "Build Libretro core" OFF)
option(XSYS4_RGB30_HW "Enable Libretro hardware rendering for RGB30" OFF)
if(XSYS4_LIBRETRO)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  set(SDL2_PIC_ARCHIVE "" CACHE FILEPATH "Path to a position-independent libSDL2.a")
  if(NOT EXISTS "${SDL2_PIC_ARCHIVE}")
    message(FATAL_ERROR "Set SDL2_PIC_ARCHIVE to an SDL2 static build compiled with PIC")
  endif()
  set(XSYS4_CROSS_DEPS "" CACHE PATH "Prepared static dependencies for the target")
  if(XSYS4_CROSS_DEPS)
    set(dep "${XSYS4_CROSS_DEPS}")
    set(CGLM_PATH "${dep}/include")
    set(SND_PATH "${dep}/include")
    function(xsys4_import_static target archive)
      add_library(${target} STATIC IMPORTED GLOBAL)
      set_target_properties(${target} PROPERTIES
        IMPORTED_LOCATION "${dep}/lib/${archive}"
        INTERFACE_INCLUDE_DIRECTORIES "${dep}/include")
    endfunction()
    xsys4_import_static(libjpeg-turbo::turbojpeg-static libturbojpeg.a)
    xsys4_import_static(WebP::webp libwebp.a)
    set_property(TARGET WebP::webp PROPERTY INTERFACE_LINK_LIBRARIES "${dep}/lib/libsharpyuv.a")
    xsys4_import_static(ZLIB::ZLIB libz.a)
    xsys4_import_static(PNG::PNG libpng16.a)
    set_property(TARGET PNG::PNG PROPERTY INTERFACE_LINK_LIBRARIES ZLIB::ZLIB)
    xsys4_import_static(Freetype::Freetype libfreetype.a)
    xsys4_import_static(XSYS4::FFI libffi.a)
    set(XSYS4_SDL_HEADERS "${dep}/include/SDL2")
    set(SND_LIB "${dep}/lib/libsndfile.a" "${dep}/lib/libFLAC.a"
      "${dep}/lib/libvorbisenc.a" "${dep}/lib/libvorbis.a"
      "${dep}/lib/libopus.a" "${dep}/lib/libogg.a")
    set(XSYS4_FFI XSYS4::FFI)
    if(WIN32)
      xsys4_import_static(XSYS4::GLEW libglew32.a)
      set(XSYS4_PLATFORM_LIBS XSYS4::GLEW opengl32 winmm imm32 version setupapi
        gdi32 user32 ole32 oleaut32 shell32 uuid advapi32 cfgmgr32 dinput8)
    elseif(ANDROID)
      set(XSYS4_PLATFORM_LIBS GLESv3 EGL android log dl OpenSLES atomic "${dep}/lib/libucontext.a")
    else()
      set(XSYS4_EGL_LIBRARIES "" CACHE STRING "Bookworm target EGL and GLES libraries")
      set(XSYS4_PLATFORM_LIBS ${XSYS4_EGL_LIBRARIES} dl)
    endif()
    find_package(Threads REQUIRED)
  else()
    find_path(CGLM_PATH cglm/cglm.h REQUIRED)
    find_path(SND_PATH sndfile.h REQUIRED)
    find_path(TJ_PATH turbojpeg.h REQUIRED)
    find_path(WEBP_PATH webp/decode.h REQUIRED)
    find_library(SND_LIB NAMES sndfile libsndfile.so.1 REQUIRED)
    find_library(TJ_LIB turbojpeg REQUIRED)
    find_library(WEBP_LIB NAMES webp libwebp.so.7 REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FFI REQUIRED IMPORTED_TARGET libffi)
    find_package(Threads REQUIRED)
    add_library(libjpeg-turbo::turbojpeg-static UNKNOWN IMPORTED GLOBAL)
    set_target_properties(libjpeg-turbo::turbojpeg-static PROPERTIES IMPORTED_LOCATION "${TJ_LIB}" INTERFACE_INCLUDE_DIRECTORIES "${TJ_PATH}")
    add_library(WebP::webp UNKNOWN IMPORTED GLOBAL)
    set_target_properties(WebP::webp PROPERTIES IMPORTED_LOCATION "${WEBP_LIB}" INTERFACE_INCLUDE_DIRECTORIES "${WEBP_PATH}")
    find_package(Freetype REQUIRED)
    find_package(SDL2 REQUIRED)
    find_package(ZLIB REQUIRED)
    set(XSYS4_SDL_HEADERS $<TARGET_PROPERTY:SDL2::SDL2,INTERFACE_INCLUDE_DIRECTORIES>)
    set(XSYS4_FFI PkgConfig::FFI)
    set(XSYS4_PLATFORM_LIBS GLESv2 EGL GLX)
  endif()
else()
include(FetchContent)

FetchContent_Declare(
  cglm
  URL https://github.com/recp/cglm/archive/refs/tags/v0.9.2.tar.gz
  URL_HASH SHA1=cb8472aa8c2ab67b66378dbaf10c2c7368d4e4c3
)
FetchContent_MakeAvailable(cglm)

add_library(ffi STATIC IMPORTED)
set_target_properties(ffi PROPERTIES
  IMPORTED_LOCATION ${CMAKE_STAGING_PREFIX}/lib/libffi.a
  INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_STAGING_PREFIX}/include)

find_package(Freetype REQUIRED)
find_package(SDL2 REQUIRED)
find_package(SndFile REQUIRED)
find_package(ZLIB REQUIRED)

endif()
add_subdirectory(subprojects/libsys4)

add_library(xsystem4 SHARED)

target_compile_definitions(xsystem4 PRIVATE
  _DEFAULT_SOURCE
  )

if(NOT WIN32 OR NOT XSYS4_LIBRETRO)
  target_compile_definitions(xsystem4 PRIVATE USE_GLES)
endif()
target_include_directories(xsystem4 PRIVATE include)

execute_process(
  COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE VCS_TAG
  OUTPUT_STRIP_TRAILING_WHITESPACE)
configure_file(src/version.h.in version.h)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

target_sources(xsystem4 PRIVATE
  src/audio.c
  src/audio_meta.c
  src/audio_mixer.c
  src/asset_manager.c
  src/base64.c
  src/cJSON.c
  src/draw.c
  src/effect.c
  src/ffi.c
  src/font_freetype.c
  src/font_fnl.c
  src/format.c
  src/hacks.c
  src/heap.c
  src/icon.c
  src/id_pool.c
  src/input.c
  src/json.c
  src/movie_plmpeg.c
  src/msgqueue.c
  src/page.c
  src/resume.c
  src/savedata.c
  src/scene.c
  src/screenshot.c
  src/sprite.c
  src/swf.c
  src/system4.c
  src/text.c
  src/util.c
  src/video.c
  src/vm.c

  src/3d/collision.c
  src/3d/debug.c
  src/3d/model.c
  src/3d/mpr.c
  src/3d/parser.c
  src/3d/particle.c
  src/3d/reign.c
  src/3d/renderer.c
  src/3d/s3de.c
  src/3d/save.c

  src/dungeon/dgn.c
  src/dungeon/dtx.c
  src/dungeon/dungeon.c
  src/dungeon/generator.c
  src/dungeon/map.c
  src/dungeon/mtrand43.c
  src/dungeon/polyobj.c
  src/dungeon/renderer.c
  src/dungeon/skybox.c
  src/dungeon/tes.c

  src/parts/activity.c
  src/parts/button.c
  src/parts/checkbox.c
  src/parts/construction.c
  src/parts/debug.c
  src/parts/flash.c
  src/parts/flat.c
  src/parts/input.c
  src/parts/layoutbox.c
  src/parts/message.c
  src/parts/motion.c
  src/parts/parts.c
  src/parts/radiobox.c
  src/parts/render.c
  src/parts/scrollbar.c
  src/parts/text.c
  src/parts/save.c
  src/parts/widget.c

  src/hll/ACXLoader.c
  src/hll/ADVSYS.c
  src/hll/AFAFactory.c
  src/hll/AliceLogo.c
  src/hll/AliceLogo2.c
  src/hll/AliceLogo3.c
  src/hll/AliceLogo4.c
  src/hll/AliceLogo5.c
  src/hll/AnteaterADVEngine.c
  src/hll/Array.c
  src/hll/BanMisc.c
  src/hll/Bitarray.c
  src/hll/CalcTable.c
  src/hll/CGManager.c
  src/hll/CharSpriteManager.c
  src/hll/ChipmunkSpriteEngine.c
  src/hll/ChrLoader.c
  src/hll/CommonSystemData.c
  src/hll/Confirm.c
  src/hll/Confirm2.c
  src/hll/Confirm3.c
  src/hll/CrayfishLogViewer.c
  src/hll/Cursor.c
  src/hll/DALKDemo.c
  src/hll/DALKEDemo.c
  src/hll/Data.c
  src/hll/DataFile.c
  src/hll/Discord.c
  src/hll/DrawDungeon.c
  src/hll/DrawEffect.c
  src/hll/DrawGraph.c
  src/hll/DrawMovie.c
  src/hll/DrawNumeral.c
  src/hll/DrawPluginManager.c
  src/hll/DrawRain.c
  src/hll/DrawRipple.c
  src/hll/DrawSimpleText.c
  src/hll/DrawSnow.c
  src/hll/File.c
  src/hll/File2.c
  src/hll/FileOperation.c
  src/hll/FillAngle.c
  src/hll/GoatGUIEngine.c
  src/hll/Gpx2Plus.c
  src/hll/GUIEngine.c
  src/hll/HTTPDownloader.c
  src/hll/iarray.c
  src/hll/IbisInputEngine.c
  src/hll/InputDevice.c
  src/hll/InputString.c
  src/hll/KiwiSoundEngine.c
  src/hll/LoadCG.c
  src/hll/MADLoader.c
  src/hll/MainEXFile.c
  src/hll/MainSurface.c
  src/hll/MamanyoDemo.c
  src/hll/MamanyoSDemo.c
  src/hll/MarmotModelEngine.c
  src/hll/Math.c
  src/hll/MapLoader.c
  src/hll/MenuMsg.c
  src/hll/MonsterInfo.c
  src/hll/MsgLogManager.c
  src/hll/MsgLogViewer.c
  src/hll/MsgSkip.c
  src/hll/MusicSystem.c
  src/hll/NewFont.c
  src/hll/OutputLog.c
  src/hll/P3MapSprite.c
  src/hll/P3SquareSprite.c
  src/hll/PassRegister.c
  src/hll/PastelChime2.c
  src/hll/PartsEngine.c
  src/hll/PixelRestore.c
  src/hll/PlayDemo.c
  src/hll/PlayMovie.c
  src/hll/ReignEngine.c
  src/hll/SACT2.c
  src/hll/SengokuRanceFont.c
  src/hll/SoundFilePlayer.c
  src/hll/Sound2ex.c
  src/hll/StoatSpriteEngine.c
  src/hll/StretchHelper.c
  src/hll/SystemService.c
  src/hll/SystemServiceEx.c
  src/hll/Timer.c
  src/hll/Toushin3Loader.c
  src/hll/vmAnime.c
  src/hll/vmArray.c
  src/hll/vmCG.c
  src/hll/vmChrLoader.c
  src/hll/vmCursor.c
  src/hll/vmDalkGaiden.c
  src/hll/vmData.c
  src/hll/vmDialog.c
  src/hll/vmDrawGauge.c
  src/hll/vmDrawMsg.c
  src/hll/vmDrawNumber.c
  src/hll/vmFile.c
  src/hll/vmGraph.c
  src/hll/vmGraphQuake.c
  src/hll/vmKey.c
  src/hll/vmMapLoader.c
  src/hll/vmMsgLog.c
  src/hll/vmMusic.c
  src/hll/vmSound.c
  src/hll/vmSprite.c
  src/hll/vmString.c
  src/hll/vmSurface.c
  src/hll/vmSystem.c
  src/hll/vmTimer.c
  src/hll/ValueEncryption.c
  src/hll/VSFile.c
  )

if(XSYS4_LIBRETRO)
  file(GLOB_RECURSE shader_files RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS "shaders/*.glsl")
  set(embedded_shaders "")
  foreach(shader IN LISTS shader_files)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${shader}")
    file(READ "${shader}" shader_source)
    string(REPLACE "\\" "\\\\" shader_source "${shader_source}")
    string(REPLACE "\"" "\\\"" shader_source "${shader_source}")
    string(REPLACE "\n" "\\n\"\n    \"" shader_source "${shader_source}")
    string(APPEND embedded_shaders "  { \"${shader}\",\n    \"${shader_source}\" },\n")
  endforeach()
  configure_file(src/libretro/shaders.inc.in embedded_shaders.inc @ONLY)
  target_sources(xsystem4 PRIVATE src/libretro/core.c)
  if(XSYS4_RGB30_HW)
    set_property(SOURCE src/libretro/core.c src/video.c APPEND PROPERTY COMPILE_DEFINITIONS XSYS4_RGB30_HW)
  endif()
  if(XSYS4_CROSS_DEPS)
    set(XSYS4_DATA_DIR ".")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      set_property(SOURCE src/libretro/core.c APPEND PROPERTY COMPILE_DEFINITIONS XSYS4_USE_GBM)
    endif()
  else()
    set(XSYS4_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(xsystem4 PRIVATE XSYS4_USE_GLX)
  endif()
  target_compile_definitions(xsystem4 PRIVATE XSYS4_LIBRETRO SDL_MAIN_HANDLED XSYS4_DATA_DIR="${XSYS4_DATA_DIR}")
  if(WIN32)
    target_compile_definitions(xsystem4 PRIVATE GLEW_STATIC FFI_STATIC_BUILD)
    target_link_options(xsystem4 PRIVATE -static -static-libgcc)
  else()
    target_link_options(xsystem4 PRIVATE "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/libretro/exports.map" "LINKER:-Bsymbolic-functions")
  endif()
  if(ANDROID)
    target_link_options(xsystem4 PRIVATE "LINKER:-z,max-page-size=16384")
  endif()
  target_include_directories(xsystem4 PRIVATE "${CGLM_PATH}" "${SND_PATH}" ${XSYS4_SDL_HEADERS})
  target_link_libraries(xsystem4 PRIVATE "${SDL2_PIC_ARCHIVE}" Freetype::Freetype
    ${XSYS4_FFI} Threads::Threads ${SND_LIB} sys4 ZLIB::ZLIB ${XSYS4_PLATFORM_LIBS} m)
  target_link_options(xsystem4 PRIVATE "LINKER:--wrap=exit" "LINKER:--wrap=SDL_Delay" "LINKER:--no-undefined")
  set_target_properties(xsystem4 PROPERTIES PREFIX "" OUTPUT_NAME xsystem4_libretro)
else()
target_link_libraries(xsystem4 PRIVATE
  m ZLIB::ZLIB SDL2::SDL2 Freetype::Freetype ffi GLESv3 cglm SndFile::sndfile sys4)
endif()

target_compile_options(xsystem4 PRIVATE -Wno-unused-parameter)

install(TARGETS xsystem4)
