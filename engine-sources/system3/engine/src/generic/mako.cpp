/*
	ALICE SOFT SYSTEM 3 for Win32

	[ MAKO ]
*/

#include <memory>
#include <mutex>
#include "system35_mixer.h"
#include <string>
#include <vector>
#include <limits.h>
#include <cstdlib>

#ifdef SYSTEM3_LIBRETRO
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <map>
#endif
#include "sdl_compat.h"

#include "mako.h"
#include "mako_midi.h"
#include "music_decoder.h"
#include "bgm_mp3.h"
#include "ald_midi.h"
#include "simple_midi.h"
#include "fm/mako_ymfm.h"
#include "config.h"
#include "fileio.h"
#include "dri.h"
#include "game_id.h"

namespace {

#ifdef SYSTEM3_LIBRETRO
// Discover numbered audio files without modifying game data.
// Track numbers are preserved; missing tracks remain absent.
static std::map<int, std::string> discover_bgm_files()
{
    namespace fs = std::filesystem;

    std::map<int, std::string> tracks;
    const fs::path game_dir(FILEIO::get_gamedir());

    std::error_code ec;

    for (const auto& dir_entry :
         fs::directory_iterator(game_dir, ec)) {
        if (ec)
            break;

        if (!dir_entry.is_directory(ec))
            continue;

        std::string dirname =
            dir_entry.path().filename().string();

        std::transform(
            dirname.begin(), dirname.end(),
            dirname.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });

        if (dirname != "bgm")
            continue;

        std::error_code file_ec;

        for (const auto& file_entry :
             fs::directory_iterator(dir_entry.path(), file_ec)) {
            if (file_ec)
                break;

            if (!file_entry.is_regular_file(file_ec))
                continue;

            const fs::path path = file_entry.path();

            std::string ext = path.extension().string();

            std::transform(
                ext.begin(), ext.end(), ext.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });

            if (ext != ".mp3" &&
                ext != ".ogg" &&
                ext != ".wav")
                continue;

            std::string stem = path.stem().string();

            std::transform(
                stem.begin(), stem.end(), stem.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });

            if (stem.rfind("track", 0) != 0)
                continue;

            std::string number = stem.substr(5);

            if (number.empty() ||
                !std::all_of(
                    number.begin(), number.end(),
                    [](unsigned char c) {
                        return std::isdigit(c) != 0;
                    }))
                continue;

            int track = 0;

            for (char c : number) {
                track = track * 10 + (c - '0');

                if (track > 99)
                    break;
            }

            if (track < 1 || track > 99)
                continue;

            tracks.emplace(
                track,
                path.string());
        }
    }

    return tracks;
}
#endif


// Resolve game-specific relative paths without changing the process CWD.
static std::string resolve_game_path(const std::string& path)
{
	if (path.empty())
		return path;

	// Preserve Unix absolute paths and Windows drive/UNC paths.
	if (path[0] == '/' || path[0] == '\\' ||
	    (path.size() >= 2 && path[1] == ':'))
		return path;

	return FILEIO::get_gamedir() + "/" + path;
}


// Plays a single BGM file (MP3, OGG, or WAV, chosen by file extension),
// decoding on demand and mixing into the audio callback's output buffer.
class Music {
public:
	// loops: number of times to play; 0 means loop forever.
	Music(const std::string& path, int loops, const SDL_AudioSpec& device_spec)
		: Music(create_music_decoder(path), loops, device_spec) {}
	Music(std::unique_ptr<MusicDecoder> source, int loops, const SDL_AudioSpec& device_spec)
		: decoder(std::move(source)), loops_(loops)
	{
		if (!decoder)
			return;
		// Reject empty or undecodable files before entering the playback loop.
		if (decoder->decode(1024).frames <= 0) {
			decoder.reset();
			return;
		}
		decoder->seek_start();
		const SDL_AudioSpec& src_spec = decoder->spec();

		stream = SDL_NewAudioStream(src_spec.format, src_spec.channels, src_spec.freq,
								   device_spec.format, device_spec.channels, device_spec.freq);
		if (!stream) {
			WARNING("SDL_NewAudioStream failed: %s", SDL_GetError());
			return;
		}
		playing = true;
	}

	~Music()
	{
		if (stream)
			SDL_FreeAudioStream(stream);
	}

	bool is_open() const { return stream != nullptr; }
	bool has_looped() const { return looped; }
	bool is_playing() const { return playing; }

	// Called from the audio callback.
	void mix(Uint8* out, int len)
	{
		if (!stream || !playing)
			return;

		while (SDL_AudioStreamAvailable(stream) < len && !input_finished)
			decode();

		Uint8* tmp = SDL_stack_alloc(Uint8, len);
		int got = SDL_AudioStreamGet(stream, tmp, len);
		if (got > 0)
			SDL_MixAudioFormat(out, tmp, AUDIO_S16SYS, got, SDL_MIX_MAXVOLUME);
		SDL_stack_free(tmp);
		if (input_finished && SDL_AudioStreamAvailable(stream) <= 0)
			playing = false;
	}

private:
	// Decodes and queues one chunk, handling EOF and decoder errors.
	void decode()
	{
		constexpr int CHUNK_FRAMES = 1024;

		DecodedChunk chunk = decoder->decode(CHUNK_FRAMES);

		if (chunk.frames == 0) {
			if (loops_ && --loops_ == 0) {
				SDL_AudioStreamFlush(stream);
				input_finished = true;
			} else {
				looped = true;
				decoder->seek_start();
			}
			return;
		}
		const SDL_AudioSpec& spec = decoder->spec();
		int bytes = chunk.frames * SDL_AUDIO_BITSIZE(spec.format) / 8 * spec.channels;
		if (SDL_AudioStreamPut(stream, chunk.data, bytes) < 0) {
			WARNING("SDL_AudioStreamPut failed: %s", SDL_GetError());
			input_finished = true;
		}
	}

	std::unique_ptr<MusicDecoder> decoder;
	SDL_AudioStream* stream = nullptr;
	int loops_;  // number of times to play, 0 for infinite loop
	bool playing = false;
	bool looped = false;
	bool input_finished = false;
};

const int SAMPLE_RATE = 44100;

#ifdef _WIN32
// Per-game mapping from music numbers to CD tracks.  This is necessary to
// forcibly change the sound device with a menu command.
//
// When the game uses "Z 100+x,y" command, the xth element of the array should
// be y.  The array must be terminated with -1.
const int8_t RANCE41_tracks[] = {2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,1,-1};
const int8_t RANCE42_tracks[] = {2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,1,-1};
const int8_t DPSALL_tracks[] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,5,1,2,3,-1};
#endif

// Both SDL's callback and the SDL_mixer post-mix callback share this lock.
std::mutex audio_mutex;
System35Mixer mixer;
void audio_lock() { audio_mutex.lock(); }
void audio_unlock() { audio_mutex.unlock(); }
SDL_AudioDeviceID g_device;
SDL_AudioSpec g_device_spec;

std::unique_ptr<Music> music;
std::unique_ptr<MakoYmfm> fm;
std::unique_ptr<MAKOMidi> midi;
std::unique_ptr<AldMidi> ald_midi;
std::unique_ptr<SimpleMidi> simple_midi;
// The hint disk's text is synchronized to its MAKO sequence.  An optional
// MIDI archive can have a different duration, so retain the silent sequencer
// as the reference and restart both sources at its loop boundary.
class ToushinSequenceClock final : public MakoFM {
    uint64_t frames = 0;
    void SetReg(RegType, uint8_t, uint8_t) override {}
public:
    explicit ToushinSequenceClock(std::vector<uint8_t> data)
        : MakoFM(std::move(data), true) {}
    void advance(unsigned count) {
        frames += count;
        while (GetTime() * SAMPLE_RATE / 1000.0 <= frames)
            MainLoop();
    }
};
std::unique_ptr<ToushinSequenceClock> toushin_clock;


bool use_ald_midi(const GameId& id) {
	return id.is(GameId::RANCE2_HINT) || id.is(GameId::RANCE3_HINT) ||
	       id.is(GameId::RANCE4_OPT) || id.is(GameId::TOUSHIN_HINT);
}

// PCM (sound effect) playback.  pcm_loops is the number of remaining plays,
// or -1 for an infinite loop.
SDL_AudioStream* pcm_stream;
std::vector<uint8_t> pcm_src;
int pcm_loops;
bool pcm_input_finished;

void mix_pcm(Uint8* out, int len)
{
	while (SDL_AudioStreamAvailable(pcm_stream) < len && !pcm_input_finished) {
		if (pcm_loops == 0) {
			SDL_AudioStreamFlush(pcm_stream);
			pcm_input_finished = true;
			break;
		}
		SDL_AudioStreamPut(pcm_stream, pcm_src.data(), static_cast<int>(pcm_src.size()));
		if (pcm_loops > 0)
			pcm_loops--;
	}
	Uint8* tmp = SDL_stack_alloc(Uint8, len);
	int got = SDL_AudioStreamGet(pcm_stream, tmp, len);
	if (got > 0)
		SDL_MixAudioFormat(out, tmp, AUDIO_S16SYS, got, SDL_MIX_MAXVOLUME);
	SDL_stack_free(tmp);
}

void audio_callback(void*, Uint8* stream, int len)
{
	std::lock_guard<std::mutex> guard(audio_mutex);
	SDL_memset(stream, 0, len);
	if (toushin_clock)
		toushin_clock->advance(len / 4);
	if (fm) {
		int frames = len / 4;
		int16_t* tmp = SDL_stack_alloc(int16_t, frames * 2);
		fm->Process(tmp, frames);
		SDL_MixAudioFormat(stream, reinterpret_cast<Uint8*>(tmp), AUDIO_S16SYS, len, SDL_MIX_MAXVOLUME);
		SDL_stack_free(tmp);
	}
	if (ald_midi) {
		int frames = len / 4;
		int16_t* tmp = SDL_stack_alloc(int16_t, frames * 2);
		ald_midi->render(tmp, frames);
		SDL_MixAudioFormat(stream, reinterpret_cast<Uint8*>(tmp), AUDIO_S16SYS, frames * 4, SDL_MIX_MAXVOLUME);
		SDL_stack_free(tmp);
	}
	if (simple_midi) simple_midi->render(reinterpret_cast<int16_t*>(stream), len / 4);
	if (music)
		music->mix(stream, len);
	if (pcm_stream)
		mix_pcm(stream, len);
}

// SDL_mixer has already rendered its music into the output buffer.
void post_mix(void*, Uint8* stream, int len)
{
	std::vector<Uint8> extra(len);
	audio_callback(nullptr, extra.data(), len);
	SDL_MixAudioFormat(stream, extra.data(), AUDIO_S16SYS, len, SDL_MIX_MAXVOLUME);
}

} // namespace

static void mako_lock_audio() { audio_lock(); }

static void mako_unlock_audio() { audio_unlock(); }

#ifdef SYSTEM3_LIBRETRO
void MAKO::render_audio(int16_t* buffer, int frames)
{
    if (!buffer || frames <= 0)
        return;

    audio_callback(nullptr, reinterpret_cast<Uint8*>(buffer),
                   frames * 2 * sizeof(int16_t));
}
#endif

MAKO::MAKO(const Config& config, const GameId& game_id) :
	use_fm(config.use_fm || game_id.is(GameId::TOUSHIN_HINT)),
	current_music(0),
	next_loop(0),
	game_id(game_id)
{
	if (!config.playlist.empty())
		load_playlist(config.playlist.c_str());

#ifdef _WIN32
	if (!is_cd_available()) {
		SDL_Event event = {};
		event.user.type = sdl_custom_event_type;
		event.user.code = DISABLE_CD_MENU;
		SDL_PushEvent(&event);
	}
#endif

	amus.open(game_id.is(GameId::RANCE2_HINT) ? "GMUS.DAT" : "AMUS.DAT");
	awav.open("AWAV.DAT");
	amse.open("AMSE.DAT");
	mda.open("AMUS.MDA");
	for (int i = 1; i <= 99; i++)
		cd_track[i] = 0;

#ifdef SYSTEM3_LIBRETRO
	// Use automatic BGM discovery only when no playlist was specified.
	if (config.playlist.empty()) {
		const auto bgm_files = discover_bgm_files();

		if (!bgm_files.empty()) {
			// Playlist index 0 represents CD track 1 (data track).
			// CD track 2 is playlist index 1.
			playlist.resize(100, nullptr);

			for (const auto& entry : bgm_files) {
				const int cd_number = entry.first;
				const std::string& filename = entry.second;

				if (cd_number < 2 || cd_number > 99)
					continue;

				char* owned_path = strdup(filename.c_str());

				if (!owned_path)
					continue;

				playlist[cd_number - 1] = owned_path;
			}

		}
	}

	SDL_zero(g_device_spec);
	g_device_spec.freq = SAMPLE_RATE;
	g_device_spec.format = AUDIO_S16SYS;
	g_device_spec.channels = 2;
	g_device = 1; // Libretro supplies the audio device.
#else
	SDL_InitSubSystem(SDL_INIT_AUDIO);
	SDL_AudioSpec want;
	SDL_zero(want);
	want.freq = SAMPLE_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 4096;
	want.callback = &audio_callback;
	// System 3.5 uses SDL_mixer for MIDI. Keep the native callback as a
	// fallback when the optional library or its audio device is unavailable.
	if (mixer.open(SAMPLE_RATE, post_mix)) {
		g_device_spec = want;
		g_device = 1; // presence marker; SDL_mixer owns the device
	} else {
		g_device = SDL_OpenAudioDevice(nullptr, 0, &want, &g_device_spec, 0);
	}
	if (!g_device) {
		WARNING("SDL_OpenAudioDevice failed: %s", SDL_GetError());
		use_fm = false;
	} else if (!mixer.active()) {
		SDL_PauseAudioDevice(g_device, 0);
	}
#endif

	midi = std::make_unique<MAKOMidi>(config.midi_device);
	if (!midi->is_available())
		use_fm = true;
}

MAKO::~MAKO()
{
	stop_music();
	stop_pcm();

#ifdef SYSTEM3_LIBRETRO
	// Both load_playlist() and automatic BGM discovery use strdup().
	// Release the owned strings when the Libretro engine is destroyed.
	for (const char* entry : playlist)
		free(const_cast<char*>(entry));
	playlist.clear();
#endif
	midi.reset();

	#ifndef SYSTEM3_LIBRETRO
	if (mixer.active()) mixer.close();
	else if (g_device) SDL_CloseAudioDevice(g_device);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
	g_device = 0;
}

bool MAKO::load_playlist(const char* path)
{
	std::string playlist_path = resolve_game_path(path);
	FILE* fp = fopen(playlist_path.c_str(), "r");
	if (!fp) {
		WARNING("Cannot open %s", path);
		return false;
	}
	char buf[256];
	while (fgets(buf, sizeof(buf) - 1, fp)) {
		for (char *p = buf; *p; p++) {
			if (*p == '\\')
				*p = '/';
			else if (*p == '\r' || *p == '\n')
				*p = '\0';
		}
		playlist.push_back(buf[0] ? strdup(buf) : NULL);
	}
	fclose(fp);
	return true;
}

void MAKO::play_music(int page)
{
	if (current_music == page)
		return;

	stop_music();
	if (game_id.is(GameId::TOUSHIN_HINT)) {
		auto data = amus.load_fm(game_id, page);
		if (!data.empty()) {
			auto clock = std::make_unique<ToushinSequenceClock>(std::move(data));
			audio_lock();
			toushin_clock = std::move(clock);
			audio_unlock();
		}
	}

	// Rance 4's second WAV volume contains the recorded BGM at 1000..1041.
	if (game_id.is(GameId::RANCE4_OPT) && g_device) {
		auto data = read_rance4_wave_bgm(page);
		if (!data.empty()) {
			auto m = std::make_unique<Music>(create_ogg_decoder(std::move(data)), next_loop, g_device_spec);
			if (m->is_open()) {
				audio_lock();
				music = std::move(m);
				audio_unlock();
				current_music = page;
				next_loop = 0;
				return;
			}
		}
	}

	// SDL_mixer does not expose MIDI loop position. Toushin's opening
	// restarts on the first loop, so use the position-aware MIDI player.
	if (use_ald_midi(game_id) && !game_id.is(GameId::TOUSHIN_HINT) && mixer.active()) {
		auto data = read_ald_midi(page);
		if (!data.empty() && mixer.play(std::move(data), next_loop)) {
			current_music = page;
			next_loop = 0;
			return;
		}
	}
	if (use_ald_midi(game_id) && g_device) {
		auto data = read_ald_midi(page);
		if (!data.empty()) {
			auto m = std::make_unique<AldMidi>();
			if (m->open(data, g_device_spec.freq, next_loop)) {
				audio_lock();
				ald_midi = std::move(m);
				audio_unlock();
				current_music = page;
				next_loop = 0;
				return;
			}
			auto fallback = std::make_unique<SimpleMidi>();
			if (fallback->open(data, g_device_spec.freq, next_loop)) {
				audio_lock();
				simple_midi = std::move(fallback);
				audio_unlock();
				current_music = page;
				next_loop = 0;
				return;
			}
			WARNING("Cannot initialize MIDI playback; using FM");
		}
	}

	if (!use_ald_midi(game_id)) {
		const std::string mp3_path = resolve_game_path(find_bgm_mp3(page));
		if (g_device && !mp3_path.empty()) {
			auto m = std::make_unique<Music>(mp3_path, next_loop, g_device_spec);
			if (m->is_open()) {
				audio_lock();
				music = std::move(m);
				audio_unlock();
				current_music = page;
				next_loop = 0;
				return;
			}
		}
	}

	size_t track = page > 0 && page < 100 ? cd_track[page] : 0;
#ifdef SYSTEM3_LIBRETRO
	if (game_id.is(GameId::RANCE2_HINT)) track = rance2_hint_bgm_track(page);
	if (game_id.is(GameId::RANCE3_HINT) && page == 1) track = 1;
#endif
	if (!use_ald_midi(game_id) && track && is_cd_available()) {
		if (track >= playlist.size() || !playlist[track])
			return;
		std::string file = resolve_game_path(playlist[track]);
#ifdef __ANDROID__
		// Keep the existing Android absolute-path requirement.
		char abspath[PATH_MAX];
		if (!realpath(file.c_str(), abspath))
			return;
		file = abspath;
#endif
		auto m = std::make_unique<Music>(file, next_loop, g_device_spec);
		if (!m->is_open())
			return;
		audio_lock();
		music = std::move(m);
		audio_unlock();
	} else if (use_fm || use_ald_midi(game_id)) {
		std::vector<uint8_t> data = amus.load_fm(game_id, page);
		if (data.empty())
			return;
		auto f = std::make_unique<MakoYmfm>(SAMPLE_RATE, std::move(data), game_id.is(GameId::TOUSHIN_HINT));
		audio_lock();
		fm = std::move(f);
		toushin_clock.reset();
		audio_unlock();
	} else if (midi->is_available()) {
		if (!midi->play(game_id, amus, mda, page, next_loop))
			return;
	}
	current_music = page;
	next_loop = 0;
}

void MAKO::stop_music()
{
	audio_lock();
	toushin_clock.reset();
	audio_unlock();
	if (mixer.active()) mixer.stop();
	if (music || fm || ald_midi || simple_midi) {
		audio_lock();
		std::unique_ptr<AldMidi> old_ald = std::move(ald_midi);
		std::unique_ptr<SimpleMidi> old_simple = std::move(simple_midi);
		std::unique_ptr<Music> old_music = std::move(music);
		std::unique_ptr<MakoYmfm> old_fm = std::move(fm);
		audio_unlock();
		// old_music/old_fm are destroyed here, outside the lock.
	}
	if (midi->is_available())
		midi->stop();
	current_music = 0;
}

void MAKO::wait_for_next_music_loop()
{
	audio_lock();
	if (toushin_clock) toushin_clock->WaitForNextLoop();
	if (fm) fm->WaitForNextLoop();
	audio_unlock();
}

bool MAKO::check_music()
{
	if (game_id.is(GameId::TOUSHIN_HINT)) {
		audio_lock();
		if (toushin_clock && (ald_midi || simple_midi)) {
			bool playing = !toushin_clock->Looped();
			audio_unlock();
			return playing;
		}
		audio_unlock();
	}
	if (mixer.active() && mixer.has_music()) return mixer.playing();
	audio_lock();
	if (simple_midi) { bool playing = !simple_midi->has_looped(); audio_unlock(); return playing; }
	if (ald_midi) {
		bool playing = !ald_midi->has_looped();
		audio_unlock();
		return playing;
	}
	if (fm) {
		int mark, loop;
		fm->get_mark(&mark, &loop);
		audio_unlock();
		return !loop;
	}
	if (music) {
		bool playing = music->is_playing() && !music->has_looped();
		audio_unlock();
		return playing;
	}
	audio_unlock();
	return midi->is_playing();
}

#ifdef _WIN32
void MAKO::select_sound(BGMDevice dev)
{
	// 強制的に音源を変更する
	int page = current_music;
	int old_dev = (1 <= page && page <= 99 && cd_track[page]) ? BGM_CD :
		use_fm ? BGM_FM : BGM_MIDI;

	switch (dev) {
	case BGM_FM:
	case BGM_MIDI:
		for (int i = 1; i <= 99; i++)
			cd_track[i] = 0;
		if (midi->is_available())
			use_fm = dev == BGM_FM;
		else
			dev = BGM_FM;
		break;

	case BGM_CD:
		const int8_t* tracks;

		switch (game_id.game) {
		case GameId::RANCE41:
			tracks = RANCE41_tracks;
			break;
		case GameId::RANCE42:
			tracks = RANCE42_tracks;
			break;
		case GameId::DPS_ALL:
			tracks = DPSALL_tracks;
			break;

		// For the following games, the default mapping (cd_track[i] = i) works.
		case GameId::AYUMI_CD:
		case GameId::FUNNYBEE_CD:
		case GameId::ONLYYOU:
		default:
			tracks = nullptr;
		}

		if (tracks) {
			for (int i = 0; tracks[i] >= 0; i++)
				cd_track[i + 1] = tracks[i];
		} else {
			for (int i = 1; i <= 99; i++)
				cd_track[i] = i;
		}
		break;
	}

	// デバイスが変更された場合は再演奏する
	if (dev != old_dev && page) {
		stop_music();
		play_music(page);
	}
}
#endif

void MAKO::get_mark(int* mark, int* loop)
{
	if (mixer.active() && mixer.has_music()) { *mark = 0; *loop = mixer.playing() ? 0 : 1; return; }
	audio_lock();
	if (simple_midi) { *mark = 0; *loop = simple_midi->has_looped() ? 1 : 0; audio_unlock(); return; }
	if (ald_midi) {
		*mark = 0;
		*loop = ald_midi->has_looped() ? 1 : 0;
		audio_unlock();
		return;
	}
	if (fm) {
		fm->get_mark(mark, loop);
		audio_unlock();
		return;
	}
	if (music) {
		*mark = 0;
		*loop = music->has_looped() ? 1 : 0;
		audio_unlock();
		return;
	}
	audio_unlock();
	midi->get_mark(mark, loop);
}

void MAKO::play_pcm(int page, int loops)
{
	stop_pcm();

	SDL_AudioStream* stream = nullptr;
	std::vector<uint8_t> src;

	// WAV形式 (Only You)
	std::vector<uint8_t> data = awav.load(page);
	if (!data.empty()) {
		SDL_AudioSpec spec;
		Uint8* wav;
		Uint32 wavlen;
		if (!SDL_LoadWAV_RW(SDL_RWFromConstMem(data.data(), static_cast<int>(data.size())), 1, &spec, &wav, &wavlen)) {
			WARNING("SDL_LoadWAV_RW failed: %s", SDL_GetError());
			return;
		}
		src.assign(wav, wav + wavlen);
		SDL_FreeWAV(wav);
		stream = SDL_NewAudioStream(spec.format, spec.channels, spec.freq,
								   g_device_spec.format, g_device_spec.channels, g_device_spec.freq);
	} else {
		// AMSE形式 (乙女戦記)
		data = amse.load(page);
		if (data.empty())
			return;
		uint32_t amse_size = SDL_SwapLE32(*reinterpret_cast<uint32_t*>(&data[8]));
		// 4-bit PCM -> 8-bit PCM, mono, 8000Hz
		for (uint32_t i = 12; i < amse_size; i++) {
			src.push_back(data[i] & 0xf0);
			src.push_back((data[i] & 0x0f) << 4);
		}
		stream = SDL_NewAudioStream(AUDIO_U8, 1, 8000,
								   g_device_spec.format, g_device_spec.channels, g_device_spec.freq);
	}
	if (!stream) {
		WARNING("SDL_NewAudioStream failed: %s", SDL_GetError());
		return;
	}
	audio_lock();
	pcm_stream = stream;
	pcm_src = std::move(src);
	pcm_loops = loops ? loops : -1;
	pcm_input_finished = false;
	audio_unlock();
}

void MAKO::stop_pcm()
{
	audio_lock();
	SDL_AudioStream* old = pcm_stream;
	pcm_stream = nullptr;
	pcm_src.clear();
	pcm_input_finished = false;
	audio_unlock();
	if (old)
		SDL_FreeAudioStream(old);
}

bool MAKO::check_pcm()
{
	// 再生中でtrue
	audio_lock();
	bool playing = pcm_stream &&
		(!pcm_input_finished || SDL_AudioStreamAvailable(pcm_stream) > 0);
	audio_unlock();
	return playing;
}

bool MAKO::is_cd_available() const
{
	return !playlist.empty();
}
