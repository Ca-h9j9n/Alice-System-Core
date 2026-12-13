/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <SDL_mixer.h>
#include <libco.h>
#include <libretro.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "input.h"
#include "filecheck.h"
#ifdef _WIN32
#include <windows.h>
void xs35_release_windows_fiber(void);
#endif
#include "retro_host.h"
#include "system.h"

enum { WIDTH = 640, HEIGHT = 480, MAX_WIDTH = 2048, MAX_HEIGHT = 2048 };
enum { RATE = 44100, FPS = 60, PER_FRAME = RATE / FPS };
enum { AUDIO_CAPACITY = 8192, AUDIO_TARGET = 3072, AUDIO_MAX_ADJUST = PER_FRAME / 40 };

static retro_environment_t env;
static retro_video_refresh_t video;
static retro_audio_sample_t audio;
static retro_audio_sample_batch_t audio_batch;
static retro_input_poll_t input_poll;
static retro_input_state_t input_state;

static cothread_t frontend, engine;
static bool ready, stopped, audio_output_ready;
static uint64_t frame, wake_time;
#ifdef XSYSTEM35_ANDROID_STARTUP_TRACE
#include <android/log.h>
#include <inttypes.h>
#define startup_log(...) __android_log_print(ANDROID_LOG_INFO, "System35Startup", __VA_ARGS__)
#define frame_log(phase) do { \
    if (frame <= 120) startup_log("frame %" PRIu64 " %s", frame, phase); \
} while (0)
#else
#define startup_log(...) ((void)0)
#define frame_log(phase) ((void)0)
#endif
static int pad, buttons;
static SDL_Point pointer;
static bool mouse_active, dpad_mouse, dpad_mouse_default, select_down;
static const char dpad_mouse_option[] = "system35_dpad_mouse";
#ifdef __ANDROID__
static const char touch_mouse_option[] = "system35_touch_mouse";
static bool touch_mouse;
#endif
static SDL_Surface *screen;
static unsigned reported_width, reported_height;
static char *directory, *content_path, *gothic_font, *mincho_font;
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
void xs35_mix_audio(Uint8 *stream, int length);
bool xs35_mixer_init(void);
void xs35_mixer_deinit(void);
static bool mixer_ready, threaded_audio, audio_enabled;
static retro_log_printf_t log_message;
static const char audio_option[] = "system35_audio_scheduling";
enum { MIX_FRAME_COUNT = 1024 };
static int16_t mix_buffer[MIX_FRAME_COUNT][2];
static size_t mix_offset = MIX_FRAME_COUNT;

static void read_audio(int16_t *samples, size_t frames)
{
    for (size_t output = 0; output < frames;) {
        if (mix_offset == MIX_FRAME_COUNT) {
            xs35_mix_audio((Uint8 *)mix_buffer, sizeof(mix_buffer));
            mix_offset = 0;
        }
        size_t count = SDL_min(frames - output, MIX_FRAME_COUNT - mix_offset);
        memcpy(samples + output * 2, mix_buffer + mix_offset, count * sizeof(mix_buffer[0]));
        mix_offset += count;
        output += count;
    }
}

static void threaded_audio_set_state(bool enabled)
{
    Mix_LockAudio();
    audio_enabled = enabled;
    Mix_UnlockAudio();
}

static void threaded_audio_callback(void)
{
    enum { FRAMES = 512 };
    int16_t samples[FRAMES * 2] = {0};

    Mix_LockAudio();
    bool enabled = audio_enabled;
    if (enabled && audio_output_ready)
        read_audio(samples, FRAMES);
    Mix_UnlockAudio();

    if (enabled)
        audio_batch(samples, FRAMES);
}

static void register_audio_callback(void)
{
    struct retro_variable option = {audio_option, NULL};
    env(RETRO_ENVIRONMENT_GET_VARIABLE, &option);
    if (audio_batch && (!option.value || strcmp(option.value, "Frame synchronized"))) {
        struct retro_audio_callback callback = {threaded_audio_callback, threaded_audio_set_state};
        threaded_audio = env(RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK, &callback);
    }
    if (log_message)
        log_message(RETRO_LOG_INFO, "System 3.5: audio scheduling is %s.\n",
                    threaded_audio ? "threaded" : "frame synchronized");
}
#else
static bool audio_subsystem;
static SDL_mutex *audio_mutex;
static int16_t queue[AUDIO_CAPACITY][2];
static size_t read_position, pending;
static bool audio_primed;
static int audio_fill;
static int16_t last_sample[2];
#endif

static char *join(const char *base, const char *name)
{
    size_t length = strlen(base) + strlen(name) + 2;
    char *path = malloc(length);
    if (path)
        snprintf(path, length, "%s/%s", base, name);
    return path;
}

char *xs35_retro_path(const char *path)
{
    return path[0] == '/' ? strdup(path) : join(directory, path);
}

void xs35_retro_resolve_resource(const char **path)
{
    if (!*path)
        return;
    char *resolved = xs35_retro_path(*path);
    if (!resolved)
        sys_error("Cannot resolve game resource path");
    free((void *)*path);
    *path = resolved;
}

static uint64_t ticks(void)
{
    return frame * 1000 / FPS;
}

uint32_t xs35_retro_ticks(void)
{
    return (uint32_t)ticks();
}

void xs35_retro_yield(int msec)
{
    wake_time = ticks() + (msec < 0 ? 0 : (unsigned)msec);
    co_switch(frontend);
}

void xs35_retro_ready(void)
{
    startup_log("engine ready");
    ready = true;
    xs35_retro_yield(0);
}

void xs35_retro_finish(int status)
{
    startup_log("engine finish status %d", status);
    stopped = true;
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    Mix_LockAudio();
    audio_output_ready = false;
    Mix_UnlockAudio();
#endif
    if (status == 0 && env)
        env(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
    co_switch(frontend);
}

SDL_Renderer *xs35_retro_resize_video(int width, int height)
{
    if (width <= 0 || height <= 0 || width > MAX_WIDTH || height > MAX_HEIGHT) {
        SDL_SetError("Unsupported view dimensions: %d x %d", width, height);
        return NULL;
    }
    startup_log("resize %d x %d", width, height);
    xs35_retro_cleanup_video();
    screen = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!screen)
        return NULL;
    xs35_retro_warp_mouse(pointer.x, pointer.y);
    return SDL_CreateSoftwareRenderer(screen);
}

void xs35_retro_cleanup_video(void)
{
    SDL_FreeSurface(screen);
    screen = NULL;
}

#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
static void postmix(void *unused, Uint8 *bytes, int length)
{
    (void)unused;
    const int16_t *samples = (const int16_t *)bytes;
    SDL_LockMutex(audio_mutex);
    for (int i = 0; i + 3 < length; i += 4) {
        if (pending == AUDIO_CAPACITY) {
            read_position = (read_position + 1) % AUDIO_CAPACITY;
            --pending;
        }
        size_t write_position = (read_position + pending) % AUDIO_CAPACITY;
        queue[write_position][0] = samples[i / 2];
        queue[write_position][1] = samples[i / 2 + 1];
        ++pending;
    }
    SDL_UnlockMutex(audio_mutex);
    memset(bytes, 0, (size_t)length);
}

#endif

void xs35_retro_audio_start(void)
{
    int rate, channels;
    Uint16 format;
    if (Mix_QuerySpec(&rate, &format, &channels) &&
        rate == RATE && format == AUDIO_S16SYS && channels == 2) {
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
        Mix_LockAudio();
        audio_output_ready = true;
        Mix_UnlockAudio();
#else
        if (audio_mutex) {
            Mix_SetPostMix(postmix, NULL);
            audio_output_ready = true;
        }
#endif
    }
}

#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
static void read_audio(int16_t samples[PER_FRAME * 2])
{
    // The mixer supplies blocks on its own clock. Average over the block
    // arrivals, then adjust the input rate slightly to keep a reserve.
    bool restarting = !audio_primed;
    if (restarting) {
        if (pending < AUDIO_TARGET)
            return;
        audio_primed = true;
        audio_fill = (int)pending;
    }
    audio_fill += ((int)pending - audio_fill) / 8;
    int adjustment = SDL_clamp((audio_fill - AUDIO_TARGET) / 40,
                               -AUDIO_MAX_ADJUST, AUDIO_MAX_ADJUST);
    int consume = PER_FRAME + adjustment;
    if (pending <= (size_t)consume) {
        // Fade through a missed batch and refill before resuming output.
        for (int i = 0; i < 32; ++i)
            for (int ch = 0; ch < 2; ++ch)
                samples[i * 2 + ch] = last_sample[ch] * (31 - i) / 32;
        audio_primed = false;
        return;
    }

    for (int i = 0; i < PER_FRAME; ++i) {
        int offset = i * consume;
        size_t position = (read_position + offset / PER_FRAME) % AUDIO_CAPACITY;
        size_t next = (position + 1) % AUDIO_CAPACITY;
        int fraction = offset % PER_FRAME;
        for (int ch = 0; ch < 2; ++ch) {
            int sample = (queue[position][ch] * (PER_FRAME - fraction) +
                          queue[next][ch] * fraction) / PER_FRAME;
            samples[i * 2 + ch] = restarting && i < 32 ? sample * i / 32 : sample;
        }
    }
    last_sample[0] = samples[(PER_FRAME - 1) * 2];
    last_sample[1] = samples[(PER_FRAME - 1) * 2 + 1];
    read_position = (read_position + consume) % AUDIO_CAPACITY;
    pending -= consume;
}

#endif

static void send_audio(void)
{
    int16_t samples[PER_FRAME * 2] = {0};
    if (audio_output_ready) {
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
        read_audio(samples, PER_FRAME);
#else
        SDL_LockMutex(audio_mutex);
        read_audio(samples);
        SDL_UnlockMutex(audio_mutex);
#endif
    }
    if (audio_batch)
        audio_batch(samples, PER_FRAME);
    else if (audio)
        for (size_t i = 0; i < PER_FRAME; ++i)
            audio(samples[2 * i], samples[2 * i + 1]);
}

int xs35_retro_joypad(void) { return pad; }
int xs35_retro_mouse_buttons(void) { return buttons; }
SDL_Point xs35_retro_mouse_position(void) { return pointer; }

void xs35_retro_warp_mouse(int x, int y)
{
    int width = screen ? screen->w : WIDTH;
    int height = screen ? screen->h : HEIGHT;
    pointer = (SDL_Point){SDL_clamp(x, 0, width - 1), SDL_clamp(y, 0, height - 1)};
}

static int stick_motion(unsigned axis)
{
    int value = input_state(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, axis);
    const int deadzone = 8192;
    const int max_step = 12;
    int magnitude = abs(value);
    if (magnitude <= deadzone)
        return 0;
    int step = 1 + (magnitude - deadzone - 1) * max_step / (32768 - deadzone);
    return value < 0 ? -step : step;
}

static void read_input_options(bool loading)
{
    struct retro_variable option = {dpad_mouse_option, NULL};
    bool enabled = env(RETRO_ENVIRONMENT_GET_VARIABLE, &option) &&
        option.value && strcmp(option.value, "enabled") == 0;
    if (loading || enabled != dpad_mouse_default)
        dpad_mouse = enabled;
    dpad_mouse_default = enabled;
#ifdef __ANDROID__
    option = (struct retro_variable){touch_mouse_option, NULL};
    touch_mouse = env(RETRO_ENVIRONMENT_GET_VARIABLE, &option) &&
        option.value && strcmp(option.value, "enabled") == 0;
#endif
}

static void poll_inputs(void)
{
    static const struct { unsigned id; int key; } mappings[] = {
        {RETRO_DEVICE_ID_JOYPAD_UP, SYS35KEY_UP}, {RETRO_DEVICE_ID_JOYPAD_DOWN, SYS35KEY_DOWN},
        {RETRO_DEVICE_ID_JOYPAD_LEFT, SYS35KEY_LEFT}, {RETRO_DEVICE_ID_JOYPAD_RIGHT, SYS35KEY_RIGHT},
        {RETRO_DEVICE_ID_JOYPAD_A, SYS35KEY_RET}, {RETRO_DEVICE_ID_JOYPAD_B, SYS35KEY_SPC},
    };
    if (input_poll)
        input_poll();
    bool updated = false;
    if (env(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated) && updated)
        read_input_options(false);
    pad = buttons = 0;
    if (!input_state)
        return;
    bool select = input_state(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT);
    if (select && !select_down) {
        dpad_mouse = !dpad_mouse;
        struct retro_message message = {dpad_mouse ? "D-pad Mouse: ON" : "D-pad Mouse: OFF", 90};
        env(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
    }
    select_down = select;
    for (size_t i = 0; i < sizeof(mappings) / sizeof(mappings[0]); ++i)
        if (input_state(0, RETRO_DEVICE_JOYPAD, 0, mappings[i].id))
            pad |= mappings[i].key;
    int dx = input_state(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X);
    int dy = input_state(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y);
    dx += stick_motion(RETRO_DEVICE_ID_ANALOG_X);
    dy += stick_motion(RETRO_DEVICE_ID_ANALOG_Y);
    if (dpad_mouse) {
        const int step = 12;
        dx += step * (!!(pad & SYS35KEY_RIGHT) - !!(pad & SYS35KEY_LEFT));
        dy += step * (!!(pad & SYS35KEY_DOWN) - !!(pad & SYS35KEY_UP));
        buttons |= pad & (SYS35KEY_RET | SYS35KEY_SPC);
        pad &= ~(SYS35KEY_UP | SYS35KEY_DOWN | SYS35KEY_LEFT | SYS35KEY_RIGHT |
                 SYS35KEY_RET | SYS35KEY_SPC);
    }
    xs35_retro_warp_mouse(pointer.x + dx, pointer.y + dy);
    if (input_state(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT) ||
        input_state(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X))
        buttons |= SYS35KEY_RET;
    if (input_state(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT) ||
        input_state(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y))
        buttons |= SYS35KEY_SPC;
#ifdef __ANDROID__
    if (touch_mouse &&
        input_state(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_PRESSED) &&
        !input_state(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_IS_OFFSCREEN)) {
        int x = input_state(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X);
        int y = input_state(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y);
        int width = screen ? screen->w : WIDTH;
        int height = screen ? screen->h : HEIGHT;
        xs35_retro_warp_mouse((x + 32767) * (width - 1) / 65534,
                             (y + 32767) * (height - 1) / 65534);
        buttons |= SYS35KEY_RET;
    }
#endif
    mouse_active |= dx || dy || buttons;
}

static void start_engine(void)
{
    xs35_retro_run_engine(directory, gothic_font, mincho_font);
    xs35_retro_finish(1);
}

#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
static void start_audio_subsystem(void)
{
    if (SDL_WasInit(SDL_INIT_AUDIO))
        return;
    const char *hint = SDL_GetHint(SDL_HINT_AUDIODRIVER);
    char *previous = hint ? strdup(hint) : NULL;
    SDL_SetHintWithPriority(SDL_HINT_AUDIODRIVER, "dummy", SDL_HINT_OVERRIDE);
    audio_subsystem = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
    SDL_ResetHint(SDL_HINT_AUDIODRIVER);
    if (previous) {
        SDL_SetHint(SDL_HINT_AUDIODRIVER, previous);
        free(previous);
    }
}

#endif

static bool regular_file(const char *path)
{
#ifdef _WIN32
    wchar_t *wide = fc_wide_path(path);
    DWORD attrs = wide ? GetFileAttributesW(wide) : INVALID_FILE_ATTRIBUTES;
    free(wide);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat info;
    return stat(path, &info) == 0 && S_ISREG(info.st_mode);
#endif
}

static char *find_font(const char *system, const char *name, const char *fallback)
{
    const char *folders[] = {"alice/fonts", "xsystem35/fonts"};
    for (size_t i = 0; system && i < sizeof(folders) / sizeof(*folders); ++i) {
        char *folder = join(system, folders[i]);
        char *path = folder ? join(folder, name) : NULL;
        free(folder);
        if (path && regular_file(path))
            return path;
        free(path);
    }
    return strdup(fallback);
}

bool retro_load_game(const struct retro_game_info *game)
{
    enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (!mixer_ready)
        return false;
#endif
    if (engine || !game || !game->path || !env ||
        !env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format))
        return false;
    if (!regular_file(game->path))
        return false;
    char *content = strdup(game->path);
    if (!content)
        return false;
    char *slash = strrchr(content, '/');
#ifdef _WIN32
    char *backslash = strrchr(content, '\\');
    if (backslash && (!slash || backslash > slash))
        slash = backslash;
#endif
    if (slash)
        slash[slash == content || (slash == content + 2 && content[1] == ':') ? 1 : 0] = '\0';
#ifdef _WIN32
    wchar_t *wide = fc_wide_path(slash ? content : ".");
    wchar_t *absolute = wide ? _wfullpath(NULL, wide, 0) : NULL;
    free(wide);
    if (absolute) {
        char *utf8 = SDL_iconv_string("UTF-8", "UTF-16LE", (const char *)absolute,
                                      (wcslen(absolute) + 1) * sizeof(*absolute));
        directory = utf8 ? strdup(utf8) : NULL;
        SDL_free(utf8);
        free(absolute);
    }
#else
    directory = realpath(slash ? content : ".", NULL);
#endif
    free(content);
    if (!directory)
        return false;
    content_path = strdup(game->path);
    if (!content_path) {
        retro_unload_game();
        return false;
    }
    const char *system = NULL;
    env(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &system);
    gothic_font = find_font(system, "MTLc3m.ttf", DEFAULT_GOTHIC_TTF);
    mincho_font = find_font(system, "mincho.ttf", DEFAULT_MINCHO_TTF);
    if (!gothic_font || !mincho_font) {
        retro_unload_game();
        return false;
    }
#ifdef __ANDROID__
    if (!regular_file(gothic_font) || !regular_file(mincho_font)) {
        struct retro_message message = {
            "System 3.5 fonts missing: copy alice/fonts into RetroArch's System directory.", 240
        };
        env(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
        retro_unload_game();
        return false;
    }
#endif

    startup_log("initializing Libretro content");
    SDL_SetMainReady();
#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    audio_mutex = SDL_CreateMutex();
    start_audio_subsystem();
#endif
    frontend = co_active();
    engine = frontend ? co_create(2 * 1024 * 1024, start_engine) : NULL;
    if (!engine) {
        retro_unload_game();
        return false;
    }
    ready = stopped = false;
    frame = wake_time = 0;
    pad = buttons = 0;
    reported_width = reported_height = 0;
    pointer = (SDL_Point){WIDTH / 2, HEIGHT / 2};
    mouse_active = select_down = false;
    read_input_options(true);
    startup_log("entering engine initialization");
    co_switch(engine);
    startup_log("initial engine return: ready=%d stopped=%d", ready, stopped);
    if (!ready || stopped) {
        retro_unload_game();
        return false;
    }
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (!threaded_audio)
        register_audio_callback();
#endif
    return true;
}

static void unload_content(void)
{
    startup_log("unload content: engine=%d", engine != NULL);
#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (audio_output_ready)
        Mix_SetPostMix(NULL, NULL);
    audio_output_ready = false;
#else
    if (mixer_ready) {
        Mix_LockAudio();
        audio_output_ready = false;
        mix_offset = MIX_FRAME_COUNT;
        Mix_UnlockAudio();
    }
#endif
    if (engine) {
        sys35_remove();
        co_delete(engine);
        engine = NULL;
    }
#ifdef _WIN32
    if (frontend)
        xs35_release_windows_fiber();
#endif
    frontend = NULL;
#ifndef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (audio_subsystem)
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    audio_subsystem = false;
    if (audio_mutex)
        SDL_DestroyMutex(audio_mutex);
    audio_mutex = NULL;
    read_position = pending = 0;
    audio_primed = false;
    audio_fill = 0;
    memset(last_sample, 0, sizeof(last_sample));
#endif
    free(content_path);
    content_path = NULL;
    free(directory);
    free(gothic_font);
    free(mincho_font);
    directory = gothic_font = mincho_font = NULL;
}

void retro_unload_game(void)
{
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (threaded_audio) {
        threaded_audio_set_state(false);
        struct retro_audio_callback callback = {0};
        env(RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK, &callback);
        threaded_audio = false;
    }
#endif
    unload_content();
}

static void send_video(void)
{
    if (!mouse_active) {
        video(screen->pixels, screen->w, screen->h, screen->pitch);
        return;
    }

    static const char arrow[][11] = {
        "#         ",
        "##        ",
        "#.#       ",
        "#..#      ",
        "#...#     ",
        "#....#    ",
        "#.....#   ",
        "#......#  ",
        "#.......# ",
        "#....#####",
        "#..#.#    ",
        "#.# #.#   ",
        "##  #.#   ",
        "#    ##   ",
    };
    uint32_t saved[SDL_arraysize(arrow)][sizeof(arrow[0]) - 1];
    int width = SDL_min((int)SDL_arraysize(saved[0]), screen->w - pointer.x);
    int height = SDL_min((int)SDL_arraysize(saved), screen->h - pointer.y);

    // Composite for the callback only so the software renderer retains the game image.
    for (int y = 0; y < height; ++y) {
        uint32_t *row = (uint32_t *)((uint8_t *)screen->pixels + (pointer.y + y) * screen->pitch) + pointer.x;
        memcpy(saved[y], row, width * sizeof(*row));
        for (int x = 0; x < width; ++x) {
            if (arrow[y][x] == '#')
                row[x] = 0x00000000;
            else if (arrow[y][x] == '.')
                row[x] = 0x00ffffff;
        }
    }
    video(screen->pixels, screen->w, screen->h, screen->pitch);
    for (int y = 0; y < height; ++y) {
        uint32_t *row = (uint32_t *)((uint8_t *)screen->pixels + (pointer.y + y) * screen->pitch) + pointer.x;
        memcpy(row, saved[y], width * sizeof(*row));
    }
}

void retro_run(void)
{
    if (!engine || stopped)
        return;
    frame_log("input");
    poll_inputs();
    ++frame;
    if (ticks() >= wake_time) {
        frame_log("engine enter");
        co_switch(engine);
        frame_log("engine return");
    }
    if (screen) {
        if (reported_width != (unsigned)screen->w || reported_height != (unsigned)screen->h) {
            struct retro_game_geometry geometry = {screen->w, screen->h, MAX_WIDTH, MAX_HEIGHT, 0.0f};
            env(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
            reported_width = screen->w;
            reported_height = screen->h;
        }
        if (video) {
            frame_log("video enter");
            send_video();
            frame_log("video return");
        }
    }
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (threaded_audio)
        return;
#endif
    frame_log("audio enter");
    send_audio();
    frame_log("audio return");
}

unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_set_environment(retro_environment_t cb)
{
    static const struct retro_variable options[] = {
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
        {audio_option, "Audio scheduling (reload content); Threaded|Frame synchronized"},
#endif
        {dpad_mouse_option, "D-pad Mouse; disabled|enabled"},
#ifdef __ANDROID__
        {touch_mouse_option, "Touchscreen Mouse; disabled|enabled"},
#endif
        {NULL, NULL},
    };
    env = cb;
    env(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)options);
}
void retro_set_video_refresh(retro_video_refresh_t cb) { video = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { audio = cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { input_poll = cb; }
void retro_set_input_state(retro_input_state_t cb) { input_state = cb; }
void retro_init(void)
{
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    struct retro_log_callback logger = {0};
    log_message = env(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logger) ? logger.log : NULL;
    mixer_ready = xs35_mixer_init();
#endif
}

void retro_deinit(void)
{
    retro_unload_game();
#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
    if (mixer_ready) {
        xs35_mixer_deinit();
        mixer_ready = false;
    }
#endif
}
void retro_reset(void)
{
    if (!engine || !directory)
        return;

    struct retro_game_info game = {0};
    char *path = strdup(content_path);
    if (!path)
        return;
    game.path = path;
    unload_content();
    if (!retro_load_game(&game)) {
        retro_unload_game();
        env(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
    }
    free(path);
}
void retro_set_controller_port_device(unsigned port, unsigned device) {}
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) {}
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t count) { return false; }
size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *data, size_t size) { return false; }
bool retro_unserialize(const void *data, size_t size) { return false; }
void *retro_get_memory_data(unsigned id) { return NULL; }
size_t retro_get_memory_size(unsigned id) { return 0; }
unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
void retro_get_system_info(struct retro_system_info *info)
{
    *info = (struct retro_system_info){"System 3.5 Libretro (Threaded Audio Test)", "2.20.0-audio-test", "ald|s35", true, false};
}
void retro_get_system_av_info(struct retro_system_av_info *info)
{
    *info = (struct retro_system_av_info){{WIDTH, HEIGHT, MAX_WIDTH, MAX_HEIGHT, 0.0f}, {FPS, RATE}};
}
