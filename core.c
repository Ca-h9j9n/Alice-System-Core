/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "libretro.h"
#include "module.h"
#include "core-api.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

struct engine {
    const char *extension;
    const char *name;
    const unsigned char *start;
    const unsigned char *end;
    struct module module;
#define ENTRY(symbol) __typeof__(&symbol) symbol;
    CORE_API(ENTRY)
#undef ENTRY
};

extern const unsigned char sy3_start[], sy3_end[];
extern const unsigned char s35_start[], s35_end[];
extern const unsigned char sy4_start[], sy4_end[];

static struct engine engines[] = {
    {.extension = "sy3", .name = "System 3", .start = sy3_start, .end = sy3_end},
    {.extension = "s35", .name = "System 3.5", .start = s35_start, .end = s35_end},
    {.extension = "sy4", .name = "System 4", .start = sy4_start, .end = sy4_end}
};

static struct engine *active;
static retro_environment_t environment;
static retro_log_printf_t log_message;
static retro_video_refresh_t video;
static _Atomic(retro_audio_sample_t) audio;
static _Atomic(retro_audio_sample_batch_t) audio_batch;
static retro_input_poll_t poll;
static retro_input_state_t input;
static unsigned controller_type[16];
static bool controller_configured[16];
static bool content_loaded;

static _Atomic(retro_audio_callback_t) audio_pull;
static _Atomic(retro_audio_set_state_callback_t) audio_state;
static atomic_uint audio_in_flight;
static bool audio_registered;
static retro_hw_context_reset_t hw_reset;
static retro_hw_context_reset_t hw_destroy;

// Frontends can attach or replace their callbacks after loading content.
static void video_frame(const void *data, unsigned width, unsigned height, size_t pitch)
{
    if (video)
        video(data, width, height, pitch);
}

static void audio_sample(int16_t left, int16_t right)
{
    retro_audio_sample_t output = atomic_load(&audio);
    if (output)
        output(left, right);
}

static size_t audio_frames(const int16_t *data, size_t frames)
{
    retro_audio_sample_batch_t output = atomic_load(&audio_batch);
    if (output)
        return output(data, frames);
    retro_audio_sample_t sample = atomic_load(&audio);
    if (sample)
        for (size_t i = 0; i < frames; ++i)
            sample(data[i * 2], data[i * 2 + 1]);
    return frames;
}

static void poll_input(void)
{
    if (poll)
        poll();
}

static int16_t read_input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    return input ? input(port, device, index, id) : 0;
}

static void audio_callback(void)
{
    atomic_fetch_add(&audio_in_flight, 1);
    retro_audio_callback_t callback = atomic_load(&audio_pull);
    if (callback)
        callback();
    atomic_fetch_sub(&audio_in_flight, 1);
}

static void audio_set_state(bool enabled)
{
    atomic_fetch_add(&audio_in_flight, 1);
    retro_audio_set_state_callback_t callback = atomic_load(&audio_state);
    if (callback)
        callback(enabled);
    atomic_fetch_sub(&audio_in_flight, 1);
}

static void stop_audio(void)
{
    atomic_store(&audio_pull, NULL);
    atomic_store(&audio_state, NULL);
    while (atomic_load(&audio_in_flight))
        wait_for_audio();
}

static void hardware_reset(void) { if (hw_reset) hw_reset(); }
static void hardware_destroy(void) { if (hw_destroy) hw_destroy(); }

static bool engine_environment(unsigned command, void *data)
{
    if (command == RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK) {
        const struct retro_audio_callback *request = data;
        struct retro_audio_callback callback = {0};
        stop_audio();
        if (request && request->callback) {
            atomic_store(&audio_pull, request->callback);
            atomic_store(&audio_state, request->set_state);
            callback = (struct retro_audio_callback){audio_callback, audio_set_state};
        }
        bool accepted = environment(command, &callback);
        audio_registered = accepted && callback.callback;
        if (!audio_registered)
            stop_audio();
        return accepted;
    }
    if (command == RETRO_ENVIRONMENT_SET_HW_RENDER && data) {
        struct retro_hw_render_callback *request = data;
        struct retro_hw_render_callback callback = *request;
        hw_reset = request->context_reset;
        hw_destroy = request->context_destroy;
        callback.context_reset = hw_reset ? hardware_reset : NULL;
        callback.context_destroy = hw_destroy ? hardware_destroy : NULL;
        if (!environment(command, &callback)) {
            hw_reset = hw_destroy = NULL;
            return false;
        }
        request->get_current_framebuffer = callback.get_current_framebuffer;
        request->get_proc_address = callback.get_proc_address;
        return true;
    }
    return environment(command, data);
}

static bool supports_extension(const char *list, const char *extension)
{
    for (const char *token = list; token && *token;) {
        size_t length = strcspn(token, "|");
        if (length == strlen(extension) && !strncmp(token, extension, length))
            return true;
        token = token[length] ? token + length + 1 : NULL;
    }
    return false;
}

static bool bind_engine(struct engine *engine)
{
    if (engine->module.handle)
        return true;
    char name[40];
    snprintf(name, sizeof(name), "alice-%s.so", engine->extension);
    size_t size = (uintptr_t)engine->end - (uintptr_t)engine->start;
    if (!module_open(&engine->module, name, engine->start, size)) {
        if (log_message)
            log_message(RETRO_LOG_ERROR, "Alice_System: %s module: %s\n", engine->name, module_error());
        return false;
    }

#define BIND(symbol) \
    if (!(engine->symbol = (__typeof__(engine->symbol))module_symbol(&engine->module, #symbol))) { \
        if (log_message) \
            log_message(RETRO_LOG_ERROR, "Alice_System: %s is missing %s\n", engine->name, #symbol); \
        module_close(&engine->module); \
        return false; \
    }
    CORE_API(BIND)
#undef BIND
    struct retro_system_info info = {0};
    engine->retro_get_system_info(&info);
    if (engine->retro_api_version() != RETRO_API_VERSION ||
        !supports_extension(info.valid_extensions, engine->extension)) {
        if (log_message)
            log_message(RETRO_LOG_ERROR, "Alice_System: unexpected module for %s.\n", engine->name);
        module_close(&engine->module);
        return false;
    }
    return true;
}

static struct engine *engine_for_path(const char *path)
{
    const char *extension = path ? strrchr(path, '.') : NULL;
    if (!extension || strlen(extension) != 4)
        return NULL;
    char key[4] = {0};
    for (unsigned i = 0; i < 3; ++i) {
        char c = extension[i + 1];
        key[i] = c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
    }
    for (unsigned i = 0; i < sizeof(engines) / sizeof(*engines); ++i)
        if (!strcmp(engines[i].extension, key))
            return &engines[i];
    return NULL;
}

unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_set_environment(retro_environment_t callback) { environment = callback; }
void retro_set_video_refresh(retro_video_refresh_t callback) { video = callback; }
void retro_set_audio_sample(retro_audio_sample_t callback) { atomic_store(&audio, callback); }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t callback) { atomic_store(&audio_batch, callback); }
void retro_set_input_poll(retro_input_poll_t callback) { poll = callback; }
void retro_set_input_state(retro_input_state_t callback) { input = callback; }

void retro_init(void)
{
    struct retro_log_callback logger = {0};
    log_message = environment && environment(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logger) ? logger.log : NULL;
}

void retro_get_system_info(struct retro_system_info *info)
{
    *info = (struct retro_system_info){"Alice_System", "1.21", "sy3|SY3|s35|S35|sy4|SY4", true, false};
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
    if (active)
        active->retro_get_system_av_info(info);
    else
        *info = (struct retro_system_av_info){{640, 480, 2048, 2048, 0}, {60, 44100}};
}

bool retro_load_game(const struct retro_game_info *game)
{
    if (active || !environment || !game)
        return false;
    struct engine *engine = engine_for_path(game->path);
    if (!engine || !bind_engine(engine))
        return false;

    static const struct retro_variable empty_options[] = {{NULL, NULL}};
    environment(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)empty_options);
    active = engine;
    engine->retro_set_environment(engine_environment);
    engine->retro_set_video_refresh(video_frame);
    engine->retro_set_audio_sample(audio_sample);
    engine->retro_set_audio_sample_batch(audio_frames);
    engine->retro_set_input_poll(poll_input);
    engine->retro_set_input_state(read_input);
    engine->retro_init();
    if (!engine->retro_load_game(game)) {
        retro_unload_game();
        return false;
    }
    content_loaded = true;
    for (unsigned i = 0; i < sizeof(controller_configured) / sizeof(*controller_configured); ++i)
        if (controller_configured[i])
            engine->retro_set_controller_port_device(i, controller_type[i]);
    if (log_message)
        log_message(RETRO_LOG_INFO, "Alice_System: %s selected.\n", engine->name);
    return true;
}

void retro_unload_game(void)
{
    if (!active)
        return;
    stop_audio();
    if (content_loaded)
        active->retro_unload_game();
    active->retro_deinit();
    if (audio_registered)
        engine_environment(RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK, NULL);
    hw_reset = hw_destroy = NULL;
    content_loaded = false;
    active = NULL;
}

void retro_deinit(void)
{
    retro_unload_game();
    for (unsigned i = 0; i < sizeof(engines) / sizeof(*engines); ++i)
        module_close(&engines[i].module);
    memset(controller_configured, 0, sizeof(controller_configured));
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
    if (port < sizeof(controller_configured) / sizeof(*controller_configured)) {
        controller_type[port] = device;
        controller_configured[port] = true;
    }
    if (active)
        active->retro_set_controller_port_device(port, device);
}

void retro_run(void) { if (active) active->retro_run(); }
void retro_reset(void) { if (active) active->retro_reset(); }
unsigned retro_get_region(void) { return active ? active->retro_get_region() : RETRO_REGION_NTSC; }
size_t retro_serialize_size(void) { return active ? active->retro_serialize_size() : 0; }
bool retro_serialize(void *data, size_t size) { return active && active->retro_serialize(data, size); }
bool retro_unserialize(const void *data, size_t size) { return active && active->retro_unserialize(data, size); }
void retro_cheat_reset(void) { if (active) active->retro_cheat_reset(); }
void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
    if (active)
        active->retro_cheat_set(index, enabled, code);
}
void *retro_get_memory_data(unsigned id) { return active ? active->retro_get_memory_data(id) : NULL; }
size_t retro_get_memory_size(unsigned id) { return active ? active->retro_get_memory_size(id) : 0; }
bool retro_load_game_special(unsigned type, const struct retro_game_info *game, size_t count)
{
    (void)type;
    (void)game;
    (void)count;
    return false;
}
