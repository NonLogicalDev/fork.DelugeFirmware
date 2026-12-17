#include "model/consequence/consequence_fx_routing.h"
#include "model/instrument/kit.h"
#include "model/song/song.h"
#include "memory/general_memory_allocator.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "processing/sound/sound_drum.h"
#include "processing/sound/sound_instrument.h"
#include <cassert>
#include <new>

Song* currentSong{};
bool fxUndoAllocationFails{};
Kit* kitToRemoveFrom{};
deluge::fx_routing::SoundRoutingOwner* ownerToRetire{};
Song* songToRemoveAudioFrom{};
AudioOutput* audioToRemove{};
deluge::fx_routing::AudioRoutingOwner* audioOwnerToChange{};
static deluge::fx_routing::AudioRoutingRegistry audioRegistry;
struct PresetProbe final : ConsequenceFxRouting::PresetValues {
	bool available{}, current{}, expectRedo{}, destroyed{};
	int published{};
	bool ready(bool redo) const override {
		assert(!fxUndoCriticalDepth && redo == expectRedo);
		return available;
	}
	bool currentLocked() const override {
		assert(fxUndoCriticalDepth);
		return current;
	}
	void publish(bool redo) override {
		assert(!fxUndoCriticalDepth && redo == expectRedo);
		++published;
	}
	void destroy() override {
		assert(!destroyed);
		destroyed = true;
	}
};

deluge::fx_routing::AudioRoutingRegistry& AudioOutput::routingOwnerRegistry() { return audioRegistry; }
uint32_t AudioOutput::routingDelayRateSnapshot() const {
	assert(fxUndoCriticalDepth > 0);
	if (removed) ++fxAccessesAfterRemoval;
	return owner->rate;
}
void removeDrumDuringAllocation() { kitToRemoveFrom->firstDrum = nullptr; ownerToRetire->retired = true; }
void removeAudioDuringAllocation() {
	songToRemoveAudioFrom->firstOutput = nullptr;
	audioToRemove->removed = true;
	audioOwnerToChange->retired = true;
	audioOwnerToChange->target = nullptr;
	++audioOwnerToChange->membership;
}
void armAudioRemoval() { fxUndoDuringAllocation = removeAudioDuringAllocation; }
void failNextAudioAllocation() { fxUndoDuringAllocation = [] { fxUndoAllocationFails = true; }; }
void unlinkAndReaddAudio() {
	audioOwnerToChange->song = nullptr;
	++audioOwnerToChange->membership;
	audioOwnerToChange->song = songToRemoveAudioFrom;
	++audioOwnerToChange->membership;
}

int main() {
	using deluge::fx_routing::Patch;
	auto commit = [](ConsequenceFxRouting& consequence, TimeType time) {
		ENTER_CRITICAL_SECTION();
		assert(consequence.commitPreparedReversionLocked() == Error::NONE);
		EXIT_CRITICAL_SECTION();
		consequence.publishPresetValues(time);
		consequence.discardPreparedReversion();
		assert(consequence.revert(time, nullptr) == Error::NONE);
	};
	Song song;
	currentSong = &song;
	Patch before{}, after{};
	before.cableCount = 1;
	after.cableCount = 3;
	namespace fx = deluge::fx_routing;
	after.modules[after.moduleCount++] = {.id = 256, .type = fx::ModuleType::Lfo, .page = 2,
	                                     .runtimeIdentity = 41, .lfoRate = 123456, .lfoShape = 3};
	after.cables[2] = {{256, fx::Port::ControlOutput}, {fx::kEqualizerId, fx::Port::EqualizerBass}, -37, false};
	AudioOutput audio;
	audio.fxIdentity_ = 42;
	deluge::fx_routing::AudioRoutingOwner audioOwner;
	audioOwner.current = 3;
	audioOwner.target = &audio;
	audioOwner.song = &song;
	audio.owner = &audioOwner;
	song.firstOutput = &audio;
	{
		ENTER_CRITICAL_SECTION();
		assert(audioRegistry.pinLocked(audioOwner)); // The constructor's caller keeps the owner alive.
		EXIT_CRITICAL_SECTION();
		ConsequenceFxRouting audioUndo(&song, &audioOwner, before, after);
		ENTER_CRITICAL_SECTION();
		assert(audioRegistry.unpinLocked(audioOwner));
		EXIT_CRITICAL_SECTION();
		assert(audioUndo.valid() && audioOwner.pins == 1);
		assert(audioUndo.prepareReversion(BEFORE) == Error::NONE && audioOwner.current == 3);
		commit(audioUndo, BEFORE);
		assert(audioOwner.committedPatch.moduleCount == 0);
		assert(audioOwner.current == 1);
		assert(audioUndo.prepareReversion(AFTER) == Error::NONE && audioOwner.current == 1);
		commit(audioUndo, AFTER);
		const auto& recalled = audioOwner.committedPatch;
		assert(recalled.moduleCount == 1 && recalled.modules[0].runtimeIdentity == 41);
		assert(recalled.modules[0].lfoRate == 123456 && recalled.modules[0].lfoShape == 3);
		assert(recalled.cables[2].from == after.cables[2].from && recalled.cables[2].to == after.cables[2].to);
		assert(recalled.cables[2].gainMilliDb == -37);
		assert(audioOwner.current == 3);
		audio.mode = deluge::fx_routing::RoutingMode::FixedChain;
		assert(audioUndo.prepareReversion(BEFORE) == Error::NONE && audioOwner.current == 3);
		commit(audioUndo, BEFORE);
		assert(audioOwner.current == 1);
		assert(audioUndo.prepareReversion(AFTER) == Error::NONE && audioOwner.current == 1);
		audio.mode = deluge::fx_routing::RoutingMode::Graph;
		ENTER_CRITICAL_SECTION();
		assert(audioUndo.commitPreparedReversionLocked() == Error::BUG && audioOwner.current == 1);
		EXIT_CRITICAL_SECTION();
		audioUndo.discardPreparedReversion();
		assert(audioUndo.prepareReversion(AFTER) == Error::NONE);
		commit(audioUndo, AFTER);
		assert(audioOwner.current == 3);
		alignas(ConsequenceFxRouting) unsigned char audioStorage[sizeof(ConsequenceFxRouting)];
		Consequence* base = new (audioStorage) ConsequenceFxRouting(&song, &audioOwner, before, after);
		assert(audioOwner.pins == 2);
		base->~Consequence();
		assert(audioOwner.pins == 1);
		fxUndoAllocationFails = true;
		assert(audioUndo.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM && audioOwner.current == 3);
		fxUndoAllocationFails = false;
		fxUndoDuringAllocation = failNextAudioAllocation;
		assert(audioUndo.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM && audioOwner.current == 3);
		fxUndoAllocationFails = false;
		Song anotherSong;
		currentSong = &anotherSong;
		assert(audioUndo.prepareReversion(BEFORE) == Error::BUG && audioOwner.current == 3);
		currentSong = &song;
		audioOwner.song = nullptr;
		++audioOwner.membership;
		assert(audioUndo.prepareReversion(BEFORE) == Error::BUG && audioOwner.current == 3);
		audioOwner.song = &song;
		++audioOwner.membership;
		songToRemoveAudioFrom = &song;
		audioToRemove = &audio;
		audioOwnerToChange = &audioOwner;
		fxUndoDuringAllocation = unlinkAndReaddAudio;
		assert(audioUndo.prepareReversion(BEFORE) == Error::BUG && audioOwner.current == 3);
		assert(audioUndo.prepareReversion(BEFORE) == Error::NONE && audioOwner.current == 3);
		commit(audioUndo, BEFORE);
		assert(audioOwner.current == 1);
		assert(audioUndo.prepareReversion(AFTER) == Error::NONE && audioOwner.current == 1);
		commit(audioUndo, AFTER);
		assert(audioOwner.current == 3);
		fxUndoDuringAllocation = armAudioRemoval; // Retire during the edit's second allocation.
		assert(audioUndo.prepareReversion(BEFORE) == Error::BUG && audioOwner.current == 3);
		assert(audioOwner.pins == 1 && fxAccessesAfterRemoval == 0);
		// A new Output/owner at the same address cannot revive this old action.
		deluge::fx_routing::AudioRoutingOwner replacement;
		replacement.target = &audio;
		replacement.song = &song;
		audio.owner = &replacement;
		audio.removed = false;
		song.firstOutput = &audio;
		assert(audioUndo.prepareReversion(BEFORE) == Error::BUG && replacement.current == 0);
	}
	assert(audioOwner.pins == 0 && fxUndoCriticalDepth == 0);
	{
		alignas(AudioOutput) unsigned char outputStorage[sizeof(AudioOutput)];
		auto* formerOutput = new (outputStorage) AudioOutput;
		deluge::fx_routing::AudioRoutingOwner formerOwner, replacementOwner;
		formerOutput->owner = &formerOwner;
		formerOwner.target = formerOutput;
		formerOwner.song = &song;
		ENTER_CRITICAL_SECTION();
		assert(audioRegistry.pinLocked(formerOwner));
		EXIT_CRITICAL_SECTION();
		ConsequenceFxRouting formerAction(&song, &formerOwner, before, after);
		ENTER_CRITICAL_SECTION();
		assert(audioRegistry.unpinLocked(formerOwner));
		formerOwner.retired = true;
		formerOwner.target = nullptr;
		++formerOwner.membership;
		EXIT_CRITICAL_SECTION();
		formerOutput->~AudioOutput();
		auto* replacementOutput = new (outputStorage) AudioOutput;
		replacementOutput->owner = &replacementOwner;
		replacementOwner.target = replacementOutput;
		replacementOwner.song = &song;
		song.firstOutput = replacementOutput;
		assert(formerAction.prepareReversion(BEFORE) == Error::BUG && replacementOwner.current == 0);
		replacementOutput->~AudioOutput();
	}
	SoundInstrument synth;
	deluge::fx_routing::SoundRoutingOwner owner;
	owner.identityValue = 77;
	owner.current = 3;
	synth.owner = &owner;
	song.firstOutput = &synth;
	ConsequenceFxRouting synthUndo(&song, &synth, &synth, &owner, before, after);
	assert(synthUndo.prepareReversion(BEFORE) == Error::NONE && owner.current == 3);
	commit(synthUndo, BEFORE);
	assert(owner.current == 1);
	assert(synthUndo.prepareReversion(AFTER) == Error::NONE && owner.current == 1);
	commit(synthUndo, AFTER);
	assert(owner.current == 3);
	synth.mode = deluge::fx_routing::RoutingMode::FixedChain;
	assert(synthUndo.prepareReversion(BEFORE) == Error::NONE && owner.current == 3);
	commit(synthUndo, BEFORE);
	assert(owner.current == 1);
	assert(synthUndo.prepareReversion(AFTER) == Error::NONE && owner.current == 1);
	synth.mode = deluge::fx_routing::RoutingMode::Graph;
	ENTER_CRITICAL_SECTION();
	assert(synthUndo.commitPreparedReversionLocked() == Error::BUG && owner.current == 1);
	EXIT_CRITICAL_SECTION();
	synthUndo.discardPreparedReversion();
	assert(synthUndo.prepareReversion(AFTER) == Error::NONE);
	commit(synthUndo, AFTER);
	assert(owner.current == 3);
	owner.refuseCommit = true;
	assert(synthUndo.prepareReversion(BEFORE) == Error::NONE && owner.current == 3);
	ENTER_CRITICAL_SECTION();
	assert(synthUndo.commitPreparedReversionLocked() == Error::BUG && owner.current == 3);
	EXIT_CRITICAL_SECTION();
	synthUndo.discardPreparedReversion();
	owner.refuseCommit = false;
	owner.retired = true;
	assert(synthUndo.prepareReversion(BEFORE) == Error::BUG && owner.current == 3);
	Kit kit;
	// A Kit bus preset owns both the routing patch and its parameter values.
	// A refusal at either phase must leave both unchanged and release the edit pin.
	song.firstOutput = &kit;
	deluge::fx_routing::AudioRoutingOwner bus;
	bus.target = &kit;
	bus.song = &song;
	bus.current = 3;
	kit.bus = &bus;
	PresetProbe values;
	{
		auto& registry = Kit::kitRoutingOwnerRegistry();
		ENTER_CRITICAL_SECTION();
		assert(registry.pinLocked(bus));
		EXIT_CRITICAL_SECTION();
		ConsequenceFxRouting busUndo(&song, &bus, before, after, true);
		ENTER_CRITICAL_SECTION();
		assert(registry.unpinLocked(bus));
		EXIT_CRITICAL_SECTION();
		busUndo.preset = &values;
		assert(busUndo.valid() && bus.pins == 1);
		assert(busUndo.prepareReversion(BEFORE) == Error::BUG);
		assert(bus.current == 3 && values.published == 0 && bus.pins == 1);
		values.available = true;
		assert(busUndo.prepareReversion(BEFORE) == Error::NONE);
		ENTER_CRITICAL_SECTION();
		assert(busUndo.commitPreparedReversionLocked() == Error::BUG);
		EXIT_CRITICAL_SECTION();
		busUndo.discardPreparedReversion();
		assert(bus.current == 3 && values.published == 0 && bus.pins == 1);
		values.current = true;
		assert(busUndo.prepareReversion(BEFORE) == Error::NONE);
		commit(busUndo, BEFORE);
		assert(bus.current == 1 && values.published == 1);
		values.expectRedo = true;
		assert(busUndo.prepareReversion(AFTER) == Error::NONE);
		commit(busUndo, AFTER);
		assert(bus.current == 3 && values.published == 2);
	}
	assert(values.destroyed && !bus.pins && !fxUndoCriticalDepth);
	SoundDrum drum;
	owner.retired = false;
	owner.identityValue = 23;
	drum.owner = &owner;
	kit.firstDrum = &drum;
	ConsequenceFxRouting kitUndo(&song, &kit, &drum, &owner, before, after);
	assert(kitUndo.prepareReversion(BEFORE) == Error::NONE && owner.current == 3);
	commit(kitUndo, BEFORE);
	assert(owner.current == 1);
	kit.firstDrum = nullptr;
	owner.retired = true;
	assert(kitUndo.prepareReversion(AFTER) == Error::BUG && owner.current == 1);
	kit.firstDrum = &drum;
	owner.retired = true;
	assert(kitUndo.prepareReversion(AFTER) == Error::BUG && owner.current == 1);
	owner.retired = false;
	kitToRemoveFrom = &kit;
	ownerToRetire = &owner;
	fxUndoDuringAllocation = removeDrumDuringAllocation;
	assert(kitUndo.prepareReversion(AFTER) == Error::BUG && owner.current == 1);
	assert(!kit.firstDrum);
	owner.retired = false;
	const int pinsBefore = owner.actionPins;
	alignas(ConsequenceFxRouting) unsigned char storage[sizeof(ConsequenceFxRouting)];
	Consequence* base = new (storage) ConsequenceFxRouting(&song, &kit, &drum, &owner, before, after);
	assert(owner.actionPins == pinsBefore + 1);
	base->~Consequence(); // Action destroys through the virtual base destructor.
	assert(owner.actionPins == pinsBefore);
}
