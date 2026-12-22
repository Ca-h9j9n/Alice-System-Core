#include "libretro_engine.h"
#include "config.h"
#include "game_id.h"
#include "fileio.h"
#include "nact.h"
#include "texthook.h"

#include <SDL.h>
#include <memory>
#include <string>

#include "libco.h"
#include "libretro_time.h"
#include "libretro_video.h"

namespace {

constexpr unsigned VIDEO_WIDTH = 640;
constexpr unsigned VIDEO_HEIGHT = 400;

cothread_t host_thread = nullptr;
cothread_t game_thread = nullptr;

std::unique_ptr<Config> game_config;
std::unique_ptr<GameId> game_id;

bool initialized = false;
bool running = false;

// Game coroutine lifecycle state.
// These flags are accessed only from the Libretro host thread
// and its cooperatively scheduled Libco game coroutine.
bool game_started = false;
bool game_finished = false;
bool shutdown_requested = false;
bool game_failed = false;

// SDL custom-event identifier normally defined by sdlmain.cpp.
// Libretro does not link sdlmain.cpp.
} // namespace

std::unique_ptr<NACT> g_nact;

uint32_t sdl_custom_event_type = 0;

namespace {

// Called only from the game coroutine after NACT execution has ended.
// The host must not delete the game coroutine until game_finished is true.
[[noreturn]] void finish_game_coroutine()
{
    g_nact.reset();

    running = false;
    game_finished = true;

    // The Libco entry function must never return.
    // The host will release the completed coroutine.
    for (;;) {
        co_switch(host_thread);
    }
}

// Libco game entry point. This function must never return.
// Config and GameId are owned by the host and outlive g_nact.
void game_coroutine_entry()
{
    try {
        if (!shutdown_requested && game_config && game_id) {
            g_nact.reset(NACT::create(*game_config, *game_id));

            if (g_nact && !shutdown_requested) {
                running = true;
                g_nact->mainloop();
            }
        }
    }
    catch (...) {
        game_failed = true;
    }

    finish_game_coroutine();
}

} // namespace

namespace system3_libretro_engine {

static std::string system_dir;
const std::string& get_system_directory() { return system_dir; }

bool initialize(
    const std::string& game_directory,
    const std::string& save_directory,
    const std::string& system_directory)
{
    if (initialized)
        return false;

    if (game_directory.empty() || save_directory.empty())
        return false;

    system_dir = system_directory;
    host_thread = co_active();

    if (!host_thread)
        return false;

    try {
        FILEIO::set_gamedir(game_directory);
        FILEIO::set_savedir(save_directory);

        char program_name[] = "system3_libretro";
        char* argv[] = {program_name, nullptr};

        auto config = std::make_unique<Config>(1, argv);

        // Use the game-local save directory supplied by Libretro.
        config->save_dir = save_directory;

        auto detected_game = std::make_unique<GameId>(*config);

        game_config = std::move(config);
        game_id = std::move(detected_game);
    }
    catch (...) {
        game_id.reset();
        game_config.reset();
        host_thread = nullptr;
        return false;
    }

    if (!system3_libretro_video::initialize(
            VIDEO_WIDTH, VIDEO_HEIGHT)) {
        game_id.reset();
        game_config.reset();
        host_thread = nullptr;
        return false;
    }

    system3_libretro_reset_time();
    system3_libretro_set_threads(host_thread, nullptr);

    game_thread = nullptr;
    running = false;
    game_started = false;
    game_finished = false;
    shutdown_requested = false;
    game_failed = false;

    // Create the game coroutine without starting NACT yet.
    // Its entry point runs on the first retro_run() frame.
    constexpr unsigned GAME_STACK_SIZE = 1024 * 1024;
    game_thread = co_create(GAME_STACK_SIZE, game_coroutine_entry);

    if (!game_thread) {
        system3_libretro_set_threads(nullptr, nullptr);
        system3_libretro_reset_time();
        system3_libretro_video::shutdown();
        game_id.reset();
        game_config.reset();
        host_thread = nullptr;
        return false;
    }

    system3_libretro_set_threads(host_thread, game_thread);

    // Apply the game's TextHook configuration only after successful
    // initialization, matching the standalone engine.
    texthook_set_mode(game_config->texthook_mode);
    texthook_set_suppression_list(
        game_config->texthook_suppressions.c_str());

    initialized = true;
    return true;
}

void run_frame()
{
    if (!initialized)
        return;

    system3_libretro_advance_frame();

    if (!game_thread || game_finished)
        return;

    // Start the newly created game coroutine exactly once.
    if (!game_started) {
        if (shutdown_requested)
            return;

        game_started = true;
        system3_libretro_resume_game();
        return;
    }

    // Resume a started coroutine, including during NACT initialization.
    // The virtual-time scheduler determines when it is ready.
    system3_libretro_resume_game();
}

void shutdown()
{
    shutdown_requested = true;

    // An unstarted coroutine has no active game stack frames.
    // It can be released without entering its entry function.
    if (game_thread && !game_started) {
        system3_libretro_set_threads(nullptr, nullptr);
        co_delete(game_thread);
        game_thread = nullptr;
    }

    // Request graceful termination while the NACT object is valid.
    if (game_thread && game_started && !game_finished) {
        if (g_nact) {
            g_nact->quit(0);
        }

        // Allow NACT to unwind through multiple cooperative yields.
        // Each resume must return to the host before the next attempt.
        constexpr unsigned MAX_SHUTDOWN_RESUMES = 64;

        for (unsigned attempt = 0;
             attempt < MAX_SHUTDOWN_RESUMES && !game_finished;
             ++attempt) {
            // Keep virtual timers progressing during shutdown.
            system3_libretro_advance_shutdown_time();
            system3_libretro_resume_game_for_shutdown();
        }

        // Never release a coroutine with live C++ stack frames.
        if (!game_finished) {
            return;
        }
    }

    // A completed coroutine has already destroyed g_nact.
    if (game_thread && game_finished) {
        system3_libretro_set_threads(nullptr, nullptr);
        co_delete(game_thread);
        game_thread = nullptr;
    }

    system3_libretro_set_threads(nullptr, nullptr);
    system3_libretro_reset_time();

    // Reset TextHook only after the game coroutine has finished.
    texthook_set_mode(TexthookMode::NONE);
    texthook_set_suppression_list("");

    // GameId may reference strings owned by Config.
    game_id.reset();
    game_config.reset();

    if (initialized)
        system3_libretro_video::shutdown();

    host_thread = nullptr;
    running = false;
    game_started = false;
    game_finished = false;
    shutdown_requested = false;
    game_failed = false;
    initialized = false;
}

bool is_running()
{
    return initialized && running;
}

} // namespace system3_libretro_engine
