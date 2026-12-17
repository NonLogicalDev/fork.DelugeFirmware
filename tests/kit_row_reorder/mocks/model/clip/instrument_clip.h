#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
struct TestNoteRows {
	std::vector<int> rows;
	int32_t getNumElements() const { return rows.size(); }
	void repositionElement(int32_t from, int32_t to) {
		if (from < to) std::rotate(rows.begin() + from, rows.begin() + from + 1, rows.begin() + to + 1);
		else if (from > to) std::rotate(rows.begin() + to, rows.begin() + from, rows.begin() + from + 1);
	}
};
class InstrumentClip {
public:
	TestNoteRows noteRows;
};
