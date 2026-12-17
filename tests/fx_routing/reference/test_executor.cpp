// SPDX-License-Identifier: GPL-3.0-or-later
#include "model/fx_routing/compile.h"
#include "model/fx_routing/render_context.h"
#include "processing/fx_routing/execute.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

using namespace deluge::fx_routing;
static Patch bypass() {
	Patch patch = RoutingState::fixedRenderPatch();
	patch.cableCount = 1;
	patch.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	return patch;
}

int main() {
	auto trimmed = RoutingState::defaultPatch();
	Plan trimmedPlan{};
	for (auto& cable : trimmed.cables) {
		if (cable.to.module == kLevelPanId) cable.gainMilliDb = -12000;
	}
	assert(compile(trimmed, trimmedPlan) == deluge::fx_routing::Error::None);
	assert(trimmedPlan.legacyPreFXWithBusModFX);
	for (auto& cable : trimmed.cables) {
		if (cable.to.module == kStutterId) cable.gainMilliDb = -12000;
	}
	assert(compile(trimmed, trimmedPlan) == deluge::fx_routing::Error::None);
	assert(!trimmedPlan.legacyPreFXWithBusModFX);
	RenderContext amounts{};
	assert(amounts.normalReverb(123) == 123); // Audio keeps its existing shared amount.
	int32_t soundSend = 456;
	amounts.normalReverbAmount = &soundSend;
	assert(amounts.normalReverb(123) == 456); // Sound can keep Grain and ordinary sends distinct.
	Plan soundPlan{};
	assert(compile(RoutingState::defaultPatch(RoutingState::Domain::Sound), soundPlan) == deluge::fx_routing::Error::None);
	assert(!amounts.legacySound(&soundPlan)); // Sound-shaped Audio graphs must not use the Sound shortcut.
	amounts.domain = RoutingState::Domain::Sound;
	assert(amounts.legacySound(&soundPlan));
	soundSend = 0;
	assert(amounts.normalReverb(123) == 0);
	assert(useLegacyDefault(true, false, true));
	assert(useLegacyDefault(true, false, false));
	assert(!useLegacyDefault(true, true, true));
	assert(useLegacyDefault(true, true, false));
	assert(!useLegacyDefault(false, false, true));
	Plan plan{};
	assert(compile(bypass(), plan) == deluge::fx_routing::Error::None);
	std::array<StereoSample, 7 * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	for (size_t count : {size_t{1}, size_t{7}, size_t{128}}) {
		std::vector<StereoSample> audio(count, {1234567, -7654321});
		GainRamps gains;
		gains.sync(plan);
		assert(execute(plan, audio, scratch, gains, [](auto) { assert(false); },
		               [](auto, auto) { assert(false); }));
		for (auto sample : audio) assert(sample.l == 1234567 && sample.r == -7654321);
	}
	GainRamps gains;
	gains.sync(plan);
	std::array<StereoSample, 1> sample{{{123, -456}}};
	assert(!execute(plan, sample, std::span<StereoSample>{}, gains, [](auto) {}, [](auto, auto) {}));
	assert(sample[0].l == 123 && sample[0].r == -456);

	Patch stutter = RoutingState::fixedRenderPatch();
	stutter.modules[stutter.moduleCount++] = {kStutterId, ModuleType::Stutter, 0, 0, 6};
	stutter.cableCount = 2;
	stutter.cables[0] = {{kInputId, Port::Output}, {kStutterId, Port::Input}, 0, false};
	stutter.cables[1] = {{kStutterId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(compile(stutter, plan) == deluge::fx_routing::Error::None && !plan.defaultRoute);
	GainRamps stutterGains;
	stutterGains.sync(plan);
	std::array<StereoSample, 1> stutterAudio{{{123, -456}}};
	assert(!execute(plan, stutterAudio, scratch, stutterGains, [](auto) {}, [](auto, auto) {}));
	assert(stutterAudio[0].l == 123 && stutterAudio[0].r == -456);
	int stutterCalls = 0;
	assert(execute(plan, stutterAudio, scratch, stutterGains, [](auto) { assert(false); },
	               [](auto, auto) { assert(false); }, [&](auto audio) {
		               ++stutterCalls;
		               audio[0] = {42, -84};
	               }));
	assert(stutterCalls == 1 && stutterAudio[0].l == 42 && stutterAudio[0].r == -84);

	Patch modfx = RoutingState::fixedRenderPatch();
	modfx.modules[modfx.moduleCount++] = {kModFxId, ModuleType::ModFX, 0, 0, 6};
	modfx.cableCount = 2;
	modfx.cables[0] = {{kInputId, Port::Output}, {kModFxId, Port::Input}, 0, false};
	modfx.cables[1] = {{kModFxId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(compile(modfx, plan) == deluge::fx_routing::Error::None && !plan.defaultRoute);
	GainRamps modfxGains;
	modfxGains.sync(plan);
	std::array<StereoSample, 1> modfxAudio{{{123, -456}}};
	assert(!execute(plan, modfxAudio, scratch, modfxGains, [](auto) {}, [](auto, auto) {}, [](auto) {}));
	int modfxCalls = 0;
	assert(execute(plan, modfxAudio, scratch, modfxGains, [](auto) { assert(false); },
	               [](auto, auto) { assert(false); }, [](auto) { assert(false); }, [&](auto audio) {
		               ++modfxCalls;
		               audio[0] = {77, -88};
	               }));
	assert(modfxCalls == 1 && modfxAudio[0].l == 77 && modfxAudio[0].r == -88);
	Patch grainWet = modfx;
	grainWet.modules[grainWet.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus};
	grainWet.cables[grainWet.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput}, 0, false};
	assert(compile(grainWet, plan) == deluge::fx_routing::Error::None);
	GainRamps grainGains;
	grainGains.sync(plan);
	modfxAudio[0] = {123, -456};
	assert(!execute(plan, modfxAudio, scratch, grainGains, [](auto) {}, [](auto, auto) {}, [](auto) {}, [](auto) {}));
	int32_t grainSignal = -1;
	assert(execute(plan, modfxAudio, scratch, grainGains, [](auto) {}, [](auto, auto) {}, [](auto) {},
	               [](auto, auto wet) { assert(wet.size() == 1); wet[0].l = 73; }, [](auto) {},
	               [&](auto audio) { grainSignal = audio[0].l; }));
	assert(grainSignal == 73 && modfxAudio[0].l == 123 && modfxAudio[0].r == -456);
	grainSignal = -1;
	assert(execute(plan, modfxAudio, scratch, grainGains, [](auto) {}, [](auto, auto) {}, [](auto) {},
	               [](auto, auto) {}, [](auto) {}, [&](auto audio) { grainSignal = audio[0].l; }));
	assert(grainSignal == 0); // A non-Grain Mod FX must not expose stale scratch data.

	// Independent pre-FX processors may be ordered and mixed with a dry branch.
	// The older executor must reject them before it changes audio or runs effects.
	Patch prefx = RoutingState::fixedRenderPatch();
	prefx.modules[prefx.moduleCount++] = {kSaturationId, ModuleType::Saturation};
	prefx.modules[prefx.moduleCount++] = {kFiltersId, ModuleType::Filters};
	prefx.modules[prefx.moduleCount++] = {kBitReductionId, ModuleType::BitReduction};
	prefx.cableCount = 0;
	prefx.cables[prefx.cableCount++] = {{kInputId, Port::Output}, {kSaturationId, Port::Input}, 0, false};
	prefx.cables[prefx.cableCount++] = {{kSaturationId, Port::Output}, {kFiltersId, Port::Input}, 0, false};
	prefx.cables[prefx.cableCount++] = {{kFiltersId, Port::Output}, {kBitReductionId, Port::Input}, 0, false};
	prefx.cables[prefx.cableCount++] = {{kBitReductionId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	prefx.cables[prefx.cableCount++] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(compile(prefx, plan) == deluge::fx_routing::Error::None);
	GainRamps prefxGains;
	prefxGains.sync(plan);
	std::array<StereoSample, 1> prefxAudio{{{100, -100}}};
	assert(!execute(plan, prefxAudio, scratch, prefxGains, [](auto) { assert(false); },
	                [](auto, auto) { assert(false); }, [](auto) { assert(false); }, [](auto, auto) { assert(false); },
	                [](auto) { assert(false); }, [](auto) { assert(false); }));
	assert(prefxAudio[0].l == 100 && prefxAudio[0].r == -100);
	int prefxOrder = 0;
	assert(execute(plan, prefxAudio, scratch, prefxGains, [](auto) { assert(false); },
	               [](auto, auto) { assert(false); }, [](auto) { assert(false); }, [](auto, auto) { assert(false); },
	               [](auto) { assert(false); }, [](auto) { assert(false); },
	               [&](auto audio) { assert(prefxOrder++ == 0); for (auto& s : audio) { s.l += 10; s.r += 10; } },
	               [&](auto audio) { assert(prefxOrder++ == 1); for (auto& s : audio) { s.l *= 2; s.r *= 2; } },
	               [&](auto audio) { assert(prefxOrder++ == 2); for (auto& s : audio) { s.l /= 2; s.r /= 2; } }));
	assert(prefxOrder == 3 && prefxAudio[0].l == 210 && prefxAudio[0].r == -190);
	Patch serialPreFX = prefx;
	serialPreFX.cables[3].to = {kEqualizerId, Port::Input};
	serialPreFX.cables[4] = {{kEqualizerId, Port::Output}, {kDelayId, Port::Input}, 0, false};
	serialPreFX.cables[serialPreFX.cableCount++] = {{kDelayId, Port::DelayMix}, {kOutputId, Port::Input}, 0, false};
	assert(compile(serialPreFX, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXAtInput);
	Patch monoPreFX = serialPreFX;
	monoPreFX.cableCount = 0;
	for (int i = 0; i < serialPreFX.cableCount; ++i) {
		for (int channel = 0; channel < 2; ++channel) {
			auto cable = serialPreFX.cables[i];
			cable.from.port = cable.from.module == kDelayId ? (channel ? Port::DelayMixRight : Port::DelayMixLeft)
			                                                   : (channel ? Port::RightOutput : Port::LeftOutput);
			cable.to.port = channel ? Port::RightInput : Port::LeftInput;
			monoPreFX.cables[monoPreFX.cableCount++] = cable;
		}
	}
	assert(compile(monoPreFX, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXAtInput);
	monoPreFX.cables[0].gainMilliDb = -1000;
	assert(compile(monoPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput);
	monoPreFX.cables[0].gainMilliDb = 0;
	monoPreFX.cables[0].muted = true;
	assert(compile(monoPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput);
	monoPreFX.cables[0].muted = false;
	monoPreFX.cables[monoPreFX.cableCount++] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	assert(compile(monoPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput);
	Patch reverbPreFX = serialPreFX;
	reverbPreFX.modules[reverbPreFX.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend};
	reverbPreFX.modules[reverbPreFX.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus};
	reverbPreFX.cables[reverbPreFX.cableCount++] = {{kDelayId, Port::DelayMixLeft}, {kReverbSendId, Port::LeftInput}, 0, false};
	reverbPreFX.cables[reverbPreFX.cableCount++] = {{kDelayId, Port::DelayMixRight}, {kReverbSendId, Port::RightInput}, 0, false};
	reverbPreFX.cables[reverbPreFX.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput}, 0, false};
	assert(compile(reverbPreFX, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXAtInput);
	reverbPreFX.cables[reverbPreFX.cableCount - 1].muted = true;
	assert(compile(reverbPreFX, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXAtInput);
	reverbPreFX.cables[reverbPreFX.cableCount - 3].from = {kSaturationId, Port::LeftOutput};
	assert(compile(reverbPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput);
	Patch fullPreFX = serialPreFX;
	fullPreFX.modules[fullPreFX.moduleCount++] = {kModFxId, ModuleType::ModFX};
	fullPreFX.modules[fullPreFX.moduleCount++] = {kStutterId, ModuleType::Stutter};
	fullPreFX.cables[3].to = {kModFxId, Port::Input};
	fullPreFX.cables[4] = {{kModFxId, Port::Output}, {kEqualizerId, Port::Input}, 0, false};
	fullPreFX.cables[5] = {{kEqualizerId, Port::Output}, {kDelayId, Port::Input}, 0, false};
	fullPreFX.cables[fullPreFX.cableCount++] = {{kDelayId, Port::DelayMix}, {kStutterId, Port::Input}, 0, false};
	fullPreFX.cables[fullPreFX.cableCount++] = {{kStutterId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(compile(fullPreFX, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXAtInput
	       && plan.legacyModFxAtInput);
	Patch fullWithBus = fullPreFX;
	fullWithBus.modules[fullWithBus.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend};
	fullWithBus.modules[fullWithBus.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus};
	fullWithBus.cables[fullWithBus.cableCount++] = {{kStutterId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput}, 0, false};
	fullWithBus.cables[fullWithBus.cableCount++] = {{kStutterId, Port::RightOutput}, {kReverbSendId, Port::RightInput}, 0, false};
	fullWithBus.cables[fullWithBus.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput}, 0, true};
	assert(compile(fullWithBus, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput
	       && !plan.legacyModFxAtInput && plan.legacyPreFXWithBusModFX);
	Patch fullWithGrain = fullWithBus;
	fullWithGrain.cables[fullWithGrain.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput}, 0, false};
	assert(compile(fullWithGrain, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXWithBusModFX);
	fullWithGrain.cables[fullWithGrain.cableCount - 1].gainMilliDb = -6000;
	assert(compile(fullWithGrain, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXWithBusModFX);
	fullWithGrain.cables[fullWithGrain.cableCount - 1].muted = true;
	assert(compile(fullWithGrain, plan) == deluge::fx_routing::Error::None && plan.legacyPreFXWithBusModFX);
	// A parallel dry branch changes the audio path and must not use whole-chain gain placement.
	fullWithGrain.cables[fullWithGrain.cableCount++] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	assert(compile(fullWithGrain, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXWithBusModFX);
	fullWithBus.cables[fullWithBus.cableCount - 3].from = {kSaturationId, Port::LeftOutput};
	assert(compile(fullWithBus, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXWithBusModFX);
	fullPreFX.cables[3].muted = true;
	assert(compile(fullPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput
	       && !plan.legacyModFxAtInput);
	fullPreFX.cables[3].muted = false;
	fullPreFX.cables[2].to = {kModFxId, Port::Input};
	fullPreFX.cables[3] = {{kModFxId, Port::Output}, {kBitReductionId, Port::Input}, 0, false};
	fullPreFX.cables[4] = {{kBitReductionId, Port::Output}, {kEqualizerId, Port::Input}, 0, false};
	assert(compile(fullPreFX, plan) == deluge::fx_routing::Error::None && !plan.legacyPreFXAtInput
	       && !plan.legacyModFxAtInput); // Same stages, different order is not the fixed path.
	prefx.cables[prefx.cableCount++] = {{kFiltersId, Port::Output}, {kSaturationId, Port::Input}, 0, false};
	assert(compile(prefx, plan) == deluge::fx_routing::Error::Cycle);

	// The reverb branch is an independent sink. Finish must not overwrite the
	// shared source before the Send reads it, even though Output has a lower ID.
	Patch reverb = bypass();
	reverb.modules[reverb.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend};
	reverb.modules[reverb.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus};
	reverb.cables[reverb.cableCount++] = {{kInputId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput}, 0, false};
	reverb.cables[reverb.cableCount++] = {{kInputId, Port::RightOutput}, {kReverbSendId, Port::RightInput}, 0, false};
	reverb.cables[reverb.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput}, 0, false};
	assert(compile(reverb, plan) == deluge::fx_routing::Error::None);
	GainRamps reverbGains;
	reverbGains.sync(plan);
	std::array<StereoSample, 1> reverbAudio{{{123, 456}}};
	assert(!execute(plan, reverbAudio, scratch, reverbGains, [](auto) {}, [](auto, auto) {}, [](auto) {}, [](auto) {}));
	assert(reverbAudio[0].l == 123 && reverbAudio[0].r == 456);
	int32_t sent = -1;
	assert(execute(plan, reverbAudio, scratch, reverbGains, [](auto) { assert(false); },
	               [](auto, auto) { assert(false); }, [](auto) { assert(false); }, [](auto, auto) { assert(false); },
	               [](auto audio) { for (auto& s : audio) s = {s.l + s.r, 0}; },
	               [&](auto audio) { sent = audio[0].l; }));
	assert(sent == 579 && reverbAudio[0].l == 123 && reverbAudio[0].r == 456);
	reverb.cables[3].muted = true;
	assert(compile(reverb, plan) == deluge::fx_routing::Error::None);
	GainRamps mutedReverbGains;
	mutedReverbGains.sync(plan);
	sent = -1;
	assert(execute(plan, reverbAudio, scratch, mutedReverbGains, [](auto) {}, [](auto, auto) {}, [](auto) {},
	               [](auto, auto) {}, [](auto audio) { for (auto& s : audio) s = {s.l + s.r, 0}; },
	               [&](auto audio) { sent = audio[0].l; }));
	assert(sent == 0);
	reverb.cables[3].to.port = Port::Input;
	assert(compile(reverb, plan) == deluge::fx_routing::Error::InvalidPort);

	// A custom route can omit implicit legacy effects, even if its visible
	// Stutter wiring looks equivalent. Transition through a click-safe fade.
	Patch defaultStutter = RoutingState::fixedRenderPatch();
	defaultStutter.modules[defaultStutter.moduleCount++] = {kStutterId, ModuleType::Stutter, 0, 0, 6};
	defaultStutter.cables[4].to = {kStutterId, Port::LeftInput};
	defaultStutter.cables[5].to = {kStutterId, Port::RightInput};
	defaultStutter.cables[defaultStutter.cableCount++] = {{kStutterId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	defaultStutter.cables[defaultStutter.cableCount++] = {{kStutterId, Port::RightOutput}, {kOutputId, Port::RightInput}, 0, false};
	RoutingState::Storage transitionStorage;
	RoutingState transitionState{transitionStorage};
	assert(transitionState.setPatch(defaultStutter) == deluge::fx_routing::Error::None);
	Transition samePath;
	samePath.poll(transitionState, true);
	assert(samePath.stage() == Transition::Stage::FadeOut);
	auto fadeOut = samePath.fadeCursor();
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) assert(fadeOut.nextGain() == samePath.nextGain());
	assert(samePath.finishSegment() && samePath.stage() == Transition::Stage::FadeIn);
	auto fadeIn = samePath.fadeCursor();
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) assert(fadeIn.nextGain() == samePath.nextGain());
	samePath.finishSegment();
	assert(samePath.stage() == Transition::Stage::Stable);
	defaultStutter.cables[6].gainMilliDb = -12000;
	RoutingState::Storage changedStorage;
	RoutingState changedState{changedStorage};
	assert(changedState.setPatch(defaultStutter) == deluge::fx_routing::Error::None);
	Transition changedPath;
	changedPath.poll(changedState, true);
	assert(changedPath.stage() == Transition::Stage::FadeOut);
	// A layout-only change keeps fixed-path sound. Muting even the extra Grain
	// send makes the route different and must still take the fade path.
	Patch completeDefault = RoutingState::defaultPatch();
	completeDefault.modules[1].column++;
	RoutingState::Storage completeStorage;
	RoutingState completeState{completeStorage};
	assert(completeState.setPatch(completeDefault) == deluge::fx_routing::Error::None);
	Transition completeTransition;
	// A layout edit while already in Graph mode must not create a fade.
	completeTransition.panic(completeState, true);
	completeTransition.poll(completeState, true);
	assert(completeTransition.stage() == Transition::Stage::Stable);
	assert(completeState.setPatch(RoutingState::defaultPatch()) == deluge::fx_routing::Error::None);
	completeTransition.poll(completeState, true);
	assert(completeTransition.stage() == Transition::Stage::Stable);
	bool mutedGrain = false;
	for (unsigned i = 0; i < completeDefault.cableCount; ++i) {
		if (completeDefault.cables[i].from == Endpoint{kModFxId, Port::GrainReverb}) {
			completeDefault.cables[i].muted = true;
			mutedGrain = true;
		}
	}
	assert(mutedGrain);
	RoutingState::Storage mutedStorage;
	RoutingState mutedState{mutedStorage};
	assert(mutedState.setPatch(completeDefault) == deluge::fx_routing::Error::None);
	Transition mutedTransition;
	mutedTransition.poll(mutedState, true);
	assert(mutedTransition.stage() == Transition::Stage::FadeOut);
	Patch soundDefault = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	soundDefault.modules[1].column++;
	RoutingState::Storage soundStorage;
	RoutingState soundState{soundStorage, RoutingState::Domain::Sound};
	assert(soundState.setPatch(soundDefault) == deluge::fx_routing::Error::None);
	Transition soundTransition;
	soundTransition.panic(soundState, true);
	soundTransition.poll(soundState, true);
	assert(soundTransition.stage() == Transition::Stage::Stable);
	assert(soundState.setPatch(RoutingState::defaultPatch(RoutingState::Domain::Sound)) == deluge::fx_routing::Error::None);
	soundTransition.poll(soundState, true);
	assert(soundTransition.stage() == Transition::Stage::Stable);
	RoutingState::Storage wrongDomainStorage;
	RoutingState wrongDomainState{wrongDomainStorage};
	assert(wrongDomainState.setPatch(soundDefault) == deluge::fx_routing::Error::None);
	Transition wrongDomainTransition;
	wrongDomainTransition.poll(wrongDomainState, true);
	assert(wrongDomainTransition.stage() == Transition::Stage::FadeOut);
	bool grainMuted = false;
	for (unsigned i = 0; i < soundDefault.cableCount; ++i)
		if (soundDefault.cables[i].from == Endpoint{kModFxId, Port::GrainReverb}) {
			soundDefault.cables[i].muted = true;
			grainMuted = true;
		}
	assert(grainMuted);
	RoutingState::Storage soundMutedStorage;
	RoutingState soundMutedState{soundMutedStorage, RoutingState::Domain::Sound};
	assert(soundMutedState.setPatch(soundDefault) == deluge::fx_routing::Error::None);
	Transition soundMutedTransition;
	soundMutedTransition.poll(soundMutedState, true);
	assert(soundMutedTransition.stage() == Transition::Stage::FadeOut);

	// Each mono cable picks one channel and can send it to either destination channel.
	Patch channels = bypass();
	channels.cableCount = 2;
	channels.cables[0] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::RightInput}, 0, false};
	channels.cables[1] = {{kInputId, Port::RightOutput}, {kOutputId, Port::LeftInput}, 0, false};
	assert(compile(channels, plan) == deluge::fx_routing::Error::None);
	std::array<StereoSample, 1> swapped{{{1000, -3000}}};
	GainRamps channelGains;
	channelGains.sync(plan);
	assert(execute(plan, swapped, scratch, channelGains, [](auto) { assert(false); },
	               [](auto, auto) { assert(false); }));
	assert(swapped[0].l == -3000 && swapped[0].r == 1000);
	channels.cables[0].to.port = Port::LeftInput;
	Plan ordered{};
	assert(compile(channels, ordered) == deluge::fx_routing::Error::None);
	std::swap(channels.cables[0], channels.cables[1]);
	assert(compile(channels, plan) == deluge::fx_routing::Error::None);
	for (unsigned i = 0; i < plan.count; ++i) {
		assert(plan.instructions[i].source == ordered.instructions[i].source);
		assert(plan.instructions[i].destination == ordered.instructions[i].destination);
	}
	channelGains = {};
	channelGains.sync(plan);
	swapped[0] = {1000, -3000};
	assert(execute(plan, swapped, scratch, channelGains, [](auto) {}, [](auto, auto) {}));
	assert(swapped[0].l == -2000 && swapped[0].r == 0);
	channels.cableCount = 1;
	channels.cables[0] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::RightInput}, 0, false};
	assert(compile(channels, plan) == deluge::fx_routing::Error::None);
	channelGains = {};
	channelGains.sync(plan);
	swapped[0] = {1000, -3000};
	assert(execute(plan, swapped, scratch, channelGains, [](auto) {}, [](auto, auto) {}));
	assert(swapped[0].l == 0 && swapped[0].r == 1000);
	channels.cables[0].to.port = Port::Input;
	assert(compile(channels, plan) == deluge::fx_routing::Error::InvalidPort);
	channels.cables[0].from.port = Port::Output;
	channels.cables[0].to.port = Port::LeftInput;
	assert(compile(channels, plan) == deluge::fx_routing::Error::InvalidPort);

	// Delay wet channels use the wet buffer, not the mixed output buffer.
	Patch wet = RoutingState::fixedRenderPatch();
	wet.cableCount = 2;
	wet.cables[0] = {{kInputId, Port::LeftOutput}, {kDelayId, Port::LeftInput}, 0, false};
	wet.cables[1] = {{kDelayId, Port::DelayWetLeft}, {kOutputId, Port::RightInput}, 0, false};
	assert(compile(wet, plan) == deluge::fx_routing::Error::None);
	channelGains = {};
	channelGains.sync(plan);
	swapped[0] = {1000, -3000};
	assert(execute(plan, swapped, scratch, channelGains, [](auto) { assert(false); }, [](auto mixed, auto wetOut) {
		assert(mixed[0].l == 1000 && mixed[0].r == 0);
		wetOut[0] = {42, 99};
		mixed[0] = {7, 8};
	}));
	assert(swapped[0].l == 0 && swapped[0].r == 42);

	Patch parallel = RoutingState::fixedRenderPatch();
	parallel.cableCount = 3;
	parallel.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	parallel.cables[1] = {{kInputId, Port::Output}, {kEqualizerId, Port::Input}, 0, false};
	parallel.cables[2] = {{kEqualizerId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(compile(parallel, plan) == deluge::fx_routing::Error::None);
	for (size_t count : {size_t{1}, size_t{7}, size_t{128}}) {
		std::vector<StereoSample> audio(count, {1234567, -7654321});
		GainRamps branchGains;
		branchGains.sync(plan);
		int eqCalls = 0;
		assert(execute(plan, audio, scratch, branchGains, [&](auto branch) {
			++eqCalls;
			for (auto& value : branch) value = {0, 0};
		}, [](auto, auto) { assert(false); }));
		assert(eqCalls == 1);
		for (auto value : audio) assert(value.l == 1234567 && value.r == -7654321);
		for (auto& value : audio) value = {INT32_MAX, INT32_MIN};
		branchGains.sync(plan);
		assert(execute(plan, audio, scratch, branchGains, [](auto) {}, [](auto, auto) { assert(false); }));
		for (auto value : audio) assert(value.l == INT32_MAX && value.r == INT32_MIN);
	}

	assert(compile(bypass(), plan) == deluge::fx_routing::Error::None);
	GainRamps ramped;
	ramped.sync(plan);
	for (auto& op : plan.instructions) if (op.op == Op::Add) op.gainQ27 = 0;
	ramped.sync(plan);
	int32_t last = 1 << 27;
	for (size_t count : {size_t{1}, size_t{7}, size_t{80}}) {
		std::vector<StereoSample> audio(count, {1 << 27, 1 << 27});
		assert(execute(plan, audio, scratch, ramped, [](auto) {}, [](auto, auto) {}));
		for (auto value : audio) { assert(value.l <= last && value.l >= 0); last = value.l; }
	}
	assert(last == 0 && ramped.settled());

	// Production fade arithmetic must not depend on audio window size.
	std::array<int32_t, Transition::kFadeFrames> expected{};
	for (size_t window : {size_t{1}, size_t{7}, size_t{128}}) {
		RoutingState::Storage storage;
		RoutingState state{storage};
		Transition transition;
		assert(state.setPatch(bypass()) == deluge::fx_routing::Error::None);
		transition.poll(state, true);
		std::array<StereoSample, Transition::kFadeFrames> audio{};
		for (auto& frame : audio) frame = {1 << 16, 1 << 16};
		for (size_t offset = 0; offset < audio.size();) {
			const auto n = transition.limit(std::min(window, audio.size() - offset));
			applyTransitionGain(std::span(audio).subspan(offset, n), transition);
			offset += n;
		}
		for (size_t i = 0; i < audio.size(); ++i) {
			if (window == 1) expected[i] = audio[i].l;
			else assert(audio[i].l == expected[i]);
		}
		assert(expected.back() == 0);
	}
}
