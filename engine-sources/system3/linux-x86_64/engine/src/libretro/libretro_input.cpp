#include "libretro_input.h"
#include <algorithm>

namespace {

uint8_t current_key_state = 0;

struct MouseState {
    int width = 640;
    int height = 400;
    int x = 320;
    int y = 200;
    uint8_t buttons = 0;
    int wheel = 0;
    bool active = false;
};

MouseState mouse;

int clamp_mouse_coordinate(int64_t value, int extent)
{
    return static_cast<int>(
        std::clamp<int64_t>(value, 0, extent - 1)
    );
}

} // namespace

uint8_t system3_libretro_poll_joypad(retro_input_state_t input_state)
{
    if (!input_state)
        return 0;

    uint8_t key = 0;

    const auto pressed = [input_state](unsigned id) {
        return input_state(0, RETRO_DEVICE_JOYPAD, 0, id) != 0;
    };

    if (pressed(RETRO_DEVICE_ID_JOYPAD_UP))    key |= 0x01;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_DOWN))  key |= 0x02;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_LEFT))  key |= 0x04;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_RIGHT)) key |= 0x08;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_B))     key |= 0x20;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_A))     key |= 0x10;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_Y))     key |= 0x40;
    if (pressed(RETRO_DEVICE_ID_JOYPAD_X))     key |= 0x80;

    return key;
}

void system3_libretro_set_input(uint8_t key_state)
{
    current_key_state = key_state;
}

uint8_t system3_libretro_get_key()
{
    return current_key_state;
}

void system3_libretro_reset_input()
{
    current_key_state = 0;
    mouse = MouseState{};
}

void system3_libretro_poll_mouse(retro_input_state_t input_state)
{
    mouse.buttons = 0;

    if (!input_state)
        return;

    const auto read = [input_state](unsigned id) {
        return input_state(0, RETRO_DEVICE_MOUSE, 0, id);
    };

    const int dx = read(RETRO_DEVICE_ID_MOUSE_X);
    const int dy = read(RETRO_DEVICE_ID_MOUSE_Y);

    mouse.x = clamp_mouse_coordinate(
        static_cast<int64_t>(mouse.x) + dx,
        mouse.width
    );

    mouse.y = clamp_mouse_coordinate(
        static_cast<int64_t>(mouse.y) + dy,
        mouse.height
    );

    if (read(RETRO_DEVICE_ID_MOUSE_LEFT))
        mouse.buttons |= 0x10;

    if (read(RETRO_DEVICE_ID_MOUSE_RIGHT))
        mouse.buttons |= 0x20;

    const int wheel_delta =
        (read(RETRO_DEVICE_ID_MOUSE_WHEELUP) != 0) -
        (read(RETRO_DEVICE_ID_MOUSE_WHEELDOWN) != 0);

    mouse.wheel = std::clamp(
        mouse.wheel + wheel_delta,
        -32767,
        32767
    );

    if (dx || dy || mouse.buttons || wheel_delta)
        mouse.active = true;
}

void system3_libretro_set_mouse_bounds(int width, int height)
{
    if (width <= 0 || height <= 0)
        return;

    mouse.width = width;
    mouse.height = height;

    mouse.x = clamp_mouse_coordinate(mouse.x, width);
    mouse.y = clamp_mouse_coordinate(mouse.y, height);
}

void system3_libretro_get_mouse_position(int* x, int* y)
{
    if (x)
        *x = mouse.x;

    if (y)
        *y = mouse.y;
}

void system3_libretro_set_mouse_position(int x, int y)
{
    mouse.x = clamp_mouse_coordinate(x, mouse.width);
    mouse.y = clamp_mouse_coordinate(y, mouse.height);
}

uint8_t system3_libretro_get_mouse_buttons()
{
    return mouse.buttons;
}

int system3_libretro_get_mouse_wheel()
{
    const int value = mouse.wheel;
    mouse.wheel = 0;
    return value;
}

bool system3_libretro_mouse_active()
{
    return mouse.active;
}
