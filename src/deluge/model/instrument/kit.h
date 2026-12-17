/*
 * Copyright © 2014-2023 Synthstrom Audible Limited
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
#include "dsp/stereo_sample.h"
#include "model/global_effectable/global_effectable_for_clip.h"
#include "model/instrument/instrument.h"
#include "model/fx_routing/routing_mode.h"
#include "model/song/project_compatibility.h"
#include "storage/local_schema_choke.h"
#include "modulation/arpeggiator.h"
class InstrumentClip;
class Drum;
class Sound;
class SoundDrum;
class NoteRow;
class GateDrum;
namespace deluge::fx_routing { struct Patch; class AudioRoutingOwner; class AudioRoutingRegistry; class KitBusTarget; }
class ModelStack;
class ModelStackWithNoteRow;
enum class MIDIMatchType;
class Kit final : public Instrument, public GlobalEffectableForClip {
public:
	Kit();

	ArpeggiatorForKit arpeggiator;
	ArpeggiatorSettings defaultArpSettings;

	Drum* getNextDrum(Drum* fromSoundSource);
	Drum* getPrevDrum(Drum* fromSoundSource);
	bool writeDataToFile(Serializer& writer, Clip* clipForSavingOutputOnly, Song* song) override;
	size_t requiredSaveScratchBytes() const override;
	size_t requiredSaveScratchAlignment() const override;
	bool writeDataToFileWithSaveScratch(Serializer& writer, Clip* clip, Song* song,
	                                   deluge::storage::SaveScratch* scratch) override;
	[[nodiscard]] deluge::project_compatibility::LocalSaveSchema requiredSaveSchema() const override;
	void addDrum(Drum* newDrum);
	Error readFromFile(Deserializer& reader, Song* song, Clip* clip, int32_t readAutomationUpToPos) override;
	bool joinKitRoutingLocked(Song* song);
	bool leaveKitRoutingLocked(Song* song);
	void invalidateKitRoutingMembershipLocked();
	static void serviceKitRoutingRetirements();
	static deluge::fx_routing::AudioRoutingRegistry& kitRoutingOwnerRegistry();
	deluge::fx_routing::AudioRoutingOwner* kitRoutingOwnerLocked() const { return draftBusOwner_; }
	uint32_t kitRoutingMembershipSnapshotLocked() const { return kitRoutingEpoch_; }
	bool kitRoutingMembershipCurrentLocked(uint32_t epoch, Song* song) const {
		return !kitRoutingMembershipInvalid_ && epoch != UINT32_MAX && epoch == kitRoutingEpoch_
		       && song && song == kitRoutingSong_;
	}
	uint32_t kitRoutingDelayRateSnapshot(Song* song);
	Drum* getFirstUnassignedDrum(InstrumentClip* clip);
	~Kit() override;
	int32_t getDrumIndex(Drum* drum);
	Drum* getDrumFromIndex(int32_t index);
	Drum* getDrumFromIndexAllowNull(int32_t index);

	Error loadAllAudioFiles(bool mayActuallyReadFiles) override;
	void cutAllSound() override;
	void renderOutput(ModelStack* modelStack, std::span<StereoSample> buffer, int32_t* reverbBuffer,
	                  int32_t reverbAmountAdjust, int32_t sideChainHitPending, bool shouldLimitDelayFeedback,
	                  bool isClipActive) override;

	void offerReceivedCC(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                     uint8_t channel, uint8_t ccNumber, uint8_t value, bool* doingMidiThru) override;
	void receivedCCForKit(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                      MIDIMatchType match, uint8_t channel, uint8_t ccNumber, uint8_t value, bool* doingMidiThru,
	                      Clip* clip);
	void offerReceivedCCToModControllable(MIDICable& cable, uint8_t channel, uint8_t ccNumber, uint8_t value,
	                                      ModelStackWithTimelineCounter* modelStack);
	void offerReceivedCCToLearnedParams(MIDICable& cable, uint8_t channel, uint8_t ccNumber, uint8_t value,
	                                    ModelStackWithTimelineCounter* modelStack) override;

	void offerReceivedPitchBend(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                            uint8_t channel, uint8_t data1, uint8_t data2, bool* doingMidiThru) override;
	void receivedPitchBendForDrum(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, Drum* thisDrum,
	                              uint8_t data1, uint8_t data2, MIDIMatchType match, uint8_t channel,
	                              bool* doingMidiThru);
	void receivedPitchBendForKit(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                             MIDIMatchType match, uint8_t channel, uint8_t data1, uint8_t data2,
	                             bool* doingMidiThru);
	bool offerReceivedPitchBendToLearnedParams(MIDICable& cable, uint8_t channel, uint8_t data1, uint8_t data2,
	                                           ModelStackWithTimelineCounter* modelStack) override;

	// drums don't receive other CCs
	void receivedMPEYForDrum(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, Drum* thisDrum,
	                         MIDIMatchType match, uint8_t channel, uint8_t value);

	void offerReceivedAftertouch(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                             int32_t channel, int32_t value, int32_t noteCode, bool* doingMidiThru) override;

	void receivedAftertouchForDrum(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, Drum* thisDrum,
	                               MIDIMatchType match, uint8_t channel, uint8_t value);

	void receivedAftertouchForKit(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable,
	                              MIDIMatchType match, int32_t channel, int32_t value, int32_t noteCode,
	                              bool* doingMidiThru);

	void offerReceivedNote(ModelStackWithTimelineCounter* modelStackWithTimelineCounter, MIDICable& cable, bool on,
	                       int32_t channel, int32_t note, int32_t velocity, bool shouldRecordNotes,
	                       bool* doingMidiThru) override;
	void receivedNoteForDrum(ModelStackWithTimelineCounter* modelStack, MIDICable& cable, bool on, int32_t channel,
	                         int32_t note, int32_t velocity, bool shouldRecordNotes, bool* doingMidiThru,
	                         Drum* thisDrum);
	void receivedNoteForKit(ModelStackWithTimelineCounter* modelStack, MIDICable& cable, bool on, int32_t channel,
	                        int32_t note, int32_t velocity, bool shouldRecordNotes, bool* doingMidiThru,
	                        InstrumentClip* clip);

	void processParamFromInputMIDIChannel(int32_t cc, int32_t newValue,
	                                      ModelStackWithTimelineCounter* modelStack) override {}

	void beenEdited(bool shouldMoveToEmptySlot = true) override;
	void resyncLFOs(bool reset_state = false) override;
	void removeDrumFromKitArpeggiator(int32_t drumIndex);
	void removeDrum(Drum* drum);
	ModControllable* toModControllable() override;
	Drum* getDrumFromName(std::string_view name, bool onlyIfNoNoteRow = false);
	Error makeDrumNameUnique(String* name, int32_t startAtNumber);
	bool setActiveClip(ModelStackWithTimelineCounter* modelStack, PgmChangeSend maySendMIDIPGMs) override;
	void setupPatching(ModelStackWithTimelineCounter* modelStack) override;
	void compensateInstrumentVolumeForResonance(ParamManagerForTimeline* paramManager, Song* song);
	void deleteBackedUpParamManagers(Song* song) override;
	void prepareForHibernationOrDeletion() override;
	int32_t doTickForwardForArp(ModelStack* modelStack, int32_t currentPos) override;
	void loadCrucialAudioFilesOnly() override;
	GateDrum* getGateDrumForChannel(int32_t gateChannel);
	void resetDrumTempValues();
	void setupWithoutActiveClip(ModelStack* modelStack) override;
	void getThingWithMostReverb(Sound** soundWithMostReverb, ParamManager** paramManagerWithMostReverb,
	                            GlobalEffectableForClip** globalEffectableWithMostReverb,
	                            int32_t* highestReverbAmountFound) override;
	uint8_t* getModKnobMode() override { return &modKnobMode; }
	Output* toOutput() override { return this; }

	bool isNoteRowStillAuditioningAsLinearRecordingEnded(NoteRow* noteRow) override;
	bool allowNoteTails(NoteRow* noteRow);
	void stopAnyAuditioning(ModelStack* modelStack) override;
	bool isAnyAuditioningHappening() override;
	void beginAuditioningforDrum(ModelStackWithNoteRow* modelStack, Drum* drum, int32_t velocity,
	                             int16_t const* mpeValues, int32_t fromMIDIChannel = MIDI_CHANNEL_NONE);
	void endAuditioningForDrum(ModelStackWithNoteRow* modelStack, Drum* drum, int32_t velocity = kDefaultLiftValue);
	bool beginDirectSoundDrumAudition(ModelStackWithNoteRow* modelStack, SoundDrum* drum, int32_t velocity,
	                                  int16_t const* mpeValues);
	void endDirectSoundDrumAudition(Song* song, SoundDrum* expectedDrum = nullptr);
	bool isDirectSoundDrumAuditionActive(const SoundDrum* drum) const { return directlyAuditionedSoundDrum == drum; }
	void offerBendRangeUpdate(ModelStack* modelStack, MIDICable& cable, int32_t channelOrZone, int32_t whichBendRange,
	                          int32_t bendSemitones) override;

	bool renderGlobalEffectableForClip(ModelStackWithTimelineCounter* modelStack,
	                                   std::span<StereoSample> globalEffectableBuffer, int32_t* bufferToTransferTo,
	                                   int32_t* reverbBuffer, int32_t reverbAmountAdjust, int32_t sideChainHitPending,
	                                   bool shouldLimitDelayFeedback, bool isClipActive, int32_t pitchAdjust,
	                                   int32_t amplitudeAtStart, int32_t amplitudeAtEnd) override;

	char const* getXMLTag() override { return "kit"; }

	Drum* firstDrum;
	Drum* selectedDrum;

	OrderedResizeableArrayWith32bitKey drumsWithRenderingActive;

	ModelStackWithAutoParam* getModelStackWithParam(ModelStackWithTimelineCounter* modelStack, Clip* clip,
	                                                int32_t paramID, deluge::modulation::params::Kind paramKind,
	                                                bool affectEntire, bool useMenuStack) override;
	ModelStackWithAutoParam* getModelStackWithParamForKit(ModelStackWithTimelineCounter* modelStack, Clip* clip,
	                                                      int32_t paramID, deluge::modulation::params::Kind paramKind,
	                                                      bool useMenuStack);
	ModelStackWithAutoParam* getModelStackWithParamForKitRow(ModelStackWithTimelineCounter* modelStack, Clip* clip,
	                                                         int32_t paramID,
	                                                         deluge::modulation::params::Kind paramKind,
	                                                         bool useMenuStack);

	Drum* getDrumFromNoteCode(InstrumentClip* clip, int32_t noteCode);

	void noteOnPreKitArp(ModelStackWithThreeMainThings* modelStack, Drum* drum, uint8_t velocity,
	                     int16_t const* mpeValues, int32_t fromMIDIChannel = MIDI_CHANNEL_NONE,
	                     uint32_t sampleSyncLength = 0, int32_t ticksLate = 0, uint32_t samplesLate = 0);
	void noteOffPreKitArp(ModelStackWithThreeMainThings* modelStack, Drum* drum, int32_t velocity = kDefaultLiftValue);

protected:
	bool isKit() override { return true; }

private:
	friend class deluge::fx_routing::KitBusTarget;
	deluge::fx_routing::AudioRoutingOwner* draftBusOwner_ = nullptr;
	Song* kitRoutingSong_ = nullptr;
	uint32_t kitRoutingEpoch_ = 0;
	bool kitRoutingMembershipInvalid_ = false;
	Error readDrumFromFile(Deserializer& reader, Song* song, Clip* clip, DrumType drumType,
	                       int32_t readAutomationUpToPos);
	void writeDrumToFile(Serializer& writer, Drum* thisDrum, ParamManager* paramManagerForDrum, bool savingSong,
	                     int32_t* selectedDrumIndex, int32_t* drumIndex, Song* song, deluge::storage::SaveScratch* scratch);
	void removeDrumFromLinkedList(Drum* drum);
	void drumRemoved(Drum* drum);
	void possiblySetSelectedDrumAndRefreshUI(Drum* thisDrum);
	void releaseChokeGroupBeforeImmediateStart(ModelStackWithThreeMainThings* modelStack, SoundDrum* triggeredDrum);

	// Kit Arp
	void setupAndRenderArpPreOutput(ModelStackWithTimelineCounter* modelStackWithTimelineCounter,
	                                ParamManager* paramManager, std::span<StereoSample> output);
	ArpeggiatorSettings* getArpSettings(InstrumentClip* clip = nullptr);
	void renderNonAudioArpPostOutput(std::span<StereoSample> output);

	SoundDrum* directlyAuditionedSoundDrum = nullptr;
	InstrumentClip* directSoundDrumAuditionClip = nullptr;
};
