/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _GNU_SOURCE
#include "module.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static char error_message[120];

int module_open(struct module *module, const char *name, const unsigned char *data, size_t size)
{
    wchar_t directory[MAX_PATH];
    DWORD length = GetTempPathW(MAX_PATH, directory);
    if (length && length < MAX_PATH &&
        GetTempFileNameW(directory, L"ali", 0, module->temporary_path)) {
        HANDLE file = CreateFileW(module->temporary_path, GENERIC_WRITE, 0, NULL,
                                  TRUNCATE_EXISTING, FILE_ATTRIBUTE_TEMPORARY, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            bool ok = size <= UINT32_MAX &&
                      WriteFile(file, data, (DWORD)size, &written, NULL) && written == size;
            CloseHandle(file);
            if (ok)
                module->handle = LoadLibraryExW(module->temporary_path, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
    }
    if (module->handle)
        return 1;
    snprintf(error_message, sizeof(error_message), "Windows loader error %lu for %s", GetLastError(), name);
    module_close(module);
    return 0;
}

void module_close(struct module *module)
{
    if (module->handle)
        FreeLibrary(module->handle);
    if (module->temporary_path[0])
        DeleteFileW(module->temporary_path);
    *module = (struct module){0};
}

void *module_symbol(struct module *module, const char *name)
{
    return (void *)GetProcAddress(module->handle, name);
}

const char *module_error(void) { return error_message; }
void wait_for_audio(void) { Sleep(1); }
#else
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __ANDROID__
#include <android/dlext.h>
#include <link.h>

struct image_location {
    uintptr_t address;
    size_t size;
    off64_t offset;
    bool found;
};

static int find_file_offset(struct dl_phdr_info *info, size_t size, void *userdata)
{
    (void)size;
    struct image_location *image = userdata;
    for (unsigned i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr) *segment = &info->dlpi_phdr[i];
        uintptr_t start = info->dlpi_addr + segment->p_vaddr;
        if (segment->p_type != PT_LOAD || image->address < start)
            continue;
        uintptr_t within = image->address - start;
        if (within > segment->p_filesz || image->size > segment->p_filesz - within)
            continue;
        image->offset = segment->p_offset + within;
        image->found = true;
        return 1;
    }
    return 0;
}

static void *open_payload(struct module *module, const char *name, const unsigned char *data, size_t size)
{
    (void)module;
    Dl_info owner;
    struct image_location image = {(uintptr_t)data, size, 0, false};
    dl_iterate_phdr(find_file_offset, &image);
    long page_size = sysconf(_SC_PAGESIZE);
    if (!image.found || page_size <= 0 || image.offset % page_size ||
        !dladdr(data, &owner) || !owner.dli_fname) {
        errno = EINVAL;
        return NULL;
    }
    int fd = open(owner.dli_fname, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return NULL;
    android_dlextinfo options = {
        .flags = ANDROID_DLEXT_USE_LIBRARY_FD | ANDROID_DLEXT_USE_LIBRARY_FD_OFFSET |
                 ANDROID_DLEXT_FORCE_LOAD,
        .library_fd = fd,
        .library_fd_offset = image.offset
    };
    void *handle = android_dlopen_ext(name, RTLD_NOW | RTLD_LOCAL, &options);
    close(fd);
    return handle;
}
#else
#include <sys/syscall.h>

static void *open_payload(struct module *module, const char *name, const unsigned char *data, size_t size)
{
    (void)module;
    int fd = (int)syscall(SYS_memfd_create, name, 1U /* MFD_CLOEXEC */);
    if (fd < 0)
        return NULL;
    while (size) {
        ssize_t count = write(fd, data, size);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0) {
            close(fd);
            return NULL;
        }
        data += count;
        size -= (size_t)count;
    }
    char fd_path[48];
    snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", fd);
    // dlopen caches its path, including for modules pinned by GNU-unique symbols.
    // A private, unique alias avoids selecting a previously loaded engine if
    // the kernel has reused the same descriptor number.
    char directory[] = "/tmp/alice-libretro-XXXXXX";
    char path[sizeof(directory) + 16];
    void *handle = NULL;
    if (mkdtemp(directory)) {
        snprintf(path, sizeof(path), "%s/core.so", directory);
        if (!symlink(fd_path, path)) {
            handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
            unlink(path);
        }
        rmdir(directory);
    }
    int error = errno;
    close(fd);
    errno = error;
    return handle;
}
#endif

static char error_message[512];

int module_open(struct module *module, const char *name, const unsigned char *data, size_t size)
{
    dlerror();
    module->handle = open_payload(module, name, data, size);
    if (module->handle)
        return 1;
    const char *loader = dlerror();
    snprintf(error_message, sizeof(error_message), "%s", loader ? loader : strerror(errno));
    return 0;
}

void module_close(struct module *module)
{
    if (module->handle) {
        dlclose(module->handle);
    }
    module->handle = NULL;
}

void *module_symbol(struct module *module, const char *name) { return dlsym(module->handle, name); }
const char *module_error(void) { return error_message; }
void wait_for_audio(void)
{
    const struct timespec delay = {0, 1000000};
    nanosleep(&delay, NULL);
}
#endif
