// Runs the real reorder consequence against a small row-container test double.
// Does not exercise the hardware gesture or ActionLogger.
#include "model/clip/instrument_clip.h"
#include "model/consequence/consequence_note_row_reorder.h"
#include <cassert>
#include <vector>

void checkMove(int from, int to) {
	InstrumentClip clip{{{10, 20, 30, 40}}};
	const auto original = clip.noteRows.rows;
	clip.noteRows.repositionElement(from, to);
	const auto moved = clip.noteRows.rows;
	assert(moved != original);
	ConsequenceNoteRowReorder action(&clip, from, to);
	for (int i = 0; i < 3; ++i) {
		assert(action.revert(BEFORE, nullptr) == Error::NONE);
		assert(clip.noteRows.rows == original);
		assert(action.revert(AFTER, nullptr) == Error::NONE);
		assert(clip.noteRows.rows == moved);
	}
}
int main() {
	checkMove(0, 3);
	checkMove(3, 0);
	checkMove(1, 2);
	InstrumentClip clip{{{10, 20}}};
	ConsequenceNoteRowReorder invalid(&clip, 0, 3);
	assert(invalid.revert(AFTER, nullptr) == Error::BUG);
	assert((clip.noteRows.rows == std::vector<int>{10, 20}));
}
