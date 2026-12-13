# Third-party software and fonts / 第三者ソフトウェアとフォント

The core is distributed under GPL version 2 or later, with the original notices present in `engine/`. The four packages use the corresponding source archive `system35-libretro-rc1-source.tar.gz` from the same release. It contains the engine, the dependency sources and patches as built, and the build scripts.

コアはGPL v2以降です。4環境に対応するソース一式は、同じリリースの `system35-libretro-rc1-source.tar.gz` に収録します。第三者ソフトウェアの個別の著作権表示と使用許諾は、同梱ファイルとソースに収録されています。

| Component | Source in the archive | Notices |
|---|---|---|
| XSystem35 SDL2 engine | `engine/` with base commit listed in `UPSTREAM-ENGINE.txt` | GPL v2 or later, upstream source notices |
| SDL2 | Debian 2.32.4+dfsg-1 | zlib and file-specific terms in SDL2-Debian.txt |
| SDL2_mixer | Upstream 2.8.1 | zlib and codec-specific notices |
| minimp3 | SDL2_mixer 2.8.1 source snapshot | CC0 |
| stb_vorbis | SDL2_mixer 2.8.1 source snapshot | MIT terms retained |
| dr_flac | SDL2_mixer 2.8.1 source snapshot | Dual-license notice retained |
| libogg, libopus, libopusfile | SDL-maintained snapshots v1.3.5-SDL, v1.4-SDL, v0.12-SDL | BSD 3-clause, with file-specific notices in source |
| libxmp | Debian 4.6.2-2 | MIT and file-specific terms |
| FreeType | Debian 2.13.3+dfsg-1+deb13u2 | FreeType License and accompanying file-specific notices |
| zlib | Debian 1:1.3.dfsg+really1.3.1-1+deb13u1 | zlib |
| libco and Libretro headers | `engine/src/libretro/vendor/` | Public domain and MIT-style terms in the relevant files |
| microui and nanojpeg | `engine/src/` | Original notices included |
| Motoya L Cedar `MTLc3m.ttf` | `engine/fonts/`, matches Debian fonts-motoya-l-cedar 1.01-7 | Apache 2.0, Motoya copyright |
| `mincho.ttf` | `engine/fonts/`, renamed subset of IPA Mincho 003.03 | IPA Font License v1.0 |

All four builds use minimp3 for MP3 decoding, with no mpg123 linked. Platform runtime libraries provided by the operating system are used at runtime.

IPA Mincho original distribution is included as `third-party/ipam00303.zip` in the corresponding source. Font provenance, generation and replacement instructions are in [FONTS.md](FONTS.md).
