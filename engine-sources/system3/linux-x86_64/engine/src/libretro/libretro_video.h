#ifndef SYSTEM3_LIBRETRO_VIDEO_H
#define SYSTEM3_LIBRETRO_VIDEO_H

#include <SDL.h>

#include <cstdint>

namespace system3_libretro_video {

bool initialize(unsigned width, unsigned height);

void shutdown();

SDL_Surface* surface();

unsigned width();

unsigned height();

const void* pixels();

unsigned pitch();

// Set the game coordinate extent used by the cursor overlay.
// The renderer logical size determines the output viewport.
void set_cursor_geometry(int width, int height);

// Control the software cursor overlay independently of input.
void set_cursor_visible(bool visible);

// Game-defined cursor patterns.
// Slots 1-10 contain 32x32 pixels in row-major order.
// Pixel values: 0 = transparent, 1 = white, 2 = black.
// The input pattern is copied into internal storage.
bool register_custom_cursor(
    unsigned index,
    const uint8_t (&pattern)[32][32]
);

// Index 0 selects the standard cursor.
// Invalid or unregistered indices use the standard cursor.
void select_custom_cursor(unsigned index);

// Clear all registered patterns and restore the standard cursor.
void reset_custom_cursors();

} // namespace system3_libretro_video

#endif // SYSTEM3_LIBRETRO_VIDEO_H
