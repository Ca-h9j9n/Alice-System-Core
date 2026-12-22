// Locate optional per-game MP3 files in the game's BGM directory.
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <vector>
#include "fileio.h"

inline std::string find_bgm_mp3(int page)
{
	if (page <= 0) return {};
	std::string number = std::to_string(page);
	std::string padded = number.size() < 2 ? "0" + number : number;
	auto lower = [](std::string s) {
		for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return s;
	};
	for (const char* subdir : {"BGM", "bgm"}) {
		const auto dir = std::filesystem::u8path(FILEIO::get_gamedir()) / subdir;
		std::error_code ec;
		std::vector<std::pair<int, std::string>> matches;
		for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
			if (!it->is_regular_file(ec)) { ec.clear(); continue; }
			const auto& path = it->path();
			if (lower(path.extension().string()) != ".mp3") continue;
			std::string stem = lower(path.stem().u8string());
			int priority = 99;
			if (stem == padded) priority = 0;
			else if (stem == number) priority = 1;
			else if (stem == "track" + padded || stem == "track" + number) priority = 2;
			else if (stem.size() > padded.size() &&
			         stem.compare(stem.size() - padded.size(), padded.size(), padded) == 0 &&
			         stem[stem.size() - padded.size() - 1] == '_') priority = 3;
			if (priority < 99) matches.emplace_back(priority, path.u8string());
		}
		if (!matches.empty()) {
			std::sort(matches.begin(), matches.end());
			return matches.front().second;
		}
	}
	return {};
}

// Rance 2 Hint Disc contains additional songs before the Rance 2 set.
// The supplied TrackNN files correspond to the latter set (pages 16..35).
inline int rance2_hint_bgm_track(int page)
{
	return page >= 16 && page <= 35 ? page - 15 : 0;
}
