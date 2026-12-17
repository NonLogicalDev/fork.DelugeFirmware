// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/consequence/consequence.h"
#include "processing/audio_output.h"

class AudioOutput;
class Output;
class Sound;
class Song;
namespace deluge::fx_routing { class AudioRoutingOwner; class SoundRoutingOwner; }

class ConsequenceFxRouting final : public Consequence {
public:
	struct PresetValues {
		virtual bool ready(bool redo) const = 0;
		virtual bool currentLocked() const = 0;
		virtual void publish(bool redo) = 0;
		virtual void destroy() = 0;
	};
	PresetValues* preset{};
	void publishPresetValues(TimeType time) { if (preset) preset->publish(time == AFTER); }
	// The caller holds a registry pin on owner across this constructor; a valid
	// consequence takes its own pin until action history releases it.
	ConsequenceFxRouting(Song* song, deluge::fx_routing::AudioRoutingOwner* owner,
	                     const deluge::fx_routing::Patch& before, const deluge::fx_routing::Patch& after, bool kitBus = false);
	ConsequenceFxRouting(Song* song, Output* output, Sound* sound, deluge::fx_routing::SoundRoutingOwner* owner,
	                     const deluge::fx_routing::Patch& before, const deluge::fx_routing::Patch& after);
	~ConsequenceFxRouting() override;
	// Only consecutive encoder turns on the same cable share a nonzero gesture.
	uint32_t gainGesture{};
	bool valid() const { return instrumentOutput_ ? soundOwner_ != nullptr : audioOwner_ != nullptr; }
	Error prepareReversion(TimeType time);
	// Commit under audio exclusion; discard outside it, whether commit succeeds or fails.
	Error commitPreparedReversionLocked();
	void discardPreparedReversion();
	Error revert(TimeType time, ModelStack* modelStack) override;
	void setAfter(const deluge::fx_routing::Patch& after);
	// The identity array lives in the Action's Clip-state allocation.
	void setClipIdentities(const uint32_t* identities, uint32_t count) {
		clipIdentities_ = identities;
		clipIdentityCount_ = count;
	}
	const uint32_t* clipIdentities() const { return clipIdentities_; }
	uint32_t clipIdentityCount() const { return clipIdentityCount_; }
	void setInitialEpochs(uint32_t clips, uint32_t history) { initialClipEpoch_ = clips; initialHistoryEpoch_ = history; }
	uint32_t initialClipEpoch() const { return initialClipEpoch_; }
	uint32_t initialHistoryEpoch() const { return initialHistoryEpoch_; }
	Song* song() const { return song_; }

private:
	struct PreparedReversion;
	PreparedReversion* preparedReversion_{};
	bool preparingReversion_{};
	Song* song_;
	deluge::fx_routing::AudioRoutingOwner* audioOwner_{};
	bool kitBus_{};
	Output* instrumentOutput_{};
	Sound* sound_{};
	deluge::fx_routing::SoundRoutingOwner* soundOwner_{};
	deluge::fx_routing::Patch before_, after_;
	const uint32_t* clipIdentities_{};
	uint32_t clipIdentityCount_{};
	uint32_t initialClipEpoch_{};
	uint32_t initialHistoryEpoch_{};
	bool isPrepared_{};
};
