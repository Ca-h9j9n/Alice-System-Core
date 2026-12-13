#include "libretro_video.h"
#include "libretro_input.h"
#include <vector>
#include <cstring>
#include <algorithm>
#include <cmath>

#include <SDL.h>
#include <limits>

// Experimental SDL2 internal lifecycle initialization.
extern "C" void SDL_InitMainThread(void);

SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;

namespace {

SDL_Surface* output_surface = nullptr;
unsigned output_width = 0;
unsigned output_height = 0;

// Cursor composition never modifies the SDL output surface.
std::vector<uint32_t> cursor_frame;
bool cursor_visible = true;

// Game coordinates are independent of the output surface.
int cursor_internal_width = 0;
int cursor_internal_height = 0;

struct CursorViewport {
    int x;
    int y;
    int width;
    int height;
};

bool map_cursor_to_output(
    int& mouse_x,
    int& mouse_y,
    CursorViewport& viewport
)
{
    if (!g_renderer || !output_surface)
        return false;

    const int ow = output_surface->w;
    const int oh = output_surface->h;

    if (ow <= 0 || oh <= 0)
        return false;

    int lw = 0;
    int lh = 0;

    SDL_RenderGetLogicalSize(g_renderer, &lw, &lh);

    if (lw <= 0 || lh <= 0) {
        lw = ow;
        lh = oh;
    }

    const int iw = cursor_internal_width > 0
        ? cursor_internal_width : ow;

    const int ih = cursor_internal_height > 0
        ? cursor_internal_height : oh;

    float sx = 1.0f;
    float sy = 1.0f;

    SDL_RenderGetScale(g_renderer, &sx, &sy);

    if (!std::isfinite(sx) ||
        !std::isfinite(sy) ||
        sx <= 0.0f || sy <= 0.0f)
        return false;

    viewport = {0, 0, ow, oh};

    const float want_aspect =
        static_cast<float>(lw) / lh;

    const float real_aspect =
        static_cast<float>(ow) / oh;

    if (std::fabs(want_aspect - real_aspect) >= 0.0001f) {
        if (want_aspect > real_aspect) {
            const double h = std::floor(lh * sy);

            if (h < 1 || h > oh)
                return false;

            viewport.height = static_cast<int>(h);
            viewport.y = (oh - viewport.height) / 2;
        } else {
            const double w = std::floor(lw * sx);

            if (w < 1 || w > ow)
                return false;

            viewport.width = static_cast<int>(w);
            viewport.x = (ow - viewport.width) / 2;
        }
    }

    mouse_x = std::clamp(mouse_x, 0, iw - 1);
    mouse_y = std::clamp(mouse_y, 0, ih - 1);

    const float lx =
        static_cast<float>(mouse_x) * lw / iw;

    const float ly =
        static_cast<float>(mouse_y) * lh / ih;

    const double ox =
        viewport.x + static_cast<double>(lx) * sx;

    const double oy =
        viewport.y + static_cast<double>(ly) * sy;

    mouse_x = static_cast<int>(std::clamp(
        ox,
        static_cast<double>(viewport.x),
        static_cast<double>(
            viewport.x + viewport.width - 1
        )
    ));

    mouse_y = static_cast<int>(std::clamp(
        oy,
        static_cast<double>(viewport.y),
        static_cast<double>(
            viewport.y + viewport.height - 1
        )
    ));

    return true;
}

constexpr unsigned CUSTOM_CURSOR_COUNT = 10;
constexpr int CUSTOM_CURSOR_SIZE = 32;
constexpr int CUSTOM_CURSOR_HOTSPOT = 2;

struct CustomCursor {
    uint8_t pattern[CUSTOM_CURSOR_SIZE][CUSTOM_CURSOR_SIZE] = {};
    bool registered = false;
};

CustomCursor custom_cursors[CUSTOM_CURSOR_COUNT];
unsigned selected_custom_cursor = 0;

constexpr char cursor_shape[][13] = {
    "B...........",
    "BB..........",
    "BWB.........",
    "BWWB........",
    "BWWWB.......",
    "BWWWWB......",
    "BWWWWWB.....",
    "BWWWWWWB....",
    "BWWWWWWWB...",
    "BWWWWWWWWB..",
    "BWWWWWWWWWB.",
    "BWWWWWBBBBBB",
    "BWWBWWB.....",
    "BWB.BWWB....",
    "BB..BWWB....",
    "B....BWWB...",
    ".....BWWB...",
    "......BB....",
};

} // namespace

namespace system3_libretro_video {

void set_cursor_geometry(int width, int height)
{
    if (width <= 0 || height <= 0)
        return;

    cursor_internal_width = width;
    cursor_internal_height = height;
}

void set_cursor_visible(bool visible)
{
    cursor_visible = visible;
}

bool register_custom_cursor(
    unsigned index,
    const uint8_t (&pattern)[32][32]
)
{
    if (index == 0 || index > CUSTOM_CURSOR_COUNT)
        return false;

    // Validate the entire pattern before changing a slot.
    for (int y = 0; y < CUSTOM_CURSOR_SIZE; ++y) {
        for (int x = 0; x < CUSTOM_CURSOR_SIZE; ++x) {
            if (pattern[y][x] > 2)
                return false;
        }
    }

    CustomCursor& cursor = custom_cursors[index - 1];

    std::memcpy(
        cursor.pattern,
        pattern,
        sizeof(cursor.pattern)
    );

    cursor.registered = true;
    return true;
}

void select_custom_cursor(unsigned index)
{
    if (index >= 1 &&
        index <= CUSTOM_CURSOR_COUNT &&
        custom_cursors[index - 1].registered) {
        selected_custom_cursor = index;
    } else {
        selected_custom_cursor = 0;
    }
}

void reset_custom_cursors()
{
    selected_custom_cursor = 0;

    for (auto& cursor : custom_cursors)
        cursor = CustomCursor{};
}

bool initialize(unsigned width, unsigned height)
{
    if (output_surface || g_renderer)
        return false;

    if (width == 0 || height == 0 ||
        width > static_cast<unsigned>(std::numeric_limits<int>::max()) ||
        height > static_cast<unsigned>(std::numeric_limits<int>::max()))
        return false;

    SDL_InitMainThread();

    if (SDL_Init(0) != 0) {
        return false;
    }

    SDL_Surface* new_surface = SDL_CreateRGBSurfaceWithFormat(
        0, static_cast<int>(width), static_cast<int>(height),
        32, SDL_PIXELFORMAT_ARGB8888);

    if (!new_surface) {
        SDL_Quit();
        return false;
    }

    SDL_Renderer* new_renderer = SDL_CreateSoftwareRenderer(new_surface);

    if (!new_renderer) {
        SDL_FreeSurface(new_surface);
        SDL_Quit();
        return false;
    }

    output_surface = new_surface;
    g_renderer = new_renderer;
    output_width = width;
    output_height = height;

    cursor_visible = true;
    cursor_internal_width = 0;
    cursor_internal_height = 0;
    reset_custom_cursors();

    return true;
}

void shutdown()
{
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = nullptr;
    }

    if (output_surface) {
        SDL_FreeSurface(output_surface);
        output_surface = nullptr;
    }

    output_width = 0;
    output_height = 0;
    std::vector<uint32_t>().swap(cursor_frame);
    cursor_visible = true;
    cursor_internal_width = 0;
    cursor_internal_height = 0;
    reset_custom_cursors();

    SDL_Quit();
}

SDL_Surface* surface()
{
    return output_surface;
}

unsigned width()
{
    return output_width;
}

unsigned height()
{
    return output_height;
}

const void* pixels()
{
    if (!output_surface)
        return nullptr;

    if (!cursor_visible ||
        !system3_libretro_mouse_active())
        return output_surface->pixels;

    const size_t row_bytes =
        static_cast<size_t>(output_surface->pitch);

    if (row_bytes % sizeof(uint32_t) != 0)
        return output_surface->pixels;

    const size_t stride = row_bytes / sizeof(uint32_t);

    if (stride < output_width || output_height == 0 ||
        stride > std::numeric_limits<size_t>::max() / output_height)
        return output_surface->pixels;

    const size_t pixel_count = stride * output_height;

    if (pixel_count > cursor_frame.max_size())
        return output_surface->pixels;

    cursor_frame.resize(pixel_count);

    if (SDL_MUSTLOCK(output_surface)) {
        if (SDL_LockSurface(output_surface) != 0)
            return output_surface->pixels;

        std::memcpy(
            cursor_frame.data(),
            output_surface->pixels,
            pixel_count * sizeof(uint32_t)
        );

        SDL_UnlockSurface(output_surface);
    } else {
        std::memcpy(
            cursor_frame.data(),
            output_surface->pixels,
            pixel_count * sizeof(uint32_t)
        );
    }

    int mouse_x = 0;
    int mouse_y = 0;

    system3_libretro_get_mouse_position(&mouse_x, &mouse_y);

    CursorViewport viewport{};

    if (!map_cursor_to_output(
            mouse_x, mouse_y, viewport))
        return output_surface->pixels;

    // Draw a registered game-defined cursor instead of the arrow.
    if (selected_custom_cursor >= 1 &&
        selected_custom_cursor <= CUSTOM_CURSOR_COUNT &&
        custom_cursors[selected_custom_cursor - 1].registered) {

        const CustomCursor& cursor =
            custom_cursors[selected_custom_cursor - 1];

        for (int cy = 0; cy < CUSTOM_CURSOR_SIZE; ++cy) {
            for (int cx = 0; cx < CUSTOM_CURSOR_SIZE; ++cx) {
                const uint8_t pixel = cursor.pattern[cy][cx];

                if (pixel == 0)
                    continue;

                const int64_t x =
                    static_cast<int64_t>(mouse_x) +
                    cx - CUSTOM_CURSOR_HOTSPOT;

                const int64_t y =
                    static_cast<int64_t>(mouse_y) +
                    cy - CUSTOM_CURSOR_HOTSPOT;

                if (x < viewport.x || y < viewport.y ||
                    x >= viewport.x + viewport.width ||
                    y >= viewport.y + viewport.height)
                    continue;

                cursor_frame[
                    static_cast<size_t>(y) * stride +
                    static_cast<size_t>(x)
                ] = pixel == 1 ? 0xffffffffu : 0xff000000u;
            }
        }

        return cursor_frame.data();
    }

    for (int cy = 0; cy < 18; ++cy) {
        for (int cx = 0; cx < 12; ++cx) {
            const char pixel = cursor_shape[cy][cx];

            if (pixel == '.')
                continue;

            const int64_t x = static_cast<int64_t>(mouse_x) + cx;
            const int64_t y = static_cast<int64_t>(mouse_y) + cy;

            if (x < viewport.x || y < viewport.y ||
                x >= viewport.x + viewport.width ||
                y >= viewport.y + viewport.height)
                continue;

            cursor_frame[
                static_cast<size_t>(y) * stride +
                static_cast<size_t>(x)
            ] = pixel == 'W' ? 0xffffffffu : 0xff000000u;
        }
    }

    return cursor_frame.data();
}

unsigned pitch()
{
    return output_surface ? static_cast<unsigned>(output_surface->pitch) : 0;
}

} // namespace system3_libretro_video
