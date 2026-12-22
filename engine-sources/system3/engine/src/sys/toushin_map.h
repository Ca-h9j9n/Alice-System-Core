#pragma once
#include <cstdint>
#include <vector>

namespace toushin_map {
struct Step {
	int x, y, direction, cell;
	bool moved;
};

inline int event_code(const std::vector<uint8_t>& table, unsigned cell)
{
	unsigned index = cell * 4;
	return index + 3 < table.size() ? table[index + 3] : 0;
}

// ADV.COM 1afc: wait four steps initially, then check every step.
// A zero counter disables encounters for this movement session.
struct Encounter {
	uint16_t counter;
	int remaining = 4;
	bool needs_roll() {
		if (!counter || --remaining != 0) return false;
		remaining = 1;
		++counter;
		return true;
	}
	bool triggers(unsigned roll) const { return roll < counter; }
};

// Direction codes in ADV.COM 19d0–1a62: left, down, right, up.
inline Step step(const std::vector<uint8_t>& map, const std::vector<uint8_t>& table,
                 int x, int y, uint8_t key, int direction)
{
	Step result{x, y, direction, 0, false};
	int nx = x, ny = y;
	if (key & 1) { --ny; result.direction = 6; }
	else if (key & 2) { ++ny; result.direction = 2; }
	else if (key & 4) { --nx; result.direction = 0; }
	else if (key & 8) { ++nx; result.direction = 4; }
	else return result;
	if (nx < 0 || ny < 0 || nx >= 100 || ny >= 100 ||
	    map.size() < 10000) return result;
	int cell = map[ny * 100 + nx];
	unsigned index = unsigned(cell) * 4;
	if (index + 3 >= table.size() || table[index + 2]) return result;
	result.x = nx;
	result.y = ny;
	result.cell = cell;
	result.moved = true;
	return result;
}
}
