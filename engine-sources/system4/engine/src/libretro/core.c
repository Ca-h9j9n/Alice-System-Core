// SPDX-License-Identifier: GPL-2.0-or-later
#define _XOPEN_SOURCE 700
#include "input.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <EGL/egl.h>
#include <EGL/eglext.h>
#ifdef XSYS4_USE_GBM
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#ifdef XSYS4_USE_GLX
#include <GL/glx.h>
#endif
#endif
#include "gfx/gl.h"
#include <SDL.h>
#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <strings.h>
#if defined(__ANDROID__)
#include <libucontext/libucontext.h>
typedef libucontext_ucontext_t xsys4_context_t;
#define getcontext libucontext_getcontext
#define makecontext libucontext_makecontext
#define setcontext libucontext_setcontext
#define swapcontext libucontext_swapcontext
#elif !defined(_WIN32)
#include <ucontext.h>
typedef ucontext_t xsys4_context_t;
#endif
#include "system4/file.h"

#include "libretro.h"
#include "host.h"
#include "xsystem4.h"

enum { DEFAULT_FPS = 60, LOW_FPS = 30, SAMPLE_RATE = 44100, MAX_SIZE = 2048 };
static unsigned fps = DEFAULT_FPS;

static retro_environment_t environment;
static retro_log_printf_t frontend_log;
static retro_video_refresh_t video;
static _Atomic(retro_audio_sample_batch_t) audio;
static atomic_bool audio_enabled, audio_game_running;
static atomic_uint threaded_requests, threaded_signal_blocks;
static bool threaded_audio;
static retro_input_poll_t poll_input;
static retro_input_state_t input;
#ifdef _WIN32
static HWND graphics_window;
static HDC graphics_dc;
static HGLRC graphics_context;
static const wchar_t window_class[] = L"XSystem4LibretroOffscreen";
static bool owns_window_class;
static void *frontend, *engine;
static bool owns_frontend_fiber;
#else
static EGLDisplay display;
static EGLContext context;
static EGLSurface surface;
static bool owns_display;
#ifdef XSYS4_USE_GBM
static void *gbm_library;
static struct gbm_device *gbm_device;
static struct gbm_surface *gbm_surface;
static int gbm_fd = -1;
static void (*destroy_gbm_device)(struct gbm_device *);
static void (*destroy_gbm_surface)(struct gbm_surface *);
#endif
static xsys4_context_t frontend, engine;
static union { long double align; unsigned char bytes[2 * 1024 * 1024]; } stack;
#endif
static char *game_path;
static char save_path[4096];
static bool started, running, in_engine, cursor = true, reset_pending;
static bool request_audio_latency, profile_enabled, buffer_status_registered;
static unsigned consecutive_silent_samples, buffer_occupancy;
static bool buffer_active, underrun_likely;
static struct {
	unsigned frames, over_budget, short_audio_writes;
	unsigned buffer_observations, low_buffer_frames, minimum_occupancy, longest_silence;
	double engine_ms, mix_ms, video_ms, peak_ms;
} timing;
static const char *system_directory;
static unsigned frame_width = 640, frame_height = 480, instructions;
static unsigned submitted_width = 640, submitted_height = 480;
static uint64_t deadline;
static uint32_t *pixels;
static struct {
	GLuint buffer;
	GLsync ready;
	unsigned width, height;
} captures[2];
static unsigned capture_read, capture_write, captures_pending;
static bool can_duplicate, video_changed = true;
static int previous_mouse_x = -1, previous_mouse_y = -1;
static bool previous_cursor;
static int mouse_x = 320, mouse_y = 240;

#ifdef _WIN32
struct graphics_binding {
	HDC dc;
	HGLRC context;
};

static struct graphics_binding current_binding(void)
{
	return (struct graphics_binding) { wglGetCurrentDC(), wglGetCurrentContext() };
}

static void restore_binding(struct graphics_binding previous)
{
	wglMakeCurrent(previous.dc, previous.context);
}

static void destroy_graphics(void)
{
	if (graphics_context)
		wglDeleteContext(graphics_context);
	if (graphics_dc)
		ReleaseDC(graphics_window, graphics_dc);
	if (graphics_window)
		DestroyWindow(graphics_window);
	if (owns_window_class)
		UnregisterClassW(window_class, GetModuleHandleW(NULL));
	graphics_context = NULL;
	graphics_dc = NULL;
	graphics_window = NULL;
	owns_window_class = false;
}

static bool create_graphics(void)
{
	struct graphics_binding previous = current_binding();
	HINSTANCE instance = GetModuleHandleW(NULL);
	WNDCLASSW offscreen_class = {
		.style = CS_OWNDC, .lpfnWndProc = DefWindowProcW,
		.hInstance = instance, .lpszClassName = window_class
	};
	owns_window_class = RegisterClassW(&offscreen_class) != 0;
	if (!owns_window_class && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
		return false;
	graphics_window = CreateWindowExW(0, window_class, L"System 4 Offscreen",
	                                  WS_POPUP, 0, 0, MAX_SIZE, MAX_SIZE,
	                                  NULL, NULL, instance, NULL);
	if (!graphics_window)
		return false;

	graphics_dc = GetDC(graphics_window);
	PIXELFORMATDESCRIPTOR format = {
		.nSize = sizeof(format), .nVersion = 1,
		.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL,
		.iPixelType = PFD_TYPE_RGBA, .cColorBits = 32, .cAlphaBits = 8,
		.iLayerType = PFD_MAIN_PLANE
	};
	int pixel_format = ChoosePixelFormat(graphics_dc, &format);
	if (!pixel_format || !SetPixelFormat(graphics_dc, pixel_format, &format))
		return false;
	graphics_context = wglCreateContext(graphics_dc);
	if (!graphics_context || !wglMakeCurrent(graphics_dc, graphics_context)) {
		restore_binding(previous);
		return false;
	}

	glewExperimental = GL_TRUE;
	GLenum result = glewInit();
	glGetError();
	bool supported = GLEW_VERSION_3_2;
	restore_binding(previous);
	return result == GLEW_OK && supported;
}

static bool bind_graphics(struct graphics_binding previous)
{
	(void)previous;
	return wglMakeCurrent(graphics_dc, graphics_context);
}

#else
struct graphics_binding {
	EGLDisplay display;
	EGLContext context;
	EGLSurface draw, read;
	EGLenum api;
#ifdef XSYS4_USE_GLX
	Display *xdisplay;
	GLXContext xcontext;
	GLXDrawable xdraw, xread;
#endif
};

static struct graphics_binding current_binding(void)
{
	return (struct graphics_binding) {
		eglGetCurrentDisplay(), eglGetCurrentContext(),
		eglGetCurrentSurface(EGL_DRAW), eglGetCurrentSurface(EGL_READ), eglQueryAPI(),
#ifdef XSYS4_USE_GLX
		glXGetCurrentDisplay(), glXGetCurrentContext(),
		glXGetCurrentDrawable(), glXGetCurrentReadDrawable()
#endif
	};
}

static void restore_binding(struct graphics_binding previous)
{
	eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	eglBindAPI(previous.api);
	if (previous.context != EGL_NO_CONTEXT)
		eglMakeCurrent(previous.display, previous.draw, previous.read, previous.context);
#ifdef XSYS4_USE_GLX
	if (previous.xcontext)
		glXMakeContextCurrent(previous.xdisplay, previous.xdraw, previous.xread, previous.xcontext);
#endif
}

static void destroy_graphics(void)
{
	if (display == EGL_NO_DISPLAY)
		return;
	if (surface != EGL_NO_SURFACE)
		eglDestroySurface(display, surface);
	if (context != EGL_NO_CONTEXT)
		eglDestroyContext(display, context);
	if (owns_display)
		eglTerminate(display);
	display = EGL_NO_DISPLAY;
	context = EGL_NO_CONTEXT;
	surface = EGL_NO_SURFACE;
#ifdef XSYS4_USE_GBM
	if (gbm_surface) {
		destroy_gbm_surface(gbm_surface);
		gbm_surface = NULL;
	}
#endif
}

static bool try_egl_display(EGLDisplay target, bool own, const char *label,
                            EGLNativeWindowType (*make_window)(EGLint))
{
	display = target;
	owns_display = own;
	const EGLint config_attributes[] = {
		EGL_SURFACE_TYPE, make_window ? EGL_WINDOW_BIT : EGL_PBUFFER_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE
	};
	const EGLint surface_attributes[] = { EGL_WIDTH, MAX_SIZE, EGL_HEIGHT, MAX_SIZE, EGL_NONE };
	const EGLint context_attributes[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
	EGLConfig config;
	EGLint count;
	EGLenum previous_api = eglQueryAPI();
	const char *stage = "eglInitialize";
	if (display == EGL_NO_DISPLAY || !eglInitialize(display, NULL, NULL))
		goto fail;
	stage = "eglBindAPI";
	if (!eglBindAPI(EGL_OPENGL_ES_API))
		goto fail;
	stage = "eglChooseConfig";
	if (!eglChooseConfig(display, config_attributes, &config, 1, &count) || !count)
		goto fail;
	if (make_window) {
		EGLint visual;
		stage = "GBM native visual";
		if (!eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &visual))
			goto fail;
		stage = "GBM surface";
		EGLNativeWindowType window = make_window(visual);
		if (!window)
			goto fail;
		stage = "eglCreateWindowSurface";
		surface = eglCreateWindowSurface(display, config, window, NULL);
	} else {
		stage = "eglCreatePbufferSurface";
		surface = eglCreatePbufferSurface(display, config, surface_attributes);
	}
	if (surface == EGL_NO_SURFACE)
		goto fail;
	stage = "eglCreateContext";
	context = eglCreateContext(display, config, EGL_NO_CONTEXT, context_attributes);
	if (context == EGL_NO_CONTEXT)
		goto fail;
	eglBindAPI(previous_api);
	if (frontend_log)
		frontend_log(RETRO_LOG_INFO, "System 4: EGL initialized via %s.\n", label);
	return true;
fail:
	if (frontend_log)
		frontend_log(RETRO_LOG_WARN, "System 4: %s %s failed (EGL 0x%04x).\n",
		             label, stage, eglGetError());
	eglBindAPI(previous_api);
	destroy_graphics();
	return false;
}

#ifdef XSYS4_USE_GBM
static struct gbm_surface *(*create_gbm_surface)(struct gbm_device *, uint32_t, uint32_t, uint32_t, uint32_t);

static EGLNativeWindowType create_gbm_window(EGLint visual)
{
	const uint32_t rendering = 1u << 2;
	const uint32_t xrgb8888 = 0x34325258;
	gbm_surface = create_gbm_surface(gbm_device, MAX_SIZE, MAX_SIZE,
	                                visual ? (uint32_t)visual : xrgb8888, rendering);
	return (EGLNativeWindowType)gbm_surface;
}

static void release_gbm(void)
{
	if (gbm_device)
		destroy_gbm_device(gbm_device);
	if (gbm_fd >= 0)
		close(gbm_fd);
	if (gbm_library)
		dlclose(gbm_library);
	gbm_device = NULL;
	gbm_fd = -1;
	gbm_library = NULL;
}

static bool try_gbm_graphics(void)
{
	gbm_library = dlopen("libgbm.so.1", RTLD_NOW | RTLD_LOCAL);
	if (!gbm_library)
		return false;
	struct gbm_device *(*create_device)(int) = dlsym(gbm_library, "gbm_create_device");
	destroy_gbm_device = dlsym(gbm_library, "gbm_device_destroy");
	create_gbm_surface = dlsym(gbm_library, "gbm_surface_create");
	destroy_gbm_surface = dlsym(gbm_library, "gbm_surface_destroy");
	if (create_device && destroy_gbm_device && create_gbm_surface && destroy_gbm_surface) {
		const char *nodes[] = { "/dev/dri/renderD128", "/dev/dri/card0", "/dev/dri/card1" };
		for (unsigned i = 0; i < sizeof(nodes) / sizeof(*nodes); i++) {
			gbm_fd = open(nodes[i], O_RDWR | O_CLOEXEC);
			if (gbm_fd < 0)
				continue;
			gbm_device = create_device(gbm_fd);
			if (gbm_device) {
				PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform =
					(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
				EGLDisplay gbm = get_platform ? get_platform(0x31D7, gbm_device, NULL) : EGL_NO_DISPLAY;
				if (gbm == EGL_NO_DISPLAY)
					gbm = eglGetDisplay((EGLNativeDisplayType)gbm_device);
				if (try_egl_display(gbm, true, nodes[i], NULL) ||
				    try_egl_display(gbm, true, nodes[i], create_gbm_window))
					return true;
				destroy_gbm_device(gbm_device);
				gbm_device = NULL;
			}
			close(gbm_fd);
			gbm_fd = -1;
		}
	}
	release_gbm();
	return false;
}
#endif

static bool create_graphics(void)
{
	EGLDisplay current = eglGetCurrentDisplay();
	if (current != EGL_NO_DISPLAY && try_egl_display(current, false, "frontend EGL display", NULL))
		return true;
#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31dd
#endif
#ifndef __ANDROID__
	PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform =
		(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	if (get_platform) {
		EGLDisplay offscreen = get_platform(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
		if (offscreen != current && try_egl_display(offscreen, true, "surfaceless EGL", NULL))
			return true;
	}
#endif
	EGLDisplay default_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (default_display != current && try_egl_display(default_display, false, "default EGL display", NULL))
		return true;
#ifdef XSYS4_USE_GBM
	return try_gbm_graphics();
#else
	return false;
#endif
}

static bool bind_graphics(struct graphics_binding previous)
{
#ifdef XSYS4_USE_GLX
	if (previous.xcontext && !glXMakeContextCurrent(previous.xdisplay, 0, 0, NULL))
		return false;
#else
	(void)previous;
#endif
	return eglBindAPI(EGL_OPENGL_ES_API) && eglMakeCurrent(display, surface, surface, context);
}
#endif

static bool graphics_ready;
#ifdef XSYS4_RGB30_HW
static struct retro_hw_render_callback hardware;
static bool hardware_video, hardware_ready, hardware_used, hardware_lost;
static bool hardware_has_frame;

static void hardware_context_reset(void)
{
	hardware_lost |= hardware_used;
	hardware_ready = true;
}

static void hardware_context_destroy(void)
{
	hardware_ready = false;
	hardware_has_frame = false;
}

bool xsys4_hardware_video(void)
{
	return hardware_video;
}

bool xsys4_hardware_cursor(int *x, int *y)
{
	xsys4_mouse_get(x, y);
	return cursor;
}

void xsys4_hardware_frame(unsigned width, unsigned height)
{
	frame_width = width;
	frame_height = height;
	hardware_has_frame = video_changed = true;
}
#endif

void xsys4_yield(void)
{
	if (!in_engine)
		return;
#ifdef _WIN32
	SwitchToFiber(frontend);
#else
	swapcontext(&engine, &frontend);
#endif
}

void xsys4_vm_step(void)
{
	if (++instructions == 65536) {
		instructions = 0;
		if (SDL_GetTicks64() >= deadline)
			xsys4_yield();
	}
}

void __real_SDL_Delay(Uint32 milliseconds);
void __wrap_SDL_Delay(Uint32 milliseconds)
{
	if (!in_engine) {
		__real_SDL_Delay(milliseconds);
		return;
	}
	uint64_t wake = SDL_GetTicks64() + milliseconds;
	do {
		xsys4_yield();
	} while (SDL_GetTicks64() < wake);
}

_Noreturn void __wrap_exit(int code)
{
	if (frontend_log)
		frontend_log(code ? RETRO_LOG_ERROR : RETRO_LOG_INFO, "System 4 VM stopped (%d).\n", code);
	running = false;
	atomic_store(&audio_game_running, false);
#ifdef _WIN32
	SwitchToFiber(frontend);
#else
	setcontext(&frontend);
#endif
	abort();
}

static void collect_capture(void)
{
	if (!captures_pending)
		return;

	unsigned slot = capture_read;
	GLenum result = glClientWaitSync(captures[slot].ready, 0, 0);
	if (result == GL_TIMEOUT_EXPIRED)
		return;
	glDeleteSync(captures[slot].ready);
	captures[slot].ready = NULL;
	capture_read = (capture_read + 1) % 2;
	captures_pending--;
	if (result == GL_WAIT_FAILED)
		return;

	unsigned width = captures[slot].width, height = captures[slot].height;
	glBindBuffer(GL_PIXEL_PACK_BUFFER, captures[slot].buffer);
	const uint32_t *data = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0,
	                                      width * height * sizeof(*data), GL_MAP_READ_BIT);
	if (data) {
		for (unsigned y = 0; y < height; y++) {
			const uint32_t *source = data + (height - 1 - y) * width;
			for (unsigned x = 0; x < width; x++) {
				uint32_t rgba = source[x];
				pixels[y * width + x] = (rgba & 0xff00) | ((rgba & 255) << 16) | ((rgba >> 16) & 255);
			}
		}
		glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
		frame_width = width;
		frame_height = height;
		video_changed = true;
	}
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

void xsys4_capture(unsigned width, unsigned height)
{
	if (!width || !height || width > MAX_SIZE || height > MAX_SIZE || captures_pending == 2)
		return;

	unsigned slot = capture_write;
	if (!captures[slot].buffer)
		glGenBuffers(1, &captures[slot].buffer);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, captures[slot].buffer);
	if (captures[slot].width != width || captures[slot].height != height) {
		glBufferData(GL_PIXEL_PACK_BUFFER, width * height * sizeof(*pixels), NULL, GL_STREAM_READ);
		captures[slot].width = width;
		captures[slot].height = height;
	}
	glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	captures[slot].ready = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	if (captures[slot].ready) {
		captures_pending++;
		capture_write = (capture_write + 1) % 2;
		glFlush();
	}
}

bool xsys4_reset_requested(void)
{
	bool pending = reset_pending;
	reset_pending = false;
	return pending;
}

const char *xsys4_system_resource(const char *name, char *path, unsigned capacity)
{
	if (!system_directory || !*system_directory)
		return NULL;
	if (!strncmp(name, "fonts/", 6) &&
	    snprintf(path, capacity, "%s/alice/%s", system_directory, name) < (int)capacity &&
	    file_exists(path))
		return path;
	if (snprintf(path, capacity, "%s/xsystem4/%s", system_directory, name) >= (int)capacity)
		return NULL;
	return path;
}

void xsys4_report_error(const char *message)
{
	if (frontend_log)
		frontend_log(RETRO_LOG_ERROR, "%s", message);
	struct retro_message notification = { message, fps * 5 };
	environment(RETRO_ENVIRONMENT_SET_MESSAGE, &notification);
}

static void run_game(void)
{
	char *argv[] = { "xsystem4", "--save-folder", save_path, game_path, NULL };
	optind = 0;
	__wrap_exit(xsys4_run_game(4, argv));
}

#ifdef _WIN32
static VOID WINAPI run_game_fiber(void *unused)
{
	(void)unused;
	run_game();
}
#endif

static bool create_engine_context(void)
{
#ifdef _WIN32
	owns_frontend_fiber = !IsThreadAFiber();
	frontend = owns_frontend_fiber ? ConvertThreadToFiber(NULL) : GetCurrentFiber();
	if (!frontend)
		return false;
	engine = CreateFiber(2 * 1024 * 1024, run_game_fiber, NULL);
	return engine != NULL;
#else
	if (getcontext(&engine) == -1)
		return false;
	engine.uc_stack.ss_sp = stack.bytes;
	engine.uc_stack.ss_size = sizeof(stack.bytes);
	engine.uc_link = &frontend;
	makecontext(&engine, run_game, 0);
	return true;
#endif
}

static void submit_video(void)
{
#ifdef XSYS4_RGB30_HW
	if (hardware_video) {
		if (!hardware_ready || hardware_lost || !hardware_has_frame ||
		    frame_width > MAX_SIZE || frame_height > MAX_SIZE)
			return;
		if (can_duplicate && !video_changed && cursor == previous_cursor &&
		    (!cursor || (mouse_x == previous_mouse_x && mouse_y == previous_mouse_y))) {
			video(NULL, frame_width, frame_height, 0);
			return;
		}
		video_changed = false;
		previous_cursor = cursor;
		previous_mouse_x = mouse_x;
		previous_mouse_y = mouse_y;
		gfx_present_hardware((GLuint)hardware.get_current_framebuffer());
		video(RETRO_HW_FRAME_BUFFER_VALID, frame_width, frame_height, 0);
		return;
	}
#endif
	if (can_duplicate && !video_changed && cursor == previous_cursor &&
	    (!cursor || (mouse_x == previous_mouse_x && mouse_y == previous_mouse_y))) {
		video(NULL, frame_width, frame_height, frame_width * sizeof(*pixels));
		return;
	}
	video_changed = false;
	previous_cursor = cursor;
	previous_mouse_x = mouse_x;
	previous_mouse_y = mouse_y;
	unsigned offsets[64];
	uint32_t original[64];
	unsigned count = 0;
	if (cursor) {
		for (unsigned dy = 0; dy < 12; dy++) {
			for (unsigned dx = 0; dx <= dy / 2; dx++) {
				unsigned x = mouse_x + dx, y = mouse_y + dy;
				if (x >= frame_width || y >= frame_height)
					continue;
				unsigned index = y * frame_width + x;
				offsets[count] = index;
				original[count++] = pixels[index];
				pixels[index] = (!dx || dx == dy / 2 || dy == 11) ? 0 : 0xffffff;
			}
		}
	}
	video(pixels, frame_width, frame_height, frame_width * sizeof(*pixels));
	for (unsigned i = 0; i < count; i++)
		pixels[offsets[i]] = original[i];
}

void xsys4_mouse_get(int *x, int *y) { *x = mouse_x; *y = mouse_y; }
void xsys4_mouse_set(int x, int y) { mouse_x = x; mouse_y = y; }
void xsys4_mouse_show(bool show) { cursor = show; }

static bool pressed(unsigned device, unsigned id)
{
	return input(0, device, 0, id) != 0;
}

static int bounded(int value, int maximum)
{
	return value < 0 ? 0 : value > maximum ? maximum : value;
}

extern bool key_state[];
static void update_input(void)
{
	static const struct { unsigned retro; enum sact_keycode engine; } keys[] = {
		{ RETROK_UP, VK_UP }, { RETROK_DOWN, VK_DOWN },
		{ RETROK_LEFT, VK_LEFT }, { RETROK_RIGHT, VK_RIGHT },
		{ RETROK_KP8, VK_NUMPAD8 }, { RETROK_KP2, VK_NUMPAD2 },
		{ RETROK_KP4, VK_NUMPAD4 }, { RETROK_KP6, VK_NUMPAD6 },
		{ RETROK_RETURN, VK_RETURN }, { RETROK_ESCAPE, VK_ESCAPE },
		{ RETROK_SPACE, VK_SPACE }, { RETROK_x, VK_X }, { RETROK_z, VK_Z },
	};
	poll_input();
	int dx = input(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X);
	int dy = input(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y);
	dx += input(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_X) / 4096;
	dy += input(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, RETRO_DEVICE_ID_ANALOG_Y) / 4096;
	bool up = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_UP);
	bool down = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_DOWN);
	bool left = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_LEFT);
	bool right = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_RIGHT);
	// Rance VI already uses directions to drive its menus and maze.
	if (!config.ain_filename || strcasecmp(config.ain_filename, "Rance6.ain")) {
		dx += 5 * (DEFAULT_FPS / fps) * (right - left);
		dy += 5 * (DEFAULT_FPS / fps) * (down - up);
	}
	mouse_x = bounded(mouse_x + dx, frame_width - 1);
	mouse_y = bounded(mouse_y + dy, frame_height - 1);
	for (unsigned i = 0; i < sizeof(keys) / sizeof(*keys); i++)
		key_state[keys[i].engine] = pressed(RETRO_DEVICE_KEYBOARD, keys[i].retro);
	key_state[VK_UP] |= up;
	key_state[VK_DOWN] |= down;
	key_state[VK_LEFT] |= left;
	key_state[VK_RIGHT] |= right;
	bool confirm = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_A);
	bool cancel = pressed(RETRO_DEVICE_JOYPAD, RETRO_DEVICE_ID_JOYPAD_B);
	key_state[VK_LBUTTON] = pressed(RETRO_DEVICE_MOUSE, RETRO_DEVICE_ID_MOUSE_LEFT) || confirm || key_state[VK_X];
	key_state[VK_RBUTTON] = pressed(RETRO_DEVICE_MOUSE, RETRO_DEVICE_ID_MOUSE_RIGHT) || cancel || key_state[VK_Z];
	key_state[VK_SHIFT] = pressed(RETRO_DEVICE_KEYBOARD, RETROK_LSHIFT) || pressed(RETRO_DEVICE_KEYBOARD, RETROK_RSHIFT);
#ifdef __ANDROID__
	if (pressed(RETRO_DEVICE_POINTER, RETRO_DEVICE_ID_POINTER_PRESSED)) {
		int x = input(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_X);
		int y = input(0, RETRO_DEVICE_POINTER, 0, RETRO_DEVICE_ID_POINTER_Y);
		mouse_x = bounded((x + 32767) * (int)frame_width / 65534, frame_width - 1);
		mouse_y = bounded((y + 32767) * (int)frame_height / 65534, frame_height - 1);
		key_state[VK_LBUTTON] = true;
	}
#endif
	key_state[VK_MBUTTON] = pressed(RETRO_DEVICE_MOUSE, RETRO_DEVICE_ID_MOUSE_MIDDLE);
	key_state[VK_RETURN] |= confirm || key_state[VK_X];
	key_state[VK_ESCAPE] |= cancel || key_state[VK_Z];
}

static void record_buffer_status(bool active, unsigned occupancy, bool low)
{
	buffer_active = active;
	buffer_occupancy = occupancy;
	underrun_likely = low;
}

static void record_audio_profile(const int16_t *pcm, unsigned frames)
{
	for (unsigned i = 0; i < frames * 2; i += 2) {
		if (pcm[i] || pcm[i + 1])
			consecutive_silent_samples = 0;
		else if (consecutive_silent_samples < UINT32_MAX)
			consecutive_silent_samples++;
		if (consecutive_silent_samples > timing.longest_silence)
			timing.longest_silence = consecutive_silent_samples;
	}
	if (buffer_active) {
		if (!timing.buffer_observations || buffer_occupancy < timing.minimum_occupancy)
			timing.minimum_occupancy = buffer_occupancy;
		timing.buffer_observations++;
		timing.low_buffer_frames += underrun_likely;
	}
}

static void mix_pcm(int16_t *pcm, unsigned frames, bool play)
{
	float mix[SAMPLE_RATE / LOW_FPS * 2] = {0};
	if (play)
		xsys4_mix(mix, frames);
	for (unsigned i = 0; i < frames * 2; i++) {
		float x = mix[i];
		pcm[i] = x >= 1 ? 32767 : x <= -1 ? -32768 : (int16_t)(x * 32767);
	}
}

static void threaded_audio_callback(void)
{
	retro_audio_sample_batch_t output = atomic_load(&audio);
	if (!output || !atomic_load(&audio_enabled))
		return;

	enum { FRAMES = 512 };
	int16_t pcm[FRAMES * 2];
	mix_pcm(pcm, FRAMES, atomic_load(&audio_game_running));
	atomic_fetch_add(&threaded_requests, 1);
	for (unsigned i = 0; i < FRAMES * 2; i++) {
		if (pcm[i]) {
			atomic_fetch_add(&threaded_signal_blocks, 1);
			break;
		}
	}
	output(pcm, FRAMES);
}

static void threaded_audio_set_state(bool enabled)
{
	atomic_store(&audio_enabled, enabled);
}

void retro_run(void)
{
	if (!game_path)
		return;
	if (request_audio_latency) {
		const unsigned latency_ms = 128;
		environment(RETRO_ENVIRONMENT_SET_MINIMUM_AUDIO_LATENCY, (void *)&latency_ms);
		request_audio_latency = false;
	}

	uint64_t begin = profile_enabled ? SDL_GetPerformanceCounter() : 0;
	if (running) {
		update_input();
#ifdef XSYS4_RGB30_HW
		if (hardware_video) {
			if (hardware_lost) {
				xsys4_report_error("System 4: graphics context lost. Reopen the content.");
				running = false;
				atomic_store(&audio_game_running, false);
			} else if (hardware_ready) {
				hardware_used = true;
				deadline = SDL_GetTicks64() + 8;
				in_engine = true;
				swapcontext(&frontend, &engine);
				in_engine = false;
			}
		} else
#endif
		{
			if (!graphics_ready)
				graphics_ready = create_graphics();
			struct graphics_binding previous = current_binding();
			if (graphics_ready && bind_graphics(previous)) {
				collect_capture();
				deadline = SDL_GetTicks64() + 8;
				in_engine = true;
	#ifdef _WIN32
				SwitchToFiber(engine);
	#else
				swapcontext(&frontend, &engine);
	#endif
				in_engine = false;
				restore_binding(previous);
			} else {
				if (graphics_ready)
					restore_binding(previous);
				xsys4_report_error("System 4 could not start its offscreen graphics context.");
				running = false;
				atomic_store(&audio_game_running, false);
			}
		}
	}
	if (submitted_width != frame_width || submitted_height != frame_height) {
		struct retro_game_geometry geometry = { frame_width, frame_height, MAX_SIZE, MAX_SIZE, 0 };
		environment(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
		submitted_width = frame_width;
		submitted_height = frame_height;
	}

	uint64_t mixed_start = profile_enabled ? SDL_GetPerformanceCounter() : 0;
	unsigned frames = SAMPLE_RATE / fps;
	size_t written = frames;
	int16_t pcm[SAMPLE_RATE / LOW_FPS * 2];
	if (!threaded_audio) {
		mix_pcm(pcm, frames, running);
		retro_audio_sample_batch_t output = atomic_load(&audio);
		written = output ? output(pcm, frames) : 0;
	}
	uint64_t video_start = profile_enabled ? SDL_GetPerformanceCounter() : 0;
	submit_video();
	if (profile_enabled) {
		if (!threaded_audio)
			record_audio_profile(pcm, frames);
		double tick_ms = 1000.0 / SDL_GetPerformanceFrequency();
		double video_ms = (SDL_GetPerformanceCounter() - video_start) * tick_ms;
		double engine_ms = (mixed_start - begin) * tick_ms;
		double mix_ms = (video_start - mixed_start) * tick_ms;
		double total = engine_ms + mix_ms + video_ms;
		timing.over_budget += total > 1000.0 / fps;
		timing.short_audio_writes += written < frames;
		timing.engine_ms += engine_ms;
		timing.mix_ms += mix_ms;
		timing.video_ms += video_ms;
		if (total > timing.peak_ms)
			timing.peak_ms = total;
		if (++timing.frames == fps * 3) {
			frontend_log(RETRO_LOG_INFO, "System 4 timing: %u/%u late, engine %.2f ms, audio %.2f ms, video %.2f ms, peak %.2f ms, %u short audio writes.\n",
			             timing.over_budget, timing.frames, timing.engine_ms / timing.frames,
			             timing.mix_ms / timing.frames, timing.video_ms / timing.frames,
			             timing.peak_ms, timing.short_audio_writes);
			if (!threaded_audio)
				frontend_log(RETRO_LOG_INFO, "System 4 audio: longest consecutive zero PCM %.1f ms, buffer observations %u, low %u, minimum %u%%.\n",
			             1000.0 * timing.longest_silence / SAMPLE_RATE, timing.buffer_observations,
			             timing.low_buffer_frames, timing.minimum_occupancy);
			memset(&timing, 0, sizeof(timing));
		}
	}
}

bool retro_load_game(const struct retro_game_info *game)
{
	const char *save = NULL;
	enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
	if (started || !game || !game->path ||
	    !environment(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format) ||
	    !environment(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &save) || !save || !*save)
		return false;

	char *absolute = realpath_utf8(game->path);
	if (!absolute)
		return false;
	const char *extension = file_extension(absolute);
	if (!extension || !file_exists(absolute) ||
	    (strcasecmp(extension, "sy4") && strcasecmp(extension, "ain") && strcasecmp(extension, "ini"))) {
		free(absolute);
		return false;
	}
	const char *filename = strrchr(absolute, '/');
	const char *directory = filename;
	while (directory > absolute && directory[-1] != '/')
		directory--;
	if (snprintf(save_path, sizeof(save_path), "%s/xsystem4/%.*s", save,
	             (int)(filename - directory), directory) >= (int)sizeof(save_path)) {
		free(absolute);
		return false;
	}
	game_path = absolute;
	struct retro_variable rate = { "xsystem4_audio_test_frame_rate", NULL };
	fps = environment(RETRO_ENVIRONMENT_GET_VARIABLE, &rate) && rate.value &&
	      !strcmp(rate.value, "60") ? DEFAULT_FPS : LOW_FPS;
	struct retro_variable profile = { "xsystem4_timing_log", NULL };
	profile_enabled = frontend_log && environment(RETRO_ENVIRONMENT_GET_VARIABLE, &profile) &&
	                  profile.value && !strcmp(profile.value, "enabled");
	request_audio_latency = true;
	bool needs_readback = true;
#ifdef XSYS4_RGB30_HW
	struct retro_variable renderer = { "xsystem4_rgb30_renderer", NULL };
	environment(RETRO_ENVIRONMENT_GET_VARIABLE, &renderer);
	if (!renderer.value || strcmp(renderer.value, "CPU readback")) {
		hardware = (struct retro_hw_render_callback) {
			.context_type = RETRO_HW_CONTEXT_OPENGLES3,
			.context_reset = hardware_context_reset,
			.bottom_left_origin = true,
			.cache_context = true,
			.context_destroy = hardware_context_destroy
		};
		hardware_video = environment(RETRO_ENVIRONMENT_SET_HW_RENDER, &hardware) &&
		                 hardware.get_current_framebuffer;
		if (hardware_video)
			environment(RETRO_ENVIRONMENT_SET_HW_SHARED_CONTEXT, NULL);
	}
	needs_readback = !hardware_video;
	if (frontend_log)
		frontend_log(RETRO_LOG_INFO, "System 4: video output is %s.\n",
		             hardware_video ? "Libretro GPU framebuffer" : "CPU readback");
#endif
	if (needs_readback)
		pixels = calloc(MAX_SIZE * MAX_SIZE, sizeof(*pixels));
	if ((needs_readback && !pixels) || !create_engine_context()) {
		retro_unload_game();
		return false;
	}

	if (profile_enabled) {
		struct retro_audio_buffer_status_callback status = { record_buffer_status };
		buffer_status_registered = environment(RETRO_ENVIRONMENT_SET_AUDIO_BUFFER_STATUS_CALLBACK, &status);
	}
	struct retro_variable scheduling = { "xsystem4_audio_scheduling", NULL };
	environment(RETRO_ENVIRONMENT_GET_VARIABLE, &scheduling);
	if (!scheduling.value || strcmp(scheduling.value, "Frame synchronized")) {
		struct retro_audio_callback callback = { threaded_audio_callback, threaded_audio_set_state };
		threaded_audio = environment(RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK, &callback);
	}
	if (frontend_log)
		frontend_log(RETRO_LOG_INFO, "System 4: audio scheduling is %s.\n",
		             threaded_audio ? "threaded" : "frame synchronized");
	if (threaded_audio)
		request_audio_latency = false;
	started = running = true;
	atomic_store(&audio_game_running, true);
	return true;
}

void retro_unload_game(void)
{
	atomic_store(&audio_game_running, false);
	atomic_store(&audio_enabled, false);
	if (threaded_audio) {
		if (frontend_log)
			frontend_log(RETRO_LOG_INFO, "System 4 threaded audio: %u requests, %u blocks with signal.\n",
			             atomic_load(&threaded_requests), atomic_load(&threaded_signal_blocks));
		struct retro_audio_callback callback = {0};
		environment(RETRO_ENVIRONMENT_SET_AUDIO_CALLBACK, &callback);
		threaded_audio = false;
	}
	if (buffer_status_registered) {
		environment(RETRO_ENVIRONMENT_SET_AUDIO_BUFFER_STATUS_CALLBACK, NULL);
		buffer_status_registered = false;
	}
	running = false;
	destroy_graphics();
#ifdef XSYS4_USE_GBM
	release_gbm();
#endif
	graphics_ready = false;
#ifdef _WIN32
	if (engine)
		DeleteFiber(engine);
	if (frontend && owns_frontend_fiber)
		ConvertFiberToThread();
	engine = frontend = NULL;
#endif
	free(game_path);
	free(pixels);
	game_path = NULL;
	pixels = NULL;
}

void retro_init(void)
{
	environment(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &system_directory);
	environment(RETRO_ENVIRONMENT_GET_CAN_DUPE, &can_duplicate);
	struct retro_log_callback logging;
	if (environment(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging))
		frontend_log = logging.log;
}
void retro_deinit(void) { retro_unload_game(); }
unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_set_environment(retro_environment_t callback)
{
	static const struct retro_variable variables[] = {
		{ "xsystem4_audio_test_frame_rate", "Frame rate (reload content); 30|60" },
		{ "xsystem4_audio_scheduling", "Audio scheduling (reload content); Threaded|Frame synchronized" },
#ifdef XSYS4_RGB30_HW
		{ "xsystem4_rgb30_renderer", "Video output (reload content); GPU|CPU readback" },
#endif
		{ "xsystem4_timing_log", "Timing log (reload content); disabled|enabled" },
		{ NULL, NULL }
	};
	environment = callback;
	environment(RETRO_ENVIRONMENT_SET_VARIABLES, (void *)variables);
}
void retro_set_video_refresh(retro_video_refresh_t callback) { video = callback; }
void retro_set_audio_sample(retro_audio_sample_t callback) { (void)callback; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t callback) { atomic_store(&audio, callback); }
void retro_set_input_poll(retro_input_poll_t callback) { poll_input = callback; }
void retro_set_input_state(retro_input_state_t callback) { input = callback; }
void retro_set_controller_port_device(unsigned port, unsigned device) { (void)port; (void)device; }
void retro_get_system_info(struct retro_system_info *info)
{
	*info = (struct retro_system_info) { "System 4 Libretro", "1.0", "sy4|ain|ini", true, false };
}
void retro_get_system_av_info(struct retro_system_av_info *info)
{
	*info = (struct retro_system_av_info) {
		.geometry = { 640, 480, MAX_SIZE, MAX_SIZE, 0 },
		.timing = { fps, SAMPLE_RATE }
	};
}
void retro_reset(void) { reset_pending = running; }
unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *data, size_t size) { (void)data; (void)size; return false; }
bool retro_unserialize(const void *data, size_t size) { (void)data; (void)size; return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) { (void)index; (void)enabled; (void)code; }
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t count)
{ (void)type; (void)info; (void)count; return false; }
void *retro_get_memory_data(unsigned id) { (void)id; return NULL; }
size_t retro_get_memory_size(unsigned id) { (void)id; return 0; }
