cmake_minimum_required(VERSION 3.14...4.0)
project(libsys4 LANGUAGES C)
set(CMAKE_C_STANDARD 11)

add_library(sys4 STATIC)

if(XSYS4_CROSS_DEPS)
  set(ZLIB_DEP ZLIB::ZLIB)
else()
find_package(libdeflate)
if (libdeflate_FOUND)
  target_compile_definitions(sys4 PRIVATE HAVE_LIBDEFLATE)
  set(ZLIB_DEP libdeflate::libdeflate_static)
else()
  find_package(ZLIB REQUIRED)
  set(ZLIB_DEP ZLIB::ZLIB)
endif()

endif()
if(NOT XSYS4_LIBRETRO)
  find_package(libjpeg-turbo REQUIRED)
  find_package(WebP REQUIRED)
endif()
if(NOT TARGET PNG::PNG)
  find_package(PNG REQUIRED)
endif()

target_compile_definitions(sys4 PRIVATE _DEFAULT_SOURCE)
target_include_directories(sys4 PUBLIC include PRIVATE src)

target_sources(sys4 PRIVATE
  src/aar.c
  src/acx.c
  src/afa.c
  src/afa3.c
  src/ain.c
  src/ajp.c
  src/ald.c
  src/alk.c
  src/archive.c
  src/buffer.c
  src/cg.c
  src/dasm.c
  src/dcf.c
  src/dlf.c
  src/ex.c
  src/file.c
  src/flat.c
  src/fnl.c
  src/hashtable.c
  src/ini.c
  src/instructions.c
  src/jpeg.c
  src/mt19937int.c
  src/pcf.c
  src/pms.c
  src/png.c
  src/qnt.c
  src/rou.c
  src/savefile.c
  src/string.c
  src/system.c
  src/utfsjis.c
  src/webp.c
  src/zlib.c
  )

if(XSYS4_GENERATED_PARSER_DIR)
  target_include_directories(sys4 PRIVATE "${XSYS4_GENERATED_PARSER_DIR}")
  target_sources(sys4 PRIVATE
    "${XSYS4_GENERATED_PARSER_DIR}/ini_lexer.yy.c"
    "${XSYS4_GENERATED_PARSER_DIR}/ini_parser.tab.c")
else()
  find_package(FLEX REQUIRED)
  find_package(BISON REQUIRED)
FLEX_TARGET(ini_lexer src/ini_lexer.l  ${CMAKE_CURRENT_BINARY_DIR}/ini_lexer.yy.c)
BISON_TARGET(ini_parser src/ini_parser.y ${CMAKE_CURRENT_BINARY_DIR}/ini_parser.tab.c
  DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/ini_parser.tab.h)
ADD_FLEX_BISON_DEPENDENCY(ini_lexer ini_parser)

target_include_directories(sys4 PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_sources(sys4 PRIVATE
  ${FLEX_ini_lexer_OUTPUTS}
  ${BISON_ini_parser_OUTPUTS}
  )

endif()

target_link_libraries(sys4 PRIVATE
  m ${ZLIB_DEP} libjpeg-turbo::turbojpeg-static WebP::webp PNG::PNG)

if (ANDROID)
  target_link_libraries(sys4 PRIVATE log)
endif()
if (APPLE)
  target_link_libraries(sys4 PRIVATE "-framework CoreFoundation")
endif()
