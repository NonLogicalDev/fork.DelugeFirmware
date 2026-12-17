#include "model/mod_controllable/mod_controllable_audio.h"
#include "model/fx_routing/control_value.h"
#include "modulation/lfo.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstdint>

// Test-only injection into the real EQ's Bass reads. This does not change
// ParamManager or constitute a firmware control-graph implementation.
static int32_t controlSignal = 0;
static int32_t controlPercent = 0;
static int32_t controlSignal2 = 0;
static int32_t controlPercent2 = 0;
int32_t fxControlBass(int32_t base) {
	const std::array contributions{
	    deluge::fx_routing::ControlContribution{controlSignal, static_cast<int16_t>(controlPercent)},
	    deluge::fx_routing::ControlContribution{controlSignal2, static_cast<int16_t>(controlPercent2)}};
	return deluge::fx_routing::applyControl(base, contributions);
}

class TestEffect final : public ModControllableAudio {
public:
	ModFXType getModFXType() override { return ModFXType::NONE; }
	using ModControllableAudio::processEqualizer;
};

using Buffer = std::array<StereoSample, 64>;
Buffer render(int32_t base, int32_t signal, int percent, int32_t signal2 = 0, int percent2 = 0) {
	TestEffect effect;
	ParamManager params;
	assert(params.setupUnpatched() == Error::NONE);
	ModControllableAudio::initParams(&params);
	auto* set = params.getUnpatchedParamSet();
	constexpr auto bass = deluge::modulation::params::UNPATCHED_BASS;
	set->params[bass].setCurrentValueBasicForSetup(base);
	controlSignal = signal;
	controlPercent = percent;
	controlSignal2 = signal2;
	controlPercent2 = percent2;
	Buffer result{};
	for (size_t i = 0; i < result.size(); ++i) {
		const int32_t sample = (i & 8) ? (1 << 23) : -(1 << 23);
		result[i] = {sample, -sample};
	}
	effect.processEqualizer(result, &params);
	assert(set->getValue(bass) == base); // The transient control never writes the base.
	return result;
}

bool equal(const Buffer& a, const Buffer& b) {
	for (size_t i = 0; i < a.size(); ++i)
		if (a[i].l != b[i].l || a[i].r != b[i].r) return false;
	return true;
}

int main() {
	LFO first, second;
	first.phase = 0x40000000u;
	second.phase = 0x20000000u;
	const int32_t firstValue = first.render(64, LFOType::SAW, 0x00100000u);
	const int32_t secondValue = second.render(64, LFOType::SAW, 0);
	assert(firstValue == 0x40000000 && secondValue == 0x20000000);
	assert(first.phase == 0x44000000u && second.phase == 0x20000000u);

	const auto unchanged = render(0, firstValue, 0);
	const auto plus = render(0, firstValue, 100);
	const auto minus = render(0, firstValue, -100);
	assert(!equal(unchanged, plus)); // Neutral Bass is enabled by control.
	assert(!equal(unchanged, minus));
	assert(!equal(plus, minus));
	assert(equal(plus, render(0, firstValue, 100)));
	assert(!equal(plus, render(0, firstValue, 100, secondValue, 100)));
	assert(equal(unchanged, render(0, firstValue, 100, firstValue, -100)));
	assert(!equal(render(1 << 28, firstValue, 0), render(1 << 28, firstValue, 50)));
	assert(!equal(render(0, firstValue, 50), render(1 << 28, firstValue, 50)));
	// Simulate two successive base-value updates on the same live parameter.
	// This is not a test of AutoParam's automation-node playback.
	TestEffect liveEffect;
	ParamManager liveParams;
	assert(liveParams.setupUnpatched() == Error::NONE);
	ModControllableAudio::initParams(&liveParams);
	auto* live = liveParams.getUnpatchedParamSet();
	constexpr auto bass = deluge::modulation::params::UNPATCHED_BASS;
	Buffer liveAudio{};
	for (auto base : {0, 1 << 28}) {
		live->params[bass].setCurrentValueBasicForSetup(base);
		liveEffect.processEqualizer(liveAudio, &liveParams);
		assert(live->getValue(bass) == base);
	}
	assert(fxControlBass(INT32_MAX) == INT32_MAX); // Positive saturation at current +50%.
	controlPercent = -100;
	assert(fxControlBass(INT32_MIN) == INT32_MIN);
	std::puts("Real EQ: independent native LFO state, signed control and neutral-band activation; base values unchanged.");
}
