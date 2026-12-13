#ifndef SYSTEM3_LIBRETRO_INPUT_H
#define SYSTEM3_LIBRETRO_INPUT_H

#include <cstdint>
#include "libretro.h"

// Convert RetroArch joypad state to System3 key bits.
uint8_t system3_libretro_poll_joypad(retro_input_state_t input_state);

// Called by the RetroArch host side once per frame.
void system3_libretro_set_input(uint8_t key_state);

// Called by the System3 game side.
uint8_t system3_libretro_get_key();

// Clear the stored input state.
void system3_libretro_reset_input();

// Virtual mouse state, independent of SDL mouse events.
void system3_libretro_poll_mouse(retro_input_state_t input_state);
void system3_libretro_set_mouse_bounds(int width, int height);
void system3_libretro_get_mouse_position(int* x, int* y);
void system3_libretro_set_mouse_position(int x, int y);
uint8_t system3_libretro_get_mouse_buttons();
int system3_libretro_get_mouse_wheel();
bool system3_libretro_mouse_active();

#endif // SYSTEM3_LIBRETRO_INPUT_H
