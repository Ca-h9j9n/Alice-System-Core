# Credits and notices

System 4 Libretro is based on xsystem4 and libsys4 by Nunuhara Cabbage and their contributors. The original copyright notices and GPL terms are in the corresponding source and the included GPL texts. The Libretro API header carries its own permissive notice. The fonts retain their individual license files in `system/xsystem4/fonts`.

SDL2 is statically linked in all four builds. The Android, Windows and Linux ARM64 builds also statically link FreeType, zlib, libffi, libjpeg-turbo, libwebp, libpng, libsndfile, FLAC, libogg, libvorbis and Opus. Android additionally links libucontext and Windows links GLEW. The source uses cglm headers. The Linux x86_64 build dynamically links its remaining libraries. License texts are included for these libraries and for the bundled cJSON, PL_MPEG, sts_mixer, vector helpers and GARbro-derived code.

Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.

libsndfile is used under the GNU Lesser General Public License. The accompanying source archive includes the libsndfile source, the linkable inputs and relink instructions for replacing the statically linked library. Modification for personal use and reverse engineering for debugging those modifications are permitted under the applicable license terms.

Project names identify the software and compatible content. See the corresponding source for the source-level notices and attribution.
