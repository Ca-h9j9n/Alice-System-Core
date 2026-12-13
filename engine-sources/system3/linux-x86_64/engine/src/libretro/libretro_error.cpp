#include <cstdarg>
#include <cstdio>
#include <stdexcept>

#include <SDL.h>

#include "common.h"

[[noreturn]] void sys_error(const char* format, ...)
{
    char buf[512];

    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);

    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                 "System3 fatal error: %s", buf);

    // The Libco game entry point must catch this exception.
    throw std::runtime_error(buf);
}

void sys_warning(const char* format, ...)
{
    char buf[1024];

    va_list args;
    va_start(args, format);
    std::vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);

    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", buf);
}
