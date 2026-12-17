#pragma once

#include "model/scale/preset_scales.h"

enum class ScaleMenuFilter : uint8_t { ALL, MODES, OTHER_SEVEN, SIX_NOTE, FIVE_NOTE, USER, COUNT };

inline ScaleMenuFilter stepScaleMenuFilter(ScaleMenuFilter current, int8_t offset) {
	constexpr int32_t count = static_cast<int32_t>(ScaleMenuFilter::COUNT);
	return static_cast<ScaleMenuFilter>((static_cast<int32_t>(current) + offset % count + count) % count);
}

inline bool scaleMenuNeedsReleasedPads(int32_t item) {
	return item != 2;
}

// A filter changes only the menu's candidates, never the Song's current scale.
inline bool scaleMenuFilterIncludes(ScaleMenuFilter filter, Scale scale) {
	if (scale >= NUM_ALL_SCALES)
		return false;
	switch (filter) {
	case ScaleMenuFilter::ALL:
		return true;
	case ScaleMenuFilter::MODES:
		return scale <= LOCRIAN_SCALE;
	case ScaleMenuFilter::OTHER_SEVEN:
		return scale >= MELODIC_MINOR_SCALE && scale < FIRST_6_NOTE_SCALE_INDEX;
	case ScaleMenuFilter::SIX_NOTE:
		return scale >= FIRST_6_NOTE_SCALE_INDEX && scale < FIRST_5_NOTE_SCALE_INDEX;
	case ScaleMenuFilter::FIVE_NOTE:
		return scale >= FIRST_5_NOTE_SCALE_INDEX && scale < NUM_PRESET_SCALES;
	case ScaleMenuFilter::USER:
		return scale == USER_SCALE;
	case ScaleMenuFilter::COUNT:
		return false;
	}
	return false;
}

// The initiating release belongs to this gesture even if the menu has already closed.
class ScaleMenuGesture {
public:
	enum class Result { PASS, CONSUME, OPEN, DEFER };
	Result handle(bool on, bool eligible, bool inCardRoutine) {
		if (ownsRelease_) {
			if (!on) {
				ownsRelease_ = false;
			}
			return Result::CONSUME;
		}
		if (!on || !eligible) {
			return Result::PASS;
		}
		if (inCardRoutine) {
			return Result::DEFER;
		}
		ownsRelease_ = true;
		return Result::OPEN;
	}

private:
	bool ownsRelease_ = false;
};

// Step only through selectable modes; retaining an unlisted current mode is a valid no-op.
inline Scale stepScaleMenuMode(Scale current, int8_t offset, const std::bitset<NUM_ALL_SCALES>& available) {
	if (!offset || available.none()) {
		return current;
	}
	int candidate = current < NUM_ALL_SCALES ? current : (offset > 0 ? NUM_ALL_SCALES - 1 : 0);
	const int direction = offset > 0 ? 1 : -1;
	const int steps = offset > 0 ? offset : -static_cast<int>(offset);
	for (int step = 0; step < steps; ++step) {
		do {
			candidate = (candidate + direction + NUM_ALL_SCALES) % NUM_ALL_SCALES;
		} while (!available[candidate]);
	}
	return static_cast<Scale>(candidate);
}
