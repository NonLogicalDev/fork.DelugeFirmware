// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/fx_routing/compile.h"
#include "processing/fx_routing/execute.h"
#include <array>
#include <cassert>

using namespace deluge::fx_routing;

static Patch graph(bool recorder, bool connectRecorder) {
	Patch patch{};
	patch.modules[patch.moduleCount++] = {kInputId, ModuleType::Input, 0, 0, 0};
	patch.modules[patch.moduleCount++] = {kLevelPanId, ModuleType::LevelPan, 0, 0, 1};
	patch.modules[patch.moduleCount++] = {kCompressorId, ModuleType::Compressor, 0, 0, 2};
	patch.modules[patch.moduleCount++] = {kOutputId, ModuleType::Output, 0, 14, 0};
	patch.cables[patch.cableCount++] = {{kInputId, Port::Output}, {kLevelPanId, Port::Input}, 0, false};
	patch.cables[patch.cableCount++] = {{kLevelPanId, Port::Output}, {kCompressorId, Port::Input}, 0, false};
	patch.cables[patch.cableCount++] = {{kCompressorId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	if (recorder) {
		patch.modules[patch.moduleCount++] = {kRecorderId, ModuleType::Recorder, 0, 0, 3};
		if (connectRecorder)
			patch.cables[patch.cableCount++] = {{kInputId, Port::Output}, {kRecorderId, Port::Input}, 0, false};
	}
	return patch;
}

int main() {
	for (int which = 0; which < 3; ++which) {
		Patch patch = graph(which != 0, which == 1);
		Plan plan{};
		assert(compile(patch, plan) == deluge::fx_routing::Error::None);
		assert(plan.explicitLevelPan && plan.explicitCompressor && plan.explicitRecorder == (which != 0));
		std::array<StereoSample, 8> audio{};
		audio.fill({100, 200});
		std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
		GainRamps gains;
		gains.resetToDefault();
		gains.sync(plan);
		unsigned recorded = 0;
		StereoSample capture{};
		assert(execute(plan, audio, scratch, gains,
		    [](auto) {}, [](auto, auto) {}, [](auto) {}, [](auto, auto) {}, [](auto) {}, [](auto) {},
		    [](auto) {}, [](auto) {}, [](auto) {},
		    [](auto samples) { for (auto& s : samples) { s.l *= 2; s.r *= 2; } },
		    [](auto samples) { for (auto& s : samples) { ++s.l; ++s.r; } },
		    [&](auto samples) { ++recorded; capture = samples[0]; }));
		assert(audio[0].l == 201 && audio[0].r == 401);
		if (which == 0) assert(recorded == 0); // The owner uses Output when no Recorder node exists.
		if (which == 1) assert(recorded == 1 && capture.l == 100 && capture.r == 200);
		if (which == 2) assert(recorded == 1 && capture.l == 0 && capture.r == 0);
	}
}
