#include <limits.h>
#include <cstring>
#include <filesystem>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#ifdef _WIN32
#include <windows.h>
#undef ERROR
#endif
#include "common.h"
#include "fileio.h"
#include "sdl_compat.h"

namespace {

// Empty means use the original compile-time resource directory.
std::string resource_directory;

}

void set_resource_directory(const std::string& dir)
{
    resource_directory = dir;
    while (resource_directory.size() > 1 &&
           resource_directory.back() == '/')
        resource_directory.pop_back();
}

sdl::IOStream* open_resource(const char* name, const char* type) {
#ifdef _WIN32
	// On Windows, read from resource.
	HINSTANCE hInst = GetModuleHandle(NULL);
	HRSRC hRes = FindResource(hInst, name, type);
	HGLOBAL hGlobal = LoadResource(hInst, hRes);
	if (!hGlobal) {
		WARNING("Cannot load resource %s (type: %s)", name, type);
		return NULL;
	}
	return sdl::IOFromConstMem(LockResource(hGlobal), SizeofResource(hInst, hRes));
#else
	// On Android, read from APK assets.
	// On other platforms, read from a file under RESOURCE_PATH.
	std::string base = resource_directory.empty()
		? RESOURCE_PATH : resource_directory + "/";
	if (std::strcmp(type, "fonts") == 0 && !resource_directory.empty()) {
		auto shared = std::filesystem::path(resource_directory).parent_path() / "alice" / "fonts" / name;
		if (auto* stream = sdl::IOFromFile(shared.c_str(), "rb"))
			return stream;
	}
	std::string path = base + type + "/" + name;
	return sdl::IOFromFile(path.c_str(), "rb");
#endif
}

sdl::IOStream* open_file(const char* name) {
	if (!name || !*name)
		return NULL;

	std::string path = name;

	// Resolve game-specific relative paths against the ROM directory.
	if (path[0] != '/' && path[0] != '\\' &&
	    !(path.size() >= 2 && path[1] == ':')) {
		path = FILEIO::get_gamedir() + "/" + path;
	}

#ifdef __ANDROID__
	// SDL_IOFromFile() treats relative paths as APK assets on Android.
	char absolute_path[PATH_MAX];
	if (!realpath(path.c_str(), absolute_path))
		return NULL;
	return sdl::IOFromFile(absolute_path, "rb");
#else
	return sdl::IOFromFile(path.c_str(), "rb");
#endif
}
