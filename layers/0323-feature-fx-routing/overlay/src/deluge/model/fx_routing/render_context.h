// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "model/fx_routing/patch.h"
#include "dsp/stereo_sample.h"
#include "processing/fx_routing/delay_handoff.h"
#include "processing/fx_routing/transition.h"
#include <span>

namespace deluge::fx_routing {
class ControlRuntime;
enum class PreFXStage : uint8_t { Saturation, Filters, BitReduction };
struct RenderContext {
	Transition* transition;
	GainRamps* gains;
	const Plan** lastGainPlan;
	DelayHandoff* delayHandoff;
	uint32_t generation;
	std::span<StereoSample> scratch;
	int32_t* reverbBuffer{};
	void* preFXOwner{};
	void (*processPreFX)(void*, std::span<StereoSample>){};
	void (*processPreFXStage)(void*, PreFXStage, std::span<StereoSample>, int32_t*){};
	void* outputStageOwner{};
	void (*processLevelPan)(void*, std::span<StereoSample>, bool, size_t){};
	void (*processCompressor)(void*, std::span<StereoSample>, size_t){};
	void (*captureRecorder)(void*, std::span<StereoSample>){};
	size_t compressorWindowFrames{};
	bool dynamicPreFX{};
	// Sound uses a different level for its normal send and Grain's extra send.
	const int32_t* normalReverbAmount{};
	// Scratch-only interface: the callback returns a transient EQ value for
	// this segment and never writes to the parameter manager.
	ControlRuntime* control{};
	int32_t normalReverb(int32_t fallback) const { return normalReverbAmount ? *normalReverbAmount : fallback; }
	RoutingState::Domain domain{RoutingState::Domain::Audio};
	bool legacySound(const Plan* plan) const {
		return domain == RoutingState::Domain::Sound && plan && plan->legacySoundAtInput;
	}
};

inline const Plan& canonicalPlan() {
	static const Plan plan = [] {
		Plan result{};
		compile(RoutingState::fixedRenderPatch(), result);
		return result;
	}();
	return plan;
}
} // namespace deluge::fx_routing
