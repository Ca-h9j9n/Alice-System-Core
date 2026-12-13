/*
	ALICE SOFT SYSTEM 3 for Win32

	[ MAKO ]
*/

#include <memory>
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
		: decoder(create_music_decoder(path)), loops_(loops)
	{
		if (!decoder)
			return;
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

SDL_AudioDeviceID g_device;
SDL_AudioSpec g_device_spec;

std::unique_ptr<Music> music;
std::unique_ptr<MakoYmfm> fm;
std::unique_ptr<MAKOMidi> midi;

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
	SDL_memset(stream, 0, len);
	if (fm) {
		int frames = len / 4;
		int16_t* tmp = SDL_stack_alloc(int16_t, frames * 2);
		fm->Process(tmp, frames);
		SDL_MixAudioFormat(stream, reinterpret_cast<Uint8*>(tmp), AUDIO_S16SYS, len, SDL_MIX_MAXVOLUME);
		SDL_stack_free(tmp);
	}
	if (music)
		music->mix(stream, len);
	if (pcm_stream)
		mix_pcm(stream, len);
}

} // namespace

static void mako_lock_audio()
{
#ifndef SYSTEM3_LIBRETRO
    SDL_LockAudioDevice(g_device);
#endif
}

static void mako_unlock_audio()
{
#ifndef SYSTEM3_LIBRETRO
    SDL_UnlockAudioDevice(g_device);
#endif
}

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
	use_fm(config.use_fm),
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

	amus.open("AMUS.DAT");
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
	g_device = 0;
#else
	SDL_InitSubSystem(SDL_INIT_AUDIO);
	SDL_AudioSpec want;
	SDL_zero(want);
	want.freq = SAMPLE_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = 4096;
	want.callback = &audio_callback;
	g_device = SDL_OpenAudioDevice(nullptr, 0, &want, &g_device_spec, 0);
	if (!g_device) {
		WARNING("SDL_OpenAudioDevice failed: %s", SDL_GetError());
		use_fm = false;
	} else {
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
	if (g_device)
		SDL_CloseAudioDevice(g_device);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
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
#ifdef SYSTEM3_LIBRETRO
    if (current_music == page)
        return;

    stop_music();

    const size_t track = (page >= 0 && page < 100)
        ? static_cast<size_t>(cd_track[page]) : 0;

    bool music_started = false;

    if (track && is_cd_available() &&
        track < playlist.size() && playlist[track]) {

        std::string file = resolve_game_path(playlist[track]);
        bool path_ok = true;

#ifdef __ANDROID__
        char abspath[PATH_MAX];
        if (!realpath(file.c_str(), abspath)) {
            path_ok = false;
        } else {
            file = abspath;
        }
#endif

        if (path_ok) {
            auto m = std::make_unique<Music>(
                file, next_loop, g_device_spec
            );

            if (m->is_open()) {
                mako_lock_audio();
                music = std::move(m);
                mako_unlock_audio();
                music_started = true;
            }
        }
    }

    if (!music_started) {
        if (use_fm) {
            std::vector<uint8_t> data = amus.load(page);

            if (data.empty())
                return;

            auto f = std::make_unique<MakoYmfm>(
                SAMPLE_RATE, std::move(data)
            );

            mako_lock_audio();
            fm = std::move(f);
            mako_unlock_audio();
        } else if (midi->is_available()) {
            if (!midi->play(
                    game_id, amus, mda, page, next_loop))
                return;
        }
    }

    current_music = page;
    next_loop = 0;
#else

	if (current_music == page)
		return;

	stop_music();

	size_t track = page < 100 ? cd_track[page] : 0;
	if (track && is_cd_available()) {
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
		mako_lock_audio();
		music = std::move(m);
		mako_unlock_audio();
	} else if (use_fm) {
		std::vector<uint8_t> data = amus.load(page);
		if (data.empty())
			return;
		auto f = std::make_unique<MakoYmfm>(SAMPLE_RATE, std::move(data));
		mako_lock_audio();
		fm = std::move(f);
		mako_unlock_audio();
	} else if (midi->is_available()) {
		if (!midi->play(game_id, amus, mda, page, next_loop))
			return;
	}
	current_music = page;
	next_loop = 0;
#endif
}

void MAKO::stop_music()
{
	if (music || fm) {
		mako_lock_audio();
		std::unique_ptr<Music> old_music = std::move(music);
		std::unique_ptr<MakoYmfm> old_fm = std::move(fm);
		mako_unlock_audio();
		// old_music/old_fm are destroyed here, outside the lock.
	}
	if (midi->is_available())
		midi->stop();
	current_music = 0;
}

bool MAKO::check_music()
{
	mako_lock_audio();
	if (fm) {
		int mark, loop;
		fm->get_mark(&mark, &loop);
		mako_unlock_audio();
		return !loop;
	}
	if (music) {
		bool playing = music->is_playing();
		mako_unlock_audio();
		return playing;
	}
	mako_unlock_audio();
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
	mako_lock_audio();
	if (fm) {
		fm->get_mark(mark, loop);
		mako_unlock_audio();
		return;
	}
	mako_unlock_audio();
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
	mako_lock_audio();
	pcm_stream = stream;
	pcm_src = std::move(src);
	pcm_loops = loops ? loops : -1;
	pcm_input_finished = false;
	mako_unlock_audio();
}

void MAKO::stop_pcm()
{
	mako_lock_audio();
	SDL_AudioStream* old = pcm_stream;
	pcm_stream = nullptr;
	pcm_src.clear();
	pcm_input_finished = false;
	mako_unlock_audio();
	if (old)
		SDL_FreeAudioStream(old);
}

bool MAKO::check_pcm()
{
	// 再生中でtrue
	mako_lock_audio();
	bool playing = pcm_stream &&
		(!pcm_input_finished || SDL_AudioStreamAvailable(pcm_stream) > 0);
	mako_unlock_audio();
	return playing;
}

bool MAKO::is_cd_available() const
{
	return !playlist.empty();
}
