// Optional System 3.5 MIDI archives and FluidSynth playback.
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "sdl_compat.h"
#include "fileio.h"

inline std::vector<uint8_t> read_ald_entry(size_t index, char type)
{
	auto upper = [](std::string s) {
		for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		return s;
	};
	std::filesystem::path archive;
	std::error_code ec;
	auto scan = [&](const std::filesystem::path& dir) {
		std::vector<std::filesystem::path> candidates;
		for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
			auto name = upper(it->path().filename().u8string());
			if (it->is_regular_file(ec) && name.size() >= 6 &&
			    name.compare(name.size() - 6, 6, std::string(1, type) + "A.ALD") == 0)
				candidates.push_back(it->path());
		}
		std::sort(candidates.begin(), candidates.end());
		if (!candidates.empty()) archive = candidates.front();
	};
	scan(std::filesystem::u8path(FILEIO::get_gamedir()));
	if (archive.empty()) return {};
	// Read only the tables and the requested entry. A WAV volume can be large.
	auto read_at = [](const std::filesystem::path& path, size_t pos, size_t count) {
		std::ifstream f(path, std::ios::binary | std::ios::ate);
		if (!f) return std::vector<uint8_t>{};
		auto length = f.tellg();
		if (length < 0 || pos > static_cast<size_t>(length) ||
		    count > static_cast<size_t>(length) - pos) return std::vector<uint8_t>{};
		std::vector<uint8_t> bytes(count);
		f.seekg(static_cast<std::streamoff>(pos));
		if (!f.read(reinterpret_cast<char*>(bytes.data()), count)) return std::vector<uint8_t>{};
		return bytes;
	};
	auto u = [](const std::vector<uint8_t>& b, size_t p, int n) -> size_t {
		if (p > b.size() || static_cast<size_t>(n) > b.size() - p) return 0;
		size_t v = 0;
		for (int k = 0; k < n; ++k) v |= size_t(b[p+k]) << (8*k);
		return v;
	};
	auto hdr = read_at(archive, 0, 6);
	size_t links = u(hdr, 0, 3) * 256, end = u(hdr, 3, 3) * 256;
	if (links < 256 || end <= links || index >= (end-links)/3) return {};
	auto link = read_at(archive, links + index*3, 3);
	if (link.size() != 3) return {};
	unsigned volume = link[0];
	size_t offset_index = u(link, 1, 2);
	if (!volume || volume > 26 || offset_index >= links/3) return {};
	if (volume != 1) {
		std::string name = archive.filename().u8string();
		name[name.size()-5] = static_cast<char>('A' + volume - 1);
		archive = archive.parent_path() / std::filesystem::u8path(name);
		if (!std::filesystem::exists(archive, ec)) {
			name[name.size()-5] = static_cast<char>('a' + volume - 1);
			archive = archive.parent_path() / std::filesystem::u8path(name);
		}
	}
	auto offset_bytes = read_at(archive, offset_index*3, 3);
	size_t offset = u(offset_bytes, 0, 3) * 256;
	if (!offset) return {};
	auto entry_header = read_at(archive, offset, 8);
	size_t header = u(entry_header, 0, 4), size = u(entry_header, 4, 4);
	if (header < 8 || header > 65536 || !size) return {};
	return read_at(archive, offset + header, size);
}

inline std::vector<uint8_t> read_ald_midi(int page) {
	if (page <= 0) return {};
	auto data = read_ald_entry(static_cast<size_t>(page - 1), 'M');
	if (data.size() < 14 || !std::equal(data.begin(), data.begin()+4, "MThd")) return {};
	return data;
}

inline std::vector<uint8_t> read_rance4_wave_bgm(int page) {
	if (page < 1 || page > 42) return {};
	auto data = read_ald_entry(999 + page, 'W');
	if (data.size() < 4 || !std::equal(data.begin(), data.begin()+4, "OggS")) return {};
	return data;
}

class AldMidi {
	// FluidSynth is optional at runtime. SDL loads it without build-time headers.
	// GObject retains registered types across songs. Keep their module loaded
	// until process exit, even after the last player has been destroyed.
	inline static decltype(SDL_LoadObject("")) lib = nullptr;
	void *settings = nullptr, *synth = nullptr, *player = nullptr;
	std::vector<uint8_t> data;
	int previous_tick = 0;
	bool looped = false;
	using Fn = void*;
	Fn (*new_settings)() = nullptr;
	int (*setnum)(Fn,const char*,double) = nullptr;
	int (*setstr)(Fn,const char*,const char*) = nullptr;
	Fn (*new_synth)(Fn) = nullptr;
	int (*sfload)(Fn,const char*,int) = nullptr;
	Fn (*new_player)(Fn) = nullptr;
	int (*add_mem)(Fn,const void*,size_t) = nullptr;
	int (*set_loop)(Fn,int) = nullptr;
	int (*play)(Fn) = nullptr;
	int (*stop)(Fn) = nullptr;
	int (*tick)(Fn) = nullptr;
	int (*status)(Fn) = nullptr;
	int (*write)(Fn,int,void*,int,int,void*,int,int) = nullptr;
	void (*del_player)(Fn) = nullptr;
	void (*del_synth)(Fn) = nullptr;
	void (*del_settings)(Fn) = nullptr;
	template<class T> bool bind(T& target, const char* name) {
		target = reinterpret_cast<T>(SDL_LoadFunction(lib, name));
		return target != nullptr;
	}
public:
	~AldMidi() {
		if (player) { if (stop) stop(player); del_player(player); }
		if (synth) del_synth(synth);
		if (settings) del_settings(settings);
	}
	bool open(std::vector<uint8_t> midi, int rate, int loops) {
		data = std::move(midi);
		if (data.empty()) return false;
		if (!lib) for (const char* name : {"libfluidsynth.so.3", "libfluidsynth.so", "libfluidsynth.dylib", "libfluidsynth-3.dll"}) {
			lib = SDL_LoadObject(name);
			if (lib) break;
		}
		if (!lib) return false;
		if (!bind(new_settings,"new_fluid_settings") || !bind(setnum,"fluid_settings_setnum") ||
		    !bind(setstr,"fluid_settings_setstr") || !bind(new_synth,"new_fluid_synth") ||
		    !bind(sfload,"fluid_synth_sfload") || !bind(new_player,"new_fluid_player") ||
		    !bind(add_mem,"fluid_player_add_mem") || !bind(set_loop,"fluid_player_set_loop") ||
		    !bind(play,"fluid_player_play") || !bind(stop,"fluid_player_stop") ||
		    !bind(tick,"fluid_player_get_current_tick") || !bind(status,"fluid_player_get_status") ||
		    !bind(write,"fluid_synth_write_s16") || !bind(del_player,"delete_fluid_player") ||
		    !bind(del_synth,"delete_fluid_synth") || !bind(del_settings,"delete_fluid_settings")) return false;
		settings = new_settings();
		if (!settings) return false;
		setnum(settings, "synth.sample-rate", rate);
		setstr(settings, "player.timing-source", "sample");
		synth = new_synth(settings);
		if (!synth) return false;
		bool loaded = false;
		const char* custom = SDL_getenv("SYSTEM3KAI_SOUNDFONT");
		for (const char* path : {custom, "soundfont.sf2", "/usr/share/sounds/sf2/default-GM.sf2",
		                         "/usr/share/sounds/sf2/TimGM6mb.sf2", "/usr/share/soundfonts/default.sf2"}) {
			if (!path || !*path) continue;
			std::ifstream file(path, std::ios::binary);
			if (file && sfload(synth, path, 1) >= 0) { loaded = true; break; }
		}
		if (!loaded) return false;
		player = new_player(synth);
		if (!player || add_mem(player, data.data(), data.size()) != 0) return false;
		set_loop(player, loops > 0 ? loops-1 : -1);
		return play(player) == 0;
	}
	// Called only while the audio device is locked or from its callback.
	void render(int16_t* out, int frames) {
		write(synth, frames, out, 0, 2, out, 1, 2);
		int t = tick(player);
		if (t < previous_tick) looped = true;
		previous_tick = t;
		if (status(player) == 3) looped = true;
	}
	bool has_looped() const { return looped; }
};
