#ifndef XS35_RETRO_HOST_H
#define XS35_RETRO_HOST_H

#include <SDL.h>
#include <stdint.h>

void xs35_retro_run_engine(const char *directory, const char *gothic, const char *mincho);
void xs35_retro_resolve_resource(const char **path);
char *xs35_retro_path(const char *path);
void xs35_retro_ready(void);
void xs35_retro_yield(int msec);
void xs35_retro_finish(int status);
uint32_t xs35_retro_ticks(void);
SDL_Renderer *xs35_retro_resize_video(int width, int height);
void xs35_retro_cleanup_video(void);
void xs35_retro_audio_start(void);
int xs35_retro_joypad(void);
int xs35_retro_mouse_buttons(void);
SDL_Point xs35_retro_mouse_position(void);
void xs35_retro_warp_mouse(int x, int y);

#ifdef XSYSTEM35_LIBRETRO_MANUAL_MIXER
/* SDL_mixer internal audio lock, backed by the Libretro mixer mutex. */
void Mix_LockAudio(void);
void Mix_UnlockAudio(void);
#endif

#endif
