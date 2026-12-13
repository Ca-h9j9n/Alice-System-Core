#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#include "fileio.h"
#include "sdl_compat.h"

namespace {

std::filesystem::path resource_directory;

sdl::IOStream* open_filesystem_file(const std::filesystem::path& path)
{
    // RetroArch does not provide SDLActivity's Java asset manager.
    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
        return nullptr;

    auto* stream = SDL_RWFromFP(file, SDL_TRUE);
    if (!stream)
        std::fclose(file);
    return stream;
}

} // namespace

void set_resource_directory(const std::string& directory)
{
    resource_directory = directory;
}

sdl::IOStream* open_resource(const char* name, const char* type)
{
    if (std::strcmp(type, "fonts") == 0 && !resource_directory.empty()) {
        auto shared = resource_directory.parent_path() / "alice" / "fonts" / name;
        if (auto* stream = open_filesystem_file(shared))
            return stream;
    }
    return open_filesystem_file(resource_directory / type / name);
}

sdl::IOStream* open_file(const char* name)
{
    if (!name || !*name)
        return nullptr;

    const std::filesystem::path path(name);
    if (path.is_absolute())
        return open_filesystem_file(path);
    return open_filesystem_file(std::filesystem::path(FILEIO::get_gamedir()) / path);
}
