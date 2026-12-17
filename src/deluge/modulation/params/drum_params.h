// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "modulation/params/param.h"

namespace deluge::modulation::params {
struct DrumParameter {
	UnpatchedSound id;
	const char* tag;
	const char* name;
	int32_t initial;
};

inline constexpr DrumParameter drumParameters[] = {
	{UNPATCHED_DR1_ACCENT, "drumAccent", "DR1 Accent", 40},
	{UNPATCHED_DR1_STRIKE_TIME, "drumStrikeTime", "DR1 Strike", 25},
	{UNPATCHED_DR1_KICKALL_TIME, "kickallTime", "Kickall Time", 0},
	{UNPATCHED_DR1_KICKALL_TUNE, "kickallTune", "Kickall Tune", 25},
	{UNPATCHED_DR1_FREQUENCY, "drumFrequency", "DR1 Frequency", 25},
};

constexpr bool isDrumParameter(int id) {
	return id >= UNPATCHED_DR1_ACCENT && id <= UNPATCHED_DR1_FREQUENCY;
}
} // namespace deluge::modulation::params
