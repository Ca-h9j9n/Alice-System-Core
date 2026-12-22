#ifndef SYSTEM3_LIBRETRO_ENGINE_H
#define SYSTEM3_LIBRETRO_ENGINE_H

#include <string>

namespace system3_libretro_engine {

// Initialize the game engine and its Libco execution context.
// The game directory must already be validated by retro_load_game().
bool initialize(
    const std::string& game_directory,
    const std::string& save_directory,
    const std::string& system_directory
);

const std::string& get_system_directory();

// Advance the engine using the Libretro frame scheduler.
// This function must return control to the frontend.
void run_frame();

// Release engine resources and the game coroutine.
// The game coroutine must not be active during shutdown.
void shutdown();

// Return true while the game engine is running.
bool is_running();

} // namespace system3_libretro_engine

#endif // SYSTEM3_LIBRETRO_ENGINE_H
