#include "mako_ymfm.h"
#include <algorithm>
#include <assert.h>

const int OPNA_CLOCK = 3993600 * 2;

MakoYmfm::MakoYmfm(int rate, std::vector<uint8_t> data, bool legacy_timer) :
	MakoFM(std::move(data), legacy_timer),
	sample_rate(rate),
	opna(*this),
	legacy_output(legacy_timer)
{
	opna.set_fidelity(ymfm::OPN_FIDELITY_MIN);
	opna.reset();
}

void MakoYmfm::Process(int16_t* stream, int len) {
	int16_t* buf = stream;

	if (samples_left > len) {
		Generate(buf, len);
		samples_left -= len;
		return;
	}
	if (samples_left > 0) {
		Generate(buf, samples_left);
		buf += samples_left * 2;
		len -= samples_left;
		samples_left = 0;
	}
	while (len > 0) {
		MainLoop();
		int t = static_cast<int>(GetTime());
		int dt = t - last_sync;
		last_sync = t;
		int samples = sample_rate * dt / 1000;
		if (legacy_output) {
			// Keep the fractional Timer A period across sequencer ticks.
			int64_t frames = static_cast<int64_t>(GetTime() * sample_rate / 1000.0);
			samples = static_cast<int>(frames - legacy_frames);
			legacy_frames = frames;
		}
		if (samples > len) {
			samples_left = samples - len;
			samples = len;
		}
		Generate(buf, samples);
		buf += samples * 2;
		len -= samples;
	}
}

void MakoYmfm::SetReg(RegType type, uint8_t addr, uint8_t val) {
	uint8_t port = type == OPNA_SLAVE ? 2 : 0;
	queue.push({port, addr, val});
}

void MakoYmfm::Generate(int16_t* buf, int samples) {
	const emulated_time output_step = 0x100000000ull / sample_rate;
	const emulated_time opna_step   = 0x100000000ull / opna.sample_rate(OPNA_CLOCK);

	for (int i = 0; i < samples * 2; i += 2) {
		ymfm::ym2608::output_data opna_output;
		// generate at the appropriate sample rate
		assert(opna_pos <= output_pos);
		while (opna_pos <= output_pos) {
			if (!queue.empty()) {
				auto w = queue.front();
				opna.write(w.port, w.addr);
				opna.write(w.port + 1, w.val);
				queue.pop();
			}
			opna.generate(&opna_output);
			opna_pos += opna_step;
		}
		for (int ch = 0; ch < 2; ++ch) {
			int32_t sample = opna_output.data[ch] * 2 + opna_output.data[2] / 2;
			if (legacy_output) {
				// AC-couple the combined FM and unipolar SSG signal (~12 Hz).
				dc[ch] += (sample - dc[ch]) * (75.0 / sample_rate);
				sample -= static_cast<int32_t>(dc[ch]);
			}
			buf[i + ch] = ymfm::clamp(sample, -32768, 32767);
		}
		output_pos += output_step;
	}
}

void MakoYmfm::get_mark(int* mark, int* loop) {
	*mark = GetMark();
	*loop = Looped() ? 1 : 0;
}
