#ifndef SYSTEM3_LIBRETRO_TIME_H
#define SYSTEM3_LIBRETRO_TIME_H

#include <cstdint>
#include "libco.h"

// Virtual time source used by the System3 game engine.
uint32_t system3_get_ticks();
void system3_sleep(int ms);

// Register the frontend and game coroutine contexts.
void system3_libretro_set_threads(cothread_t host, cothread_t game);

// Reset and advance virtual frame time.
void system3_libretro_reset_time();
void system3_libretro_advance_frame();

// Advance virtual time during cooperative shutdown.
void system3_libretro_advance_shutdown_time();

// Check whether the game coroutine is ready to resume.
bool system3_libretro_game_ready();

// Resume the game coroutine when its wake time has arrived.
void system3_libretro_resume_game();
void system3_libretro_resume_game_for_shutdown();

#endif // SYSTEM3_LIBRETRO_TIME_H
