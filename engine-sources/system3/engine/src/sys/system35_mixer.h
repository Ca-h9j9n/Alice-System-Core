// SDL_mixer adapter following xsystem35-sdl2/src/midi.sdlmixer.c and
// mixer.sdl2mixer.c (Copyright 2019, 2026 kichikuou, GPL-2.0-or-later).
// SDL_mixer owns the device. Other System3 audio is added in post-mix.
#pragma once
#include <vector>
#include <utility>
#include "sdl_compat.h"

class System35Mixer {
#if SYSTEM3_SDL_VERSION == 2
	void* lib = nullptr;
	void* music = nullptr;
	std::vector<Uint8> bytes;
	int (*open_audio)(int, Uint16, int, int, const char*, int) = nullptr;
	void (*close_audio)() = nullptr;
	void (*post)(void (*)(void*, Uint8*, int), void*) = nullptr;
	void* (*load)(SDL_RWops*, int, int) = nullptr;
	int (*play_music)(void*, int) = nullptr;
	int (*halt)() = nullptr;
	void (*free_music)(void*) = nullptr;
	int (*is_playing)() = nullptr;
	bool opened = false;
	template<class T> bool bind(T& fn, const char* name) {
		fn = reinterpret_cast<T>(SDL_LoadFunction(lib, name));
		return fn != nullptr;
	}
#endif
public:
	bool open(int rate, void (*callback)(void*, Uint8*, int)) {
#if SYSTEM3_SDL_VERSION == 2
		const char* custom = SDL_getenv("SYSTEM3KAI_SDL_MIXER");
		for (const char* name : {custom, "libSDL2_mixer-2.0.so.0", "libSDL2_mixer.so", "SDL2_mixer.dll", "libSDL2_mixer.dylib"}) {
			if (lib || (name && *name && (lib = SDL_LoadObject(name)))) break;
		}
		if (!lib) return false;
		if (!bind(open_audio,"Mix_OpenAudioDevice") || !bind(close_audio,"Mix_CloseAudio") ||
		    !bind(post,"Mix_SetPostMix") || !bind(load,"Mix_LoadMUSType_RW") ||
		    !bind(play_music,"Mix_PlayMusic") || !bind(halt,"Mix_HaltMusic") ||
		    !bind(free_music,"Mix_FreeMusic") || !bind(is_playing,"Mix_PlayingMusic") ||
		    open_audio(rate, AUDIO_S16SYS, 2, 4096, nullptr, 0) < 0) {
			SDL_UnloadObject(lib); lib = nullptr; return false;
		}
		opened = true;
		post(callback, nullptr);
		return true;
#else
		(void)rate; (void)callback; return false;
#endif
	}
	bool active() const {
#if SYSTEM3_SDL_VERSION == 2
		return opened;
#else
		return false;
#endif
	}
	bool play(std::vector<Uint8> data, int loops) {
#if SYSTEM3_SDL_VERSION == 2
		if (!opened || data.empty() || data.size() > 0x7fffffff) return false;
		stop();
		bytes = std::move(data);
		auto rw = SDL_RWFromConstMem(bytes.data(), static_cast<int>(bytes.size()));
		if (!rw) { bytes.clear(); return false; }
		music = load(rw, 4 /* MUS_MID */, 1);
		if (!music || play_music(music, loops > 0 ? loops - 1 : -1) < 0) {
			stop(); return false;
		}
		return true;
#else
		(void)data; (void)loops; return false;
#endif
	}
	bool has_music() const {
#if SYSTEM3_SDL_VERSION == 2
		return music != nullptr;
#else
		return false;
#endif
	}
	bool playing() const {
#if SYSTEM3_SDL_VERSION == 2
		return music && is_playing();
#else
		return false;
#endif
	}
	void stop() {
#if SYSTEM3_SDL_VERSION == 2
		if (music) { halt(); free_music(music); music = nullptr; }
		bytes.clear();
#endif
	}
	void close() {
#if SYSTEM3_SDL_VERSION == 2
		if (opened) { stop(); post(nullptr, nullptr); close_audio(); opened = false; }
		// Keep the module loaded while its MIDI backend may retain global types.
#endif
	}
};
