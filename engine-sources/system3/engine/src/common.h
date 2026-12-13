/*
	ALICE SOFT SYSTEM 3 for Win32

	[ Common Header ]
*/

#ifndef _COMMON_H_
#define _COMMON_H_

#define SYSTEM3_VERSION "1.8.0"

#include <stdint.h>

// Game-engine time source. Libretro supplies virtual frame time.
#ifdef SYSTEM3_LIBRETRO
uint32_t system3_get_ticks();
void system3_sleep(int ms);
#else
#define system3_get_ticks SDL_GetTicks
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

#define FONT_RESOURCE_NAME "MTLc3m.ttf"

// type definition
typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;

#define ERROR sys_error
#define WARNING(fmt, ...) sys_warning("%s:%d: " fmt "\n", __func__, __LINE__, ##__VA_ARGS__)
#define NOTICE SDL_Log

[[noreturn]] void sys_error(const char* format, ...);
void sys_warning(const char* format, ...);

#ifdef _MSC_VER
#define strcasecmp _stricmp
#endif

extern uint32_t sdl_custom_event_type;
enum CustomEvent {
	DEBUGGER_COMMAND,
	DISABLE_CD_MENU,
};

#endif
