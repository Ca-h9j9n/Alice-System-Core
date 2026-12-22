#pragma once
#include <cstdint>
#include <vector>

namespace toushin_hint {

// 1991 MAKO.COM stores 64 instruments as columns of four operators.
// Convert only the parameters read by its YM2203 register writer.
inline void convert_tone(const uint8_t* src, uint8_t* dst)
{
	dst[0] = src[0];
	dst[1] = src[5] & 15;
	for (int i = 0; i < 4; ++i) {
		auto op = dst + 7 + i * 9;
		op[0] = ((src[42+i] & 7) << 4) | (src[37+i] & 15);
		op[1] = 127 - src[27+i];
		op[2] = (src[32+i] << 6) | (31 - src[1+i]);
		op[3] = 31 - src[6+i];
		op[4] = 31 - src[11+i];
		op[5] = ((15 - src[22+i]) << 4) | (15 - src[16+i]);
	}
}

// Translate the six flat streams to the block lists used by MakoFM.
// The score and driver on disk stay untouched.
inline std::vector<uint8_t> convert(const std::vector<uint8_t>& score, const uint8_t* bank)
{
	if (score.size() < 28 || score.size() > 16384 || score[0] || score[1] != 0xa0 ||
	    score[2] || score[3] || score[4] != 28 || score[5])
		return {};
	auto word = [&](int at) { return score[at] | (score[at+1] << 8); };
	std::vector<uint8_t> out(40 + 6 * 4);
	auto put = [&](int at, int value) {
		out[at] = value;
		out[at+1] = value >> 8;
	};
	for (int ch = 0; ch < 6; ++ch) {
		int p = word(4 + ch * 4);
		int end = p + word(6 + ch * 4);
		if (p < 28 || end <= p || end > int(score.size()) || score[end-1] != 0xff)
			return {};
		int block = 40 + ch * 4;
		put(block, out.size());
		put(block + 2, 0xff00);
		bool active = false;
		while (p < end - 1) {
			if (p + 1 >= end - 1)
				return {};
			int op = score[p++], arg = score[p++];
			if (op < 96 || op == 0x70) {
				if (arg < 2)
					return {};
				active = true;
				if (op == 0x70) {
					out.push_back(0); // rest
				} else {
					out.push_back(0xf0);
					out.push_back(op / 12);
					out.push_back(op % 12 + 1);
				}
			} else {
				switch (op) {
				case 0xfc: continue; // ignored by this driver, not detune
				case 0xf2: if (arg > 7) return {}; break;
				case 0xf4: if (!arg) return {}; break;
				case 0xf5:
					arg &= 127;
					if (arg >= 64 || ch >= 3) return {};
					break;
				case 0xf9:
					if (arg > (ch < 3 ? 127 : 15)) return {};
					if (ch >= 3) arg *= 8;
					break;
				default: return {};
				}
				out.push_back(op);
			}
			out.push_back(arg);
		}
		// Track 22 has a control-only PSG part. Never loop an empty sequence.
		if (active)
			put(4 + ch * 4, block);
		out.push_back(0xff);
	}
	if (out.size() > 65535 - 64 * 43)
		return {};
	int base = out.size();
	put(0, base);
	out.resize(base + 64 * 43);
	for (int i = 0; i < 64; ++i)
		convert_tone(bank + i * 51, out.data() + base + i * 43);
	return out;
}

} // namespace toushin_hint
