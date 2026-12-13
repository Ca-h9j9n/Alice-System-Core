#include <cstdint>
#include "libco.h"
#include "common.h"

namespace {

cothread_t host_thread = nullptr;
cothread_t game_thread = nullptr;

uint64_t frame_count = 0;
uint64_t virtual_time_us = 0;
uint64_t wake_time_us = 0;

}

uint32_t system3_get_ticks()
{
    return static_cast<uint32_t>(virtual_time_us / 1000);
}

void system3_sleep(int ms)
{
    if (ms < 0)
        ms = 0;

    wake_time_us = virtual_time_us + uint64_t(ms) * 1000;

    if (host_thread && game_thread &&
        co_active() == game_thread) {
        co_switch(host_thread);
    }
}

void system3_libretro_set_threads(cothread_t host, cothread_t game)
{
    host_thread = host;
    game_thread = game;
}

void system3_libretro_reset_time()
{
    frame_count = 0;
    virtual_time_us = 0;
    wake_time_us = 0;
}

void system3_libretro_advance_frame()
{
    ++frame_count;
    virtual_time_us = frame_count * 1000000ULL / 60;
}

// Advance virtual time during cooperative shutdown.
// This function does not switch coroutine contexts.
void system3_libretro_advance_shutdown_time()
{
    ++frame_count;
    virtual_time_us = frame_count * 1000000ULL / 60;
}

bool system3_libretro_game_ready()
{
    return virtual_time_us >= wake_time_us;
}

void system3_libretro_resume_game()
{
    if (game_thread && system3_libretro_game_ready())
        co_switch(game_thread);
}

// Shutdown-only resume. The host must ensure that the game coroutine
// has started and has not reached its final suspended state.
void system3_libretro_resume_game_for_shutdown()
{
    if (host_thread && game_thread && co_active() == host_thread)
        co_switch(game_thread);
}
