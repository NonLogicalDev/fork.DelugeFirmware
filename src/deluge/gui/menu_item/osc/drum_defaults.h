// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "dsp/drum_detail.h"
#include "gui/menu_item/osc/drum_decay_value.h"
#include "gui/menu_item/value_scaling.h"

namespace deluge::gui::menu_item::osc {
// Init writes stored values. The patcher scales them before the oscillator sees them.
template <typename Write>
void applyDrumDefaults(DrumEngine::Model model, Write write) {
	using namespace deluge::modulation::params;
	if (model == DrumEngine::Model::Kickall) {
		// Keep the reference preset between encoder steps. Do not detune the entire sound.
		write(Kind::PATCHED, LOCAL_OSC_A_PHASE_WIDTH, computeFinalValueForStandardMenuItem(15));
		write(Kind::PATCHED, LOCAL_OSC_A_WAVE_INDEX, int32_t((0.29 - 0.5) * 0x1p32));
		write(Kind::PATCHED, LOCAL_CARRIER_0_FEEDBACK, computeFinalValueForStandardMenuItem(6));
		write(Kind::UNPATCHED_SOUND, UNPATCHED_DR1_KICKALL_TIME, computeFinalValueForStandardMenuItem(4));
		write(Kind::UNPATCHED_SOUND, UNPATCHED_DR1_KICKALL_TUNE, dr1::Kickall::tuneRaw(45.0f));
		return;
	}
	write(Kind::PATCHED, LOCAL_OSC_A_PHASE_WIDTH, 0);
	write(Kind::PATCHED, LOCAL_OSC_A_WAVE_INDEX, 0);
	write(Kind::PATCHED, LOCAL_CARRIER_0_FEEDBACK, 0);
	for (const auto& detail : drumParameters) {
		if (dr1::detailApplies(model, detail.id)) {
			write(Kind::UNPATCHED_SOUND, detail.id, computeFinalValueForStandardMenuItem(detail.initial));
		}
	}
}
} // namespace deluge::gui::menu_item::osc
