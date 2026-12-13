#include <cstring>
#include <filesystem>
#include <string>

#include "fileio.h"
#include "sdl_compat.h"

namespace {
std::filesystem::path resource_directory;

sdl::IOStream* open_read_only(const std::filesystem::path& path)
{
    // SDL interprets Windows filenames supplied to SDL_RWFromFile as UTF-8.
    const auto utf8_path = path.u8string();
    return sdl::IOFromFile(utf8_path.c_str(), "rb");
}
} // namespace

void set_resource_directory(const std::string& directory)
{
    resource_directory = std::filesystem::u8path(directory);
}

sdl::IOStream* open_resource(const char* name, const char* type)
{
    if (std::strcmp(type, "fonts") == 0 && !resource_directory.empty()) {
        auto shared = resource_directory.parent_path() / "alice" / "fonts" / name;
        if (auto* stream = open_read_only(shared))
            return stream;
    }
    return open_read_only(resource_directory / type / name);
}

sdl::IOStream* open_file(const char* name)
{
    if (!name || !*name)
        return nullptr;

    const auto path = std::filesystem::u8path(name);
    if (path.is_absolute())
        return open_read_only(path);
    return open_read_only(std::filesystem::u8path(FILEIO::get_gamedir()) / path);
}
