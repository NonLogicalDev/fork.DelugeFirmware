/*
 * Copyright © 2019-2023 Synthstrom Audible Limited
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

#pragma once

#include "definitions_cxx.hpp"
#include "gui/ui/ui.h"
#include "model/fx_routing/routing_state.h"
#include "model/global_effectable/global_effectable_for_clip.h"
#include "model/output.h"
#include "processing/fx_routing/delay_handoff.h"
#include "processing/fx_routing/transition.h"
#include "processing/fx_routing/overdub_reservation.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "modulation/envelope.h"
#include "util/container/enum_to_string_map.hpp"

class ModelStackWithTimelineCounter;

/// Player: plays back a file or samples from input without monitoring
/// Sampler: Monitoring is enabled but disabled after recording. Overdubbing creates a new clip.
/// Looper/FX: monitoring always enabled. Overdubbing overdubs the existing audio
enum class AudioOutputMode : uint8_t { player, sampler, looper };
constexpr int kNumAudioOutputModes = 3;
AudioOutputMode stringToAOMode(char const* string);
char const* aoModeToString(AudioOutputMode mode);

class AudioOutput final : public Output, public GlobalEffectableForClip {
public:
	AudioOutput();
	~AudioOutput() override;
	void cloneFrom(ModControllableAudio* other) override;

	void renderOutput(ModelStack* modelStack, std::span<StereoSample> buffer, int32_t* reverbBuffer,
	                  int32_t reverbAmountAdjust, int32_t sideChainHitPending, bool shouldLimitDelayFeedback,
	                  bool isClipActive) override;

	bool renderGlobalEffectableForClip(ModelStackWithTimelineCounter* modelStack,
	                                   std::span<StereoSample> globalEffectableBuffer, int32_t* bufferToTransferTo,
	                                   int32_t* reverbBuffer, int32_t reverbAmountAdjust, int32_t sideChainHitPending,
	                                   bool shouldLimitDelayFeedback, bool isClipActive, int32_t pitchAdjust,
	                                   int32_t amplitudeAtStart, int32_t amplitudeAtEnd) override;

	void resetEnvelope();
	bool matchesPreset(OutputType otherType, int32_t channel, int32_t channelSuffix, char const* otherName,
	                   char const* dirPath) override {
		return false;
	};

	ModControllable* toModControllable() override { return this; }
	uint8_t* getModKnobMode() override { return &modKnobMode; }

	void cutAllSound() override;
	void clearRuntimeFXState() override;
	void getThingWithMostReverb(Sound** soundWithMostReverb, ParamManagerForTimeline** paramManagerWithMostReverb,
	                            Kit** kitWithMostReverb, int32_t* highestReverbAmountFound);

	Error readFromFile(Deserializer& reader, Song* song, Clip* clip, int32_t readAutomationUpToPos) override;
	bool writeDataToFile(Serializer& writer, Clip* clipForSavingOutputOnly, Song* song) override;
	[[nodiscard]] deluge::project_compatibility::LocalSaveSchema requiredSaveSchema() const override;
	deluge::fx_routing::Error setRoutingPatch(const deluge::fx_routing::Patch& patch, bool unpublished = false);
	class PreparedRoutingEdit {
	public:
		PreparedRoutingEdit() = default;
		PreparedRoutingEdit(const PreparedRoutingEdit&) = delete;
		PreparedRoutingEdit& operator=(const PreparedRoutingEdit&) = delete;
		~PreparedRoutingEdit();
		bool canCommit() const;
		deluge::fx_routing::Error commit();
	private:
		friend class AudioOutput;
		deluge::fx_routing::Patch patch_{};
		deluge::fx_routing::Plan plan_{};
		deluge::fx_routing::DelayHandoff handoffSlot_{};
		AudioOutput* owner_{};
		Song* song_{};
		Clip* clip_{};
		StereoSample* scratch_{};
		deluge::fx_routing::RoutingState::Storage* storage_{};
		deluge::fx_routing::RoutingRetirement* retirement_{};
		uint32_t rate_{}, generation_{};
		uint64_t identity_{};
		bool handoff_{}, live_{}, rendered_{}, unpublished_{}, activation_{}, enable_{};
	};
	deluge::fx_routing::Error prepareRoutingPatch(const deluge::fx_routing::Patch& patch,
	                                              PreparedRoutingEdit& prepared, bool unpublished = false);
	deluge::fx_routing::Error prepareRoutingActivation(bool enabled, PreparedRoutingEdit& prepared);
	std::span<StereoSample> routingScratch();
	uint32_t routingDelayRateSnapshot();
	void serviceRoutingResources();
	static void reclaimRetiredRoutingResources();
	// Calls that acquire or inspect this pointer must hold audio exclusion. A
	// registry pin protects the owner across yields, never this AudioOutput.
	static deluge::fx_routing::AudioRoutingRegistry& routingOwnerRegistry();
	deluge::fx_routing::AudioRoutingOwner* routingOwnerLocked() const { return routingOwner_; }
	// A null Song attaches an unpublished load target offline; otherwise the
	// caller has already linked this Output into the supplied Song.
	bool attachRoutingOwnerLocked(deluge::fx_routing::AudioRoutingOwner* owner, Song* song = nullptr);
	bool routingOwnerJoinSongLocked(Song* song);
	bool routingOwnerLeaveSongLocked(Song* song);
	void routingOwnerInvalidateMembershipLocked();
	uint32_t routingMembershipSnapshotLocked() const { return routingMembershipEpoch_; }
	bool routingMembershipCurrentLocked(uint32_t epoch, const Song* song) const {
		return epoch != UINT32_MAX && epoch == routingMembershipEpoch_ && !routingMembershipInvalid_
		       && song && routingSong_ == song;
	}
	// Selected-target callers validate and pin under one bounded exclusion. A
	// returned owner must be unpinned under the same exclusion after use.
	static deluge::fx_routing::AudioRoutingOwner* pinSelectedRoutingOwnerLocked(
	    Song* expectedSong, Clip* expectedClip, AudioOutput* expectedOutput, uint64_t expectedIdentity);
	static bool attachSelectedRoutingOwnerLocked(Song* expectedSong, Clip* expectedClip,
	                                             AudioOutput* expectedOutput, uint64_t expectedIdentity, uint32_t expectedMembership,
	                                             deluge::fx_routing::AudioRoutingOwner* owner);
	// Source must be independent of a live Output throughout this call. Result
	// is unpublished; its caller must attach it or discard it after validation.
	static deluge::fx_routing::Error prepareUnpublishedRoutingOwner(
	    const deluge::fx_routing::Patch& detachedPatch, bool enabled,
	    deluge::fx_routing::AudioRoutingOwner*& result);
	// Caller holds a registry pin on owner for the whole call and owns an
	// independent patch. A removed track is detected before every dereference.
	static deluge::fx_routing::Error applyPinnedRoutingPatch(
	    Song* expectedSong, deluge::fx_routing::AudioRoutingOwner& owner,
	    const deluge::fx_routing::Patch& detachedPatch);
	// Caller pins both owners before entry. Copies via a detached snapshot and
	// never publishes a partial edit when source or destination changes.
	static deluge::fx_routing::Error copyPinnedRoutingPatch(
	    Song* expectedSong, deluge::fx_routing::AudioRoutingOwner& source,
	    deluge::fx_routing::AudioRoutingOwner& destination);
	// Caller holds a registry pin for the full call; service may allocate or
	// free and must run outside audio exclusion and the audio callback.
	static void servicePinnedRoutingOwner(deluge::fx_routing::AudioRoutingOwner& owner);
	bool graphPlaybackEnabled() const;
	bool takeOverdubRouting(AudioOutput& source);
	[[gnu::noinline]] bool takeLegacyOverdubRouting(AudioOutput& source);
	deluge::fx_routing::RoutingState fxRouting;
	void deleteBackedUpParamManagers(Song* song) override;
	bool setActiveClip(ModelStackWithTimelineCounter* modelStack,
	                   PgmChangeSend maySendMIDIPGMs = PgmChangeSend::ONCE) override;
	bool isSkippingRendering() override;
	Output* toOutput() override { return this; }
	void getThingWithMostReverb(Sound** soundWithMostReverb, ParamManager** paramManagerWithMostReverb,
	                            GlobalEffectableForClip** globalEffectableWithMostReverb,
	                            int32_t* highestReverbAmountFound) override;

	// A TimelineCounter is required
	void offerReceivedCCToLearnedParams(MIDICable& cable, uint8_t channel, uint8_t ccNumber, uint8_t value,
	                                    ModelStackWithTimelineCounter* modelStack) override {
		ModControllableAudio::offerReceivedCCToLearnedParamsForClip(cable, channel, ccNumber, value, modelStack);
	}
	bool offerReceivedPitchBendToLearnedParams(MIDICable& cable, uint8_t channel, uint8_t data1, uint8_t data2,
	                                           ModelStackWithTimelineCounter* modelStack) override {
		return ModControllableAudio::offerReceivedPitchBendToLearnedParams(cable, channel, data1, data2, modelStack);
	}

	char const* getXMLTag() override { return "audioTrack"; }

	Envelope envelope;
	deluge::fx_routing::AudioRoutingOwner* routingOwner_{};
	Song* routingSong_{};
	uint32_t routingMembershipEpoch_{};
	bool routingMembershipInvalid_{};
	StereoSample* fxRoutingScratch_{};
	deluge::fx_routing::DelayHandoff fxDelayHandoff_{};
	deluge::fx_routing::Transition fxTransition_{};
	deluge::fx_routing::GainRamps fxGainRamps_{};
	const deluge::fx_routing::Plan* fxGainPlan_{};
	uint32_t fxRoutingGeneration_{};
	uint64_t fxIdentity_{};
	bool fxRendered_{};
	deluge::fx_routing::OverdubReservationSlot fxOverdubReserve_{};
	deluge::fx_routing::OverdubReservation* fxConsumedReserve_{};
	deluge::fx_routing::RoutingRetirement* fxRetirement_{};

	int32_t amplitudeLastTime;

	int32_t overrideAmplitudeEnvelopeReleaseRate;

	/// Audio channel used for recording and monitoring.
	AudioInputChannel inputChannel{AudioInputChannel::UNSET};

	/// Only used during loading - index changes as outputs are added/removed and this won't get updated. Pointer stays
	/// accurate through those changes.
	///
	/// int16 so it packs nicely with `echoing` below
	int16_t outputRecordingFromIndex{-1}; // int16 so it fits with the bool and mode

	AudioOutputMode mode{AudioOutputMode::player};

	Output* getOutputRecordingFrom() override { return outputRecordingFrom; }
	void clearRecordingFrom() override { setOutputRecordingFrom(nullptr); }
	// Specific-track recording only makes sense from another audio-capable output, and never from one that (directly or
	// through a chain of tracks) records from us - rendering a cycle recurses until the stack overflows.
	bool canRecordFrom(Output* source) const {
		if (!source || source->type == OutputType::MIDI_OUT || source->type == OutputType::CV) {
			return false;
		}
		// Bounded in case a cycle already exists further along the chain
		Output* link = source;
		for (int32_t depth = 0; link && depth < 256; depth++) {
			if (link == this) {
				return false;
			}
			link = link->getOutputRecordingFrom();
		}
		return true;
	}
	void setOutputRecordingFrom(Output* toRecordfrom) {
		if (toRecordfrom && !canRecordFrom(toRecordfrom)) {
			// Can happen from bad save files or stale UI state.
			toRecordfrom = nullptr;
		}
		releaseMonitoringClaim();
		outputRecordingFrom = toRecordfrom;
		updateMonitoringClaim();
	}

	/// Give up the monitoring duty on outputRecordingFrom, but only if we're the one currently holding it. Several
	/// AudioOutputs can record from the same output (e.g. an overdub cloned from a sampler), and only the monitoring
	/// one suppresses that output's own rendering in the song - clearing another's claim would render it twice.
	void releaseMonitoringClaim() {
		if (outputRecordingFrom && outputRecordingFrom->getOutputRecordingThis() == this) {
			outputRecordingFrom->setRenderingToAudioOutput(false, nullptr);
		}
	}

	/// If we are a SAMPLER or a LOOPER then we're monitoring the audio, so tell the other output that we're in charge
	/// of rendering.
	void updateMonitoringClaim() {
		if (outputRecordingFrom && mode != AudioOutputMode::player) {
			outputRecordingFrom->setRenderingToAudioOutput(true, this);
		}
		else {
			releaseMonitoringClaim();
		}
	}

	ModelStackWithAutoParam* getModelStackWithParam(ModelStackWithTimelineCounter* modelStack, Clip* clip,
	                                                int32_t paramID, deluge::modulation::params::Kind paramKind,
	                                                bool affectEntire, bool useMenuStack) override;
	void scrollAudioOutputMode(int offset) {
		auto modeInt = util::to_underlying(mode);
		modeInt = (modeInt + offset) % kNumAudioOutputModes;

		mode = static_cast<AudioOutputMode>(std::clamp<int>(modeInt, 0, kNumAudioOutputModes - 1));
		// update the output we're recording from on whether we're monitoring
		updateMonitoringClaim();
		renderUIsForOled(); // oled shows the type on the clip screen (including while holding a clip in song view)
		if (display->have7SEG()) {
			const char* type;
			switch (mode) {
			case AudioOutputMode::player:
				type = "PLAY";
				break;
			case AudioOutputMode::sampler:
				type = "SAMP";
				break;
			case AudioOutputMode::looper:
				type = "LOOP";
			}
			display->displayPopup(type);
		}
	}

protected:
	Clip* createNewClipForArrangementRecording(ModelStack* modelStack) override;
	bool wantsToBeginArrangementRecording() override;
	bool willRenderAsOneChannelOnlyWhichWillNeedCopying() override;

	/// returns true for loopers and samplers without a file
	bool modeAllowsMonitoring() const;
	/// Which output to record from. Only valid when inputChannel is AudioInputChannel::SPECIFIC_OUTPUT.
	Output* outputRecordingFrom{nullptr};
};
