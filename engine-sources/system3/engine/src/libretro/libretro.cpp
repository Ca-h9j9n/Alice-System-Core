#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <cstdio>

#include "fileio.h"
#include "sdl_compat.h"

#include "libretro.h"
#include "libretro_engine.h"
#include "libretro_input.h"
#include "libretro_video.h"
#include "mako.h"

namespace {

retro_environment_t environ_cb = nullptr;
retro_video_refresh_t video_cb = nullptr;
retro_audio_sample_t audio_cb = nullptr;
retro_audio_sample_batch_t audio_batch_cb = nullptr;
retro_input_poll_t input_poll_cb = nullptr;
retro_input_state_t input_state_cb = nullptr;

constexpr unsigned VIDEO_WIDTH = 640;
constexpr unsigned VIDEO_HEIGHT = 400;
constexpr unsigned VIDEO_MAX_WIDTH = 640;
constexpr unsigned VIDEO_MAX_HEIGHT = 424;
constexpr double VIDEO_FPS = 60.0;
constexpr double AUDIO_RATE = 44100.0;

} // namespace

extern "C" {

unsigned retro_api_version(void)
{
    return RETRO_API_VERSION;
}

void retro_set_environment(retro_environment_t cb)
{
    environ_cb = cb;
}

void retro_set_video_refresh(retro_video_refresh_t cb)
{
    video_cb = cb;
}

void retro_set_audio_sample(retro_audio_sample_t cb)
{
    audio_cb = cb;
}

void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
    audio_batch_cb = cb;
}

void retro_set_input_poll(retro_input_poll_t cb)
{
    input_poll_cb = cb;
}

void retro_set_input_state(retro_input_state_t cb)
{
    input_state_cb = cb;
}

void retro_get_system_info(struct retro_system_info* info)
{
    if (!info)
        return;

    std::memset(info, 0, sizeof(*info));
    info->library_name = "System3";
    info->library_version = "1.8.0-Libretro-DEV";
    info->valid_extensions = "dat|DAT|sy3|SY3";
    info->need_fullpath = true;
    info->block_extract = false;
}

void retro_get_system_av_info(struct retro_system_av_info* info)
{
    if (!info)
        return;

    std::memset(info, 0, sizeof(*info));
    info->geometry.base_width = VIDEO_WIDTH;
    info->geometry.base_height = VIDEO_HEIGHT;
    info->geometry.max_width = VIDEO_MAX_WIDTH;
    info->geometry.max_height = VIDEO_MAX_HEIGHT;
    info->geometry.aspect_ratio = 0.0f;
    info->timing.fps = VIDEO_FPS;
    info->timing.sample_rate = AUDIO_RATE;
}

void retro_init(void)
{
    system3_libretro_reset_input();
}

void retro_deinit(void)
{
    system3_libretro_reset_input();
}

void retro_reset(void)
{
    // TODO: Reset the System3 engine after integration.
}

bool retro_load_game(const struct retro_game_info* info)
{
    if (!info || !info->path || !info->path[0])
        return false;

    const std::filesystem::path game_path(info->path);
    const std::filesystem::path game_dir = game_path.parent_path();

    if (game_dir.empty())
        return false;

    // SY3 is a game-local launcher, not a scenario archive.
    // Preserve the original DAT launch behavior.
    if (game_path.extension() == ".sy3" ||
        game_path.extension() == ".SY3")
    {
        std::error_code ec;

        if (!std::filesystem::is_regular_file(game_path, ec))
            return false;

        // Recognized scenario archives used by supported games.
        const char* candidates[] = {
            "ADISK.DAT",
            "GDISK.DAT",
            "AGAME.DAT",
            "ADISK.PAT"
        };

        bool found = false;

        for (const char* name : candidates) {
            ec.clear();

            if (std::filesystem::is_regular_file(
                    game_dir / name, ec)) {
                found = true;
                break;
            }
        }

        if (!found)
            return false;
    }

    FILEIO::set_gamedir(game_dir.string());

    // Store System3 save files beside the loaded game data.
    // Game-local storage prevents ASLEEP_*.DAT collisions.
    const std::string save_dir = game_dir.string();

    enum retro_pixel_format pixel_format =
        RETRO_PIXEL_FORMAT_XRGB8888;

    if (!environ_cb ||
        !environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT,
                    &pixel_format))
    {
        return false;
    }

    FILEIO::set_savedir(save_dir);

    const char* system_dir = nullptr;
    if (!environ_cb(
            RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY,
            &system_dir) ||
        !system_dir || !system_dir[0])
    {
        return false;
    }

    const std::filesystem::path resource_dir =
        std::filesystem::path(system_dir) / "system3";

    set_resource_directory(resource_dir.string());

    system3_libretro_reset_input();

    // Initialize SDL and create the System3 game coroutine.
    // Game execution will be connected to retro_run() separately.
    return system3_libretro_engine::initialize(
        game_dir.string(),
        save_dir,
        system_dir
    );
}

void retro_unload_game(void)
{
    system3_libretro_engine::shutdown();
    system3_libretro_reset_input();
}

void retro_run(void)
{
    if (input_poll_cb)
        input_poll_cb();

    const uint8_t key_state = system3_libretro_poll_joypad(input_state_cb);
    system3_libretro_set_input(key_state);
    system3_libretro_poll_mouse(input_state_cb);

    system3_libretro_engine::run_frame();

    if (video_cb) {
        const void* frame_pixels =
            system3_libretro_video::pixels();

        if (frame_pixels) {
            video_cb(
                frame_pixels,
                system3_libretro_video::width(),
                system3_libretro_video::height(),
                system3_libretro_video::pitch()
            );
        }
    }

    // Generate 44.1 kHz stereo audio for one 60 Hz video frame.
    constexpr int AUDIO_FRAMES = 735;
    int16_t audio_buffer[AUDIO_FRAMES * 2] = {};

    if (system3_libretro_engine::is_running()) {
        MAKO::render_audio(audio_buffer, AUDIO_FRAMES);
    }

    if (audio_batch_cb) {
        audio_batch_cb(audio_buffer, AUDIO_FRAMES);
    } else if (audio_cb) {
        for (int i = 0; i < AUDIO_FRAMES; ++i) {
            audio_cb(audio_buffer[i * 2], audio_buffer[i * 2 + 1]);
        }
    }
}

size_t retro_serialize_size(void)
{
    return 0;
}

bool retro_serialize(void* data, size_t size)
{
    (void)data;
    (void)size;
    return false;
}

bool retro_unserialize(const void* data, size_t size)
{
    (void)data;
    (void)size;
    return false;
}

void retro_cheat_reset(void)
{
    // Cheat support is not implemented.
}

void retro_cheat_set(unsigned index, bool enabled, const char* code)
{
    (void)index;
    (void)enabled;
    (void)code;
    // Cheat support is not implemented.
}

void* retro_get_memory_data(unsigned id)
{
    (void)id;
    return nullptr;
}

size_t retro_get_memory_size(unsigned id)
{
    (void)id;
    return 0;
}

unsigned retro_get_region(void)
{
    return RETRO_REGION_NTSC;
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
    (void)port;
    (void)device;
    // TODO: Handle RetroArch controller device selection.
}

bool retro_load_game_special(unsigned game_type,
                             const struct retro_game_info* info,
                             size_t num_info)
{
    (void)game_type;
    (void)info;
    (void)num_info;
    // Libretro subsystems are not supported.
    return false;
}

} // extern "C"
