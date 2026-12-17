#include "model/mod_controllable/mod_controllable_audio.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include <array>
#include <cstdio>
#include <fstream>
#ifdef ROUTING_PROBE
#include "model/fx_routing/render_context.h"
#endif

class TestEffect final : public ModControllableAudio {
public:
	ModFXType getModFXType() override { return ModFXType::NONE; }
	using ModControllableAudio::processFX;
};

int main(int argc, char** argv) {
	if (argc != 2) return 1;
	std::ofstream out(argv[1], std::ios::binary);
	if (!out) return 2;
	TestEffect effect;
	ParamManager params;
	if (params.setupUnpatched() != Error::NONE) return 3;
	ModControllableAudio::initParams(&params);
	auto* controls = params.getUnpatchedParamSet();
	controls->params[deluge::modulation::params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	controls->params[deluge::modulation::params::UNPATCHED_TREBLE].setCurrentValueBasicForSetup(-(1 << 28));
	effect.delay.syncLevel = SYNC_LEVEL_NONE;
#ifdef ROUTING_PROBE
	deluge::fx_routing::Transition transition;
	deluge::fx_routing::GainRamps gains;
	deluge::fx_routing::DelayHandoff handoff;
	const deluge::fx_routing::Plan* previous = nullptr;
	std::array<StereoSample, (deluge::fx_routing::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	deluge::fx_routing::RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
#endif
	bool tail = false;
	for (size_t pos = 0; pos < 8192; pos += 64) {
		std::array<StereoSample, 64> block{};
		if (pos == 1024) block[0] = {1 << 24, -(1 << 23)};
		Delay::State state{.doDelay = false, .userDelayRate = 536870912,
		                   .delayFeedbackAmount = 500000000, .analog_saturation = 5};
		effect.delay.setupWorkingState(state, 1u << 24, pos <= 1024);
		int32_t volume = 1 << 27;
		effect.processFX(block, ModFXType::NONE, 0, 0, state, &volume, &params, pos <= 1024, 0
#ifdef ROUTING_PROBE
		                 , &routing
#endif
		);
		if (pos > 1088) for (auto sample : block) tail |= sample.l || sample.r;
		out.write(reinterpret_cast<const char*>(block.data()), sizeof(block));
	}
	if (!tail) { std::fprintf(stderr, "real FX produced no tail\n"); return 4; }
	return out ? 0 : 5;
}

// This host renderer has no concurrent interrupt handlers.
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}
