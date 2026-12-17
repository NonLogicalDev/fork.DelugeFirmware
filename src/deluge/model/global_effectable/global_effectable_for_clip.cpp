/*
 * Copyright © 2016-2023 Synthstrom Audible Limited
 *
 * This file is part of The Synthstrom Audible Deluge Firmware.
 *
 * The Synthstrom Audible Deluge Firmware is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "model/global_effectable/global_effectable_for_clip.h"
#include "definitions.h"
#include "definitions_cxx.hpp"
#include "dsp/stereo_sample.h"
#include "gui/l10n/l10n.h"
#include "gui/views/view.h"
#include "model/action/action.h"
#include "model/action/action_logger.h"
#include "model/fx_routing/render_context.h"
#include "model/global_effectable/output_stage_gain.h"
#include "processing/fx_routing/output_level.h"
#include "processing/engines/audio_engine.h"
#include <limits>
#include <string.h>
// #include <algorithm>
#include "hid/buttons.h"
#include "memory/general_memory_allocator.h"
#include "model/clip/clip.h"
#include "model/instrument/kit.h"
#include "model/song/song.h"
#include "modulation/params/param_set.h"
#include "playback/playback_handler.h"

extern "C" {
#include "drivers/ssi/ssi.h"
}

namespace params = deluge::modulation::params;

GlobalEffectableForClip::GlobalEffectableForClip() {
	this->postReverbVolumeLastTime = paramNeutralValues[params::GLOBAL_VOLUME_POST_REVERB_SEND];
}

void GlobalEffectableForClip::processPreFX(std::span<StereoSample> audio, int32_t* postFXVolume,
                                          ParamManager* paramManager, bool soundRendered) {
	using deluge::fx_routing::PreFXStage;
	processPreFXStage(PreFXStage::Saturation, audio, postFXVolume, paramManager, soundRendered);
	processPreFXStage(PreFXStage::Filters, audio, postFXVolume, paramManager, soundRendered);
	processPreFXStage(PreFXStage::BitReduction, audio, postFXVolume, paramManager, soundRendered);
}

void GlobalEffectableForClip::processPreFXStage(deluge::fx_routing::PreFXStage stage, std::span<StereoSample> audio,
                                               int32_t* postFXVolume, ParamManager* paramManager, bool soundRendered) {
	using deluge::fx_routing::PreFXStage;
	if (stage == PreFXStage::Saturation && clippingAmount != 0u) {
		int32_t shiftAmount = getShiftAmountForSaturation();
		for (StereoSample& sample : audio) {
			sample.l = saturate(sample.l, &lastSaturationTanHWorkingValue[0], shiftAmount);
			sample.r = saturate(sample.r, &lastSaturationTanHWorkingValue[1], shiftAmount);
		}
	}
	if (soundRendered && stage == PreFXStage::Filters) processFilters(audio);
	if (soundRendered && stage == PreFXStage::BitReduction) processSRRAndBitcrushing(audio, postFXVolume, paramManager);
}

// Beware - unlike usual, modelStack might have a NULL timelineCounter.
[[gnu::hot]] void GlobalEffectableForClip::renderOutput(ModelStackWithTimelineCounter* modelStack,
                                                        ParamManager* paramManagerForClip,
                                                        std::span<StereoSample> output, int32_t* reverbBuffer,
                                                        int32_t reverbAmountAdjust, int32_t sideChainHitPending,
                                                        bool shouldLimitDelayFeedback, bool isClipActive,
	                                                    OutputType outputType, SampleRecorder* recorder,
	                                                    const deluge::fx_routing::RenderContext* routing) {
	UnpatchedParamSet* unpatchedParams = paramManagerForClip->getUnpatchedParamSet();

	// Process FX and stuff. For kits, stutter happens before reverb send
	// The >>1 is to make up for the fact that we've got the preset default to effect a multiplication of 2 already (the
	// maximum multiplication would be 4)
	int32_t a = cableToLinearParamShortcut(unpatchedParams->getValue(params::UNPATCHED_VOLUME));
	int32_t volumeAdjustment = getFinalParameterValueVolume(134217728, a) >> kClipVolumeAdjustmentShift;

	int32_t volumePostFX = volumeAdjustment;

	// Make it a bit bigger so that default filter resonance doesn't reduce volume overall.
	// Unfortunately when I first implemented this for Kits, I just fudged a number which didn't give the 100% accuracy
	// that I need for AudioOutputs, and I now have to maintain both for backwards compatibility
	volumePostFX += (outputType == OutputType::AUDIO) ? multiply_32x32_rshift32_rounded(volumeAdjustment, 471633397)
	                                                  : (volumeAdjustment >> kKitPostFXBaselineShift);

	int32_t reverbAmountAdjustForDrums = multiply_32x32_rshift32_rounded(reverbAmountAdjust, volumeAdjustment) << 5;

	int32_t pitchAdjust =
	    getFinalParameterValueExp(kMaxSampleValue, unpatchedParams->getValue(params::UNPATCHED_PITCH_ADJUST) >> 3);

	const bool delayConnected = !routing || deluge::fx_routing::Transition::usesDelay(routing->transition->current());
	Delay::State delayWorkingState =
	    createDelayWorkingState(*paramManagerForClip, shouldLimitDelayFeedback,
	                            renderedLastTime && (!routing || deluge::fx_routing::Transition::feedsDelay(routing->transition->current())),
	                            delayConnected);
	if (outputType == OutputType::AUDIO) {
		delayWorkingState.analog_saturation = 5;
	}

	const int32_t beforeFilterVolume = volumePostFX;
	setupFilterSetConfig(&volumePostFX, paramManagerForClip);
	const int32_t afterFilterVolume = volumePostFX;
	const auto hasPreFX = [routing](const deluge::fx_routing::Plan* plan) {
		return plan && plan->explicitPreFX && !plan->legacyPreFXAtInput
		       && !plan->legacyPreFXWithBusModFX && !routing->legacySound(plan);
	};
	const bool dynamicPreFX = routing && (hasPreFX(routing->transition->current()) || hasPreFX(routing->transition->pending()));
	if (dynamicPreFX) volumePostFX = beforeFilterVolume;

	int32_t reverbSendAmount = getFinalParameterValueVolume(
	    reverbAmountAdjust,
	    cableToLinearParamShortcut(unpatchedParams->getValue(params::UNPATCHED_REVERB_SEND_AMOUNT)));

	int32_t pan = unpatchedParams->getValue(params::UNPATCHED_PAN) >> 1;

	// Render sidechain
	int32_t sidechainVolumeParam = unpatchedParams->getValue(params::UNPATCHED_SIDECHAIN_VOLUME);
	int32_t postReverbVolume = paramNeutralValues[params::GLOBAL_VOLUME_POST_REVERB_SEND];
	if (sidechainVolumeParam != std::numeric_limits<q31_t>::min()) {
		if (sideChainHitPending != 0) {
			sidechain.registerHit(sideChainHitPending);
		}
		int32_t sidechainOutput =
		    sidechain.render(output.size(), unpatchedParams->getValue(params::UNPATCHED_SIDECHAIN_SHAPE));

		int32_t positivePatchedValue =
		    multiply_32x32_rshift32(sidechainOutput, getSidechainVolumeAmountAsPatchCableDepth(paramManagerForClip))
		    + 536870912;

		// This is tied to getParamNeutralValue(params::GLOBAL_VOLUME_POST_REVERB_SEND) returning 134217728
		postReverbVolume = (positivePatchedValue >> 15) * (positivePatchedValue >> 16);
	}

	const q31_t compThreshold = unpatchedParams->getValue(params::UNPATCHED_COMPRESSOR_THRESHOLD);
	compressor.setThreshold(compThreshold);

	alignas(CACHE_LINE_SIZE) StereoSample global_effectable_memory[SSI_TX_BUFFER_NUM_SAMPLES];
	memset(global_effectable_memory, 0, sizeof(StereoSample) * output.size());
	std::span<StereoSample> global_effectable_audio{global_effectable_memory, output.size()};

	// Render actual Drums / AudioClip
	renderedLastTime = renderGlobalEffectableForClip(
	    modelStack, global_effectable_audio, nullptr, reverbBuffer, reverbAmountAdjustForDrums, sideChainHitPending,
	    shouldLimitDelayFeedback, isClipActive, pitchAdjust, 134217728, 134217728);

	struct PreFXOwner {
		GlobalEffectableForClip* owner;
		int32_t* volume;
		ParamManager* params;
		bool soundRendered;
		int32_t filterBefore, filterAfter;
	} preFXOwner{this, &volumePostFX, paramManagerForClip, renderedLastTime, beforeFilterVolume, afterFilterVolume};
	deluge::fx_routing::RenderContext localRouting{};
	struct OutputStages {
		GlobalEffectableForClip* owner;
		int32_t* volume;
		int32_t postReverbVolume, previous, pan;
		q31_t threshold;
		SampleRecorder* recorder;
		size_t blockSize;
		RMSFeedbackCompressor::RenderWindow window{};
	} outputStages{this, &volumePostFX, postReverbVolume, postReverbVolumeLastTime, pan, compThreshold, recorder, output.size()};
	const auto* effectiveRouting = routing;
	if (routing) {
		localRouting = *routing;
		localRouting.reverbBuffer = reverbBuffer;
		localRouting.preFXOwner = &preFXOwner;
		localRouting.dynamicPreFX = dynamicPreFX;
		localRouting.processPreFX = [](void* context, std::span<StereoSample> audio) {
			auto& owner = *static_cast<PreFXOwner*>(context);
			owner.owner->processPreFX(audio, owner.volume, owner.params, owner.soundRendered);
		};
		localRouting.processPreFXStage = [](void* context, deluge::fx_routing::PreFXStage stage,
		                                    std::span<StereoSample> audio, int32_t* volume) {
			auto& owner = *static_cast<PreFXOwner*>(context);
			const int32_t before = stage == deluge::fx_routing::PreFXStage::Filters ? owner.filterBefore : *volume;
			owner.owner->processPreFXStage(stage, audio, volume, owner.params, owner.soundRendered);
			const int32_t after = stage == deluge::fx_routing::PreFXStage::Filters ? owner.filterAfter : *volume;
			if (before <= 0 || before == after) return;
			const int64_t gain = std::clamp<int64_t>((static_cast<int64_t>(after) * (int64_t{1} << 27)) / before, 0, INT32_MAX);
			for (auto& sample : audio) {
				sample.l = static_cast<int32_t>(std::clamp<int64_t>((static_cast<int64_t>(sample.l) * gain) >> 27, INT32_MIN, INT32_MAX));
				sample.r = static_cast<int32_t>(std::clamp<int64_t>((static_cast<int64_t>(sample.r) * gain) >> 27, INT32_MIN, INT32_MAX));
			}
			*volume = before;
		};
		localRouting.outputStageOwner = &outputStages;
		localRouting.processLevelPan = [](void* context, std::span<StereoSample> audio, bool, size_t offset) {
			auto& stage = *static_cast<OutputStages*>(context);
			deluge::fx_routing::processOutputLevel(audio, *stage.volume, stage.postReverbVolume, stage.previous,
			                                       stage.pan, AudioEngine::renderInStereo, offset, stage.blockSize);
		};
		localRouting.processCompressor = [](void* context, std::span<StereoSample> audio, size_t frames) {
			auto& stage = *static_cast<OutputStages*>(context);
			auto& compressor = stage.owner->compressor;
			if (stage.threshold <= 0) { compressor.reset(); return; }
			if ((!stage.window.active && !compressor.beginWindow(stage.window, frames, 1 << 27, 1 << 27, *stage.volume >> 3))
			    || !compressor.renderSegment(stage.window, audio)) { std::fill(audio.begin(), audio.end(), StereoSample{}); return; }
			if (!stage.window.remaining) compressor.finishWindow(stage.window);
		};
		localRouting.captureRecorder = [](void* context, std::span<StereoSample> audio) {
			auto* recorder = static_cast<OutputStages*>(context)->recorder;
			if (recorder && recorder->status < RecorderStatus::FINISHED_CAPTURING_BUT_STILL_WRITING)
				recorder->feedAudio(audio, true, recorder->recordingOwnClip ? 3 : 2);
		};
		effectiveRouting = &localRouting;
	}
	else processPreFX(global_effectable_audio, &volumePostFX, paramManagerForClip, renderedLastTime);

	processFXForGlobalEffectable(global_effectable_audio, &volumePostFX, paramManagerForClip, delayWorkingState,
	                             renderedLastTime, reverbSendAmount, effectiveRouting);
	if (!routing) processStutter(global_effectable_audio, paramManagerForClip);
	// record before pan/compression/volume to keep volumes consistent
	if (!routing && recorder != nullptr && recorder->status < RecorderStatus::FINISHED_CAPTURING_BUT_STILL_WRITING) {
		// Self-overdubs compensate for sample playback's 1/8 scaling. Standalone sampling retains its existing gain.
		recorder->feedAudio(global_effectable_audio, true, recorder->recordingOwnClip ? 3 : 2);
	}

	if (!routing) processReverbSendAndVolume(global_effectable_audio, reverbBuffer, volumePostFX, postReverbVolume,
	                           routing && routing->reverbBuffer ? 0 : reverbSendAmount,
	                           pan, true);

	if (!routing && compThreshold > 0) {
		compressor.renderVolNeutral(global_effectable_audio, volumePostFX);
	}
	else if (!routing) {
		compressor.reset();
	}

	// Add the global effectable data to the output
	std::ranges::transform(global_effectable_audio, output, output.begin(), std::plus{});

	postReverbVolumeLastTime = postReverbVolume;

	if (playbackHandler.isEitherClockActive() && (playbackHandler.ticksLeftInCountIn == 0) && isClipActive) {
		auto& interpolating_params = paramManagerForClip->getUnpatchedParamSetSummary()->whichParamsAreInterpolating;
		const bool result = (params::kMaxNumUnpatchedParams > 32)
		                        ? (interpolating_params[0] != 0u || interpolating_params[1] != 0u)
		                        : (interpolating_params[0] != 0u);
		if (result) {
			ModelStackWithThreeMainThings* modelStackWithThreeMainThings =
			    modelStack->addOtherTwoThingsButNoNoteRow(this, paramManagerForClip);
			paramManagerForClip->toForTimeline()->tickSamples(output.size(), modelStackWithThreeMainThings);
		}
	}
}

int32_t GlobalEffectableForClip::getSidechainVolumeAmountAsPatchCableDepth(ParamManager* paramManager) {
	int32_t sidechainVolumeParam = paramManager->getUnpatchedParamSet()->getValue(params::UNPATCHED_SIDECHAIN_VOLUME);
	return (sidechainVolumeParam >> 2) + 536870912;
}

int32_t GlobalEffectableForClip::getParameterFromKnob(int32_t whichModEncoder) {

	int32_t modKnobMode = *getModKnobMode();

	if (modKnobMode == 4 && whichModEncoder) {
		return params::UNPATCHED_SIDECHAIN_VOLUME;
	}
	else if (modKnobMode == 6 && !whichModEncoder) {
		return params::UNPATCHED_PITCH_ADJUST;
	}

	return GlobalEffectable::getParameterFromKnob(whichModEncoder);
}

void GlobalEffectableForClip::modButtonAction(uint8_t whichModButton, bool on, ParamManagerForTimeline* paramManager) {
	if (whichModButton == 4) {
		displaySidechainAndReverbSettings(on);
		return;
	}

	GlobalEffectable::modButtonAction(whichModButton, on, paramManager);
}

bool GlobalEffectableForClip::modEncoderButtonAction(uint8_t whichModEncoder, bool on,
                                                     ModelStackWithThreeMainThings* modelStack) {

	if (on && !Buttons::isShiftButtonPressed()) {
		int32_t modKnobMode = *getModKnobMode();
		if (modKnobMode == 4) {
			if (whichModEncoder == 1) { // Sidechain
				int32_t insideWorldTickMagnitude;
				if (currentSong) { // Bit of a hack just referring to currentSong in here...
					insideWorldTickMagnitude =
					    (currentSong->insideWorldTickMagnitude + currentSong->insideWorldTickMagnitudeOffsetFromBPM);
				}
				else {
					insideWorldTickMagnitude = FlashStorage::defaultMagnitude;
				}
				if (sidechain.syncLevel == (SyncLevel)(7 - insideWorldTickMagnitude)) {
					sidechain.syncLevel = (SyncLevel)(9 - insideWorldTickMagnitude);
				}
				else {
					sidechain.syncLevel = (SyncLevel)(7 - insideWorldTickMagnitude);
				}

				// if mod button is pressed, update mod button pop up
				if (Buttons::isButtonPressed(
				        deluge::hid::button::fromXY(modButtonX[modKnobMode], modButtonY[modKnobMode]))) {
					displaySidechainAndReverbSettings(on);
				}
				else {
					display->displayPopup(getSidechainDisplayName());
				}
				return true;
			}
			else if (whichModEncoder == 0) { // reverb
				view.cycleThroughReverbPresets();

				// if mod button is pressed, update mod button pop up
				if (Buttons::isButtonPressed(
				        deluge::hid::button::fromXY(modButtonX[modKnobMode], modButtonY[modKnobMode]))) {
					displaySidechainAndReverbSettings(on);
				}
				else {
					display->displayPopup(view.getReverbPresetDisplayName(view.getCurrentReverbPreset()));
				}
				return true;
			}
		}
	}

	return GlobalEffectable::modEncoderButtonAction(whichModEncoder, on, modelStack);
}

// We pass activeClip into this because although each child of GlobalEffectableForClip inherits Output, one of them does
// so via Instrument, so we can't make GlobalEffectableForClip inherit directly from Output, so no access to activeClip
void GlobalEffectableForClip::getThingWithMostReverb(Clip* activeClip, Sound** soundWithMostReverb,
                                                     ParamManager** paramManagerWithMostReverb,
                                                     GlobalEffectableForClip** globalEffectableWithMostReverb,
                                                     int32_t* highestReverbAmountFound) {

	if (activeClip) {

		ParamManagerForTimeline* activeParamManager = &activeClip->paramManager;

		UnpatchedParamSet* unpatchedParams = activeParamManager->getUnpatchedParamSet();

		if (!unpatchedParams->params[params::UNPATCHED_REVERB_SEND_AMOUNT].isAutomated()
		    && unpatchedParams->params[params::UNPATCHED_REVERB_SEND_AMOUNT].containsSomething(-2147483648)) {

			int32_t reverbHere = unpatchedParams->getValue(params::UNPATCHED_REVERB_SEND_AMOUNT);
			if (*highestReverbAmountFound < reverbHere) {
				*highestReverbAmountFound = reverbHere;
				*soundWithMostReverb = nullptr;
				*paramManagerWithMostReverb = activeParamManager;
				*globalEffectableWithMostReverb = this;
			}
		}
	}
}
