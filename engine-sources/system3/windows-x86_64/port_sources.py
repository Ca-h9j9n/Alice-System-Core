"""Apply Windows Libretro adjustments in the build tree."""
import sys
from pathlib import Path

source, output = map(Path, sys.argv[1:])


def port(relative, replacements):
    original = (source / relative).read_text(encoding="utf-8")
    for old, new in replacements:
        if old not in original:
            raise ValueError(f"{relative}: source context has changed: {old!r}")
        original = original.replace(old, new)
    dest = output / relative
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not dest.exists() or dest.read_text(encoding="utf-8") != original:
        dest.write_text(original, encoding="utf-8")


port("src/libretro/libretro.cpp", [
    ("const std::filesystem::path game_path(info->path);",
     "const auto game_path = std::filesystem::u8path(info->path);"),
    ("std::filesystem::path(system_dir)", "std::filesystem::u8path(system_dir)"),
    (".string()", ".u8string()"),
])

port("src/fileio.cpp", [
    ('#include "fileio.h"', '#include "fileio.h"\n#include <filesystem>'),
    ('return stat(FindFile(savedir, savefile_name(index).c_str()).c_str(), buf);',
     'return wstat(std::filesystem::u8path(FindFile(savedir, savefile_name(index).c_str())).c_str(), buf);'),
    ('fopen(path.c_str(), "rb")', '_wfopen(std::filesystem::u8path(path).c_str(), L"rb")'),
    ('fopen(path.c_str(), "wb")', '_wfopen(std::filesystem::u8path(path).c_str(), L"wb")'),
])

port("src/generic/mako.cpp", [
    ("const fs::path game_dir(FILEIO::get_gamedir());",
     "const auto game_dir = fs::u8path(FILEIO::get_gamedir());"),
    (".string()", ".u8string()"),
    ('#ifdef _WIN32\n\tif (!is_cd_available()) {',
     '#if defined(_WIN32) && !defined(SYSTEM3_LIBRETRO)\n\tif (!is_cd_available()) {'),
    ('fopen(playlist_path.c_str(), "r")',
     '_wfopen(std::filesystem::u8path(playlist_path).c_str(), L"r")'),
])

port("src/sys/music_decoder.cpp", [
    ('#include <cctype>', '#include <cctype>\n#include <filesystem>'),
    ('drmp3_init_file(&mp3, path.c_str(), nullptr)',
     'drmp3_init_file_w(&mp3, std::filesystem::u8path(path).c_str(), nullptr)'),
    ('vorbis = stb_vorbis_open_filename(path.c_str(), &error, nullptr);',
     'FILE* file = _wfopen(std::filesystem::u8path(path).c_str(), L"rb");\n'
     '\t\tvorbis = file ? stb_vorbis_open_file(file, true, &error, nullptr) : nullptr;'),
])
