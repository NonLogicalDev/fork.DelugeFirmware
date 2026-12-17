// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/menu_item/osc/drum_defaults.h"
#include "gui/menu_item/value_scaling.h"
#include <cassert>
#include <string_view>

// These model-specific labels must not fall through to the generic parameter names.
namespace deluge::l10n {
enum class String : std::size_t;
const char* get(String) { return ""; }
}

int main() {
	using namespace deluge::modulation::params;
	using enum DrumEngine::Model;
	using namespace deluge::gui::menu_item::osc;
	// Exercise the same five stored parameters that Init writes, before menu rounding.
	int32_t decay = 0, bend = 0, shape = 0, time = 0, tune = 0;
	applyDrumDefaults(Kickall, [&](Kind kind, int id, int32_t value) {
		if (kind == Kind::PATCHED) {
			if (id == LOCAL_OSC_A_PHASE_WIDTH) decay = value;
			else if (id == LOCAL_OSC_A_WAVE_INDEX) bend = value;
			else if (id == LOCAL_CARRIER_0_FEEDBACK) shape = value;
			else assert(false);
		}
		else {
			assert(kind == Kind::UNPATCHED_SOUND);
			if (id == UNPATCHED_DR1_KICKALL_TIME) time = computeCurrentValueForStandardMenuItem(value);
			else if (id == UNPATCHED_DR1_KICKALL_TUNE) tune = value;
			else assert(false);
		}
	});
	assert(drumDecayHundredths(decay) == 1500);
	assert(drumDecayHundredths(bend) == 1450);
	assert(drumDecayHundredths(stepDrumDecay(bend, 1, true)) == 1451);
	assert(drumDecayHundredths(stepDrumDecay(bend, -1, true)) == 1449);
	assert(drumDecayHundredths(stepDrumDecay(bend, 1, false)) == 1550);
	assert(dr1::stepKickallTune(tune, 0) == tune);
	auto hz = [](int32_t raw) { return dr1::Kickall::tuneHz(raw * 0x1p-31f); };
	assert(std::abs(hz(dr1::stepKickallTune(tune, 1)) - 45.71f) < 0.01f);
	for (int direction : {-1, 1}) {
		int32_t raw = direction > 0 ? INT32_MIN : INT32_MAX;
		for (int i = 0; i < 96; ++i) {
			const auto next = dr1::stepKickallTune(raw, direction);
			assert(std::abs(std::log(hz(next) / hz(raw)) - direction * std::log(123.471f / 27.5f) / 96) < 0.0001f);
			raw = next;
		}
		assert(raw == (direction > 0 ? INT32_MAX : INT32_MIN));
		assert(dr1::stepKickallTune(raw, direction) == raw);
	}
	assert(computeCurrentValueForStandardMenuItem(shape) == 6);
	assert(time == 4);
	constexpr float rate = 44100.0f;
	constexpr uint32_t kitNote = uint32_t(261.625565 * 0x1p32 / rate);
	const auto feedback = int32_t((0.5 + shape * 0x1p-32) * 11863284);
	const DrumEngine::Block preset(Kickall, kitNote, decay / 2, bend / 2, feedback, time, 40, 25, tune * 0x1p-31f);
	assert(std::abs(preset.kickall.fundamental * rate - 45.0f) < 0.001f);
	assert(std::abs(preset.kickall.bend * rate - 243.89f) < 0.001f);
	assert(std::abs(preset.c.color - 0.12f) < 1e-6f);
	assert(std::abs(1 / (preset.kickall.pitchStep * rate) - 0.0869f) < 1e-6f);
	assert(std::abs(1 / (preset.kickall.volumeStep * rate) - 0.247f) < 0.001f);

	for (auto model : {SynthKick, SynthSnare, Kick, Snare}) {
		unsigned writes = 0;
		applyDrumDefaults(model, [&](Kind kind, int id, int32_t value) {
			if (kind == Kind::PATCHED) {
				if (id == LOCAL_OSC_A_PHASE_WIDTH) {
					assert(drumDecayHundredths(value) == 2500);
					writes |= 1;
				}
				else {
					assert(id == LOCAL_OSC_A_WAVE_INDEX || id == LOCAL_CARRIER_0_FEEDBACK);
					assert(value == 0);
					writes |= id == LOCAL_OSC_A_WAVE_INDEX ? 2 : 4;
				}
			}
			else {
				assert(kind == Kind::UNPATCHED_SOUND);
				if (id == UNPATCHED_DR1_FREQUENCY) {
					assert(dr1::pitchDetent(value) == 0);
					writes |= 16;
					return;
				}
				assert(id == UNPATCHED_DR1_ACCENT);
				assert(computeCurrentValueForStandardMenuItem(value) == 40);
				writes |= 8;
			}
		});
		assert(writes == 31);
	}
	for (int detent = -48; detent <= 48; ++detent) {
		assert(dr1::pitchDetent(dr1::pitchRaw(detent)) == detent);
	}
	struct Values {
		int32_t getValue(int id) {
			assert(id == UNPATCHED_DR1_KICKALL_TUNE || id == UNPATCHED_DR1_FREQUENCY);
			return id == UNPATCHED_DR1_KICKALL_TUNE ? INT32_MAX : INT32_MIN;
		}
	} values;
	assert(dr1::pitchValue(Kickall, &values) == 1);
	assert(dr1::pitchValue(SynthKick, &values) == -1);
	assert(dr1::pitchValue(Clap, &values) == 0);
	for (int model = 0; model < int(Count); ++model) {
		int visible = 0;
		for (const auto& d : drumParameters) {
			visible += dr1::detailApplies(DrumEngine::Model(model), d.id);
		}
		assert(visible == 2);
	}
	assert(!dr1::detailApplies(Kick, UNPATCHED_PORTAMENTO));
	assert(!dr1::detailApplies(Kickall, UNPATCHED_DR1_ACCENT));
	assert(dr1::detailApplies(SynthKick, UNPATCHED_DR1_ACCENT));
	assert(dr1::detailApplies(Snare, UNPATCHED_DR1_ACCENT));
	assert(dr1::detailApplies(Clap, UNPATCHED_DR1_STRIKE_TIME));
	int id = UNPATCHED_DR1_ACCENT;
	for (const auto& d : drumParameters) {
		assert(id++ == d.id && isDrumParameter(d.id));
		assert(std::string_view(getParamDisplayName(Kind::UNPATCHED_SOUND, d.id)) == d.name);
		ParamDescriptor knob;
		knob.setToHaveParamOnly(d.id + UNPATCHED_START);
		auto tag = paramNameForFile(Kind::UNPATCHED_SOUND, knob.getJustTheParam());
		assert(std::string_view(tag) == d.tag);
		assert(fileStringToParam(Kind::UNPATCHED_SOUND, tag, true) == knob.getJustTheParam());
	}
	assert(!isDrumParameter(UNPATCHED_PORTAMENTO));
	for (int v = 0; v <= 50; ++v) {
		assert(computeCurrentValueForStandardMenuItem(computeFinalValueForStandardMenuItem(v)) == v);
	}
}
