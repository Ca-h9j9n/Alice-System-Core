/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <stddef.h>

struct module {
    void *handle;
#ifdef _WIN32
    wchar_t temporary_path[260];
#endif
};

int module_open(struct module *module, const char *name, const unsigned char *data, size_t size);
void module_close(struct module *module);
void *module_symbol(struct module *module, const char *name);
const char *module_error(void);
void wait_for_audio(void);
