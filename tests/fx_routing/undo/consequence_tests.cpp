#include "CppUTest/TestHarness.h"
#include "model/consequence/consequence_fx_routing.h"
#include "model/song/song.h"
#include "model/instrument/kit.h"
#include "processing/sound/sound_drum.h"
#include "processing/sound/sound_instrument.h"

Song* currentSong{};
bool fxUndoAllocationFails{};
using deluge::fx_routing::Patch;

TEST_GROUP(FxRoutingUndoConsequence) {
	Song song{};
	AudioOutput output{};
	void setup() override { currentSong = &song; output.fxIdentity_ = 42; song.firstOutput = &output; fxUndoAllocationFails = false; }
	void teardown() override { currentSong = nullptr; }
};

TEST(FxRoutingUndoConsequence, PrepareAndRevertApplyBothDirections) {
	Patch before{}, after{}; before.cableCount = 1; after.cableCount = 3;
	output.current = 3;
	ConsequenceFxRouting c(&song, &output, before, after);
	CHECK(c.prepareReversion(BEFORE) == Error::NONE);
	CHECK_EQUAL(1, output.current);
	CHECK(c.revert(BEFORE, nullptr) == Error::NONE);
	CHECK(c.prepareReversion(AFTER) == Error::NONE);
	CHECK_EQUAL(3, output.current);
	CHECK(c.revert(AFTER, nullptr) == Error::NONE);
}

TEST(FxRoutingUndoConsequence, RefusalDoesNotChangeRoute) {
	Patch before{}, after{}; before.cableCount = 1; after.cableCount = 3;
	output.current = 3;
	ConsequenceFxRouting c(&song, &output, before, after);
	output.refusePrepare = true;
	CHECK(c.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM);
	CHECK_EQUAL(3, output.current);
	output.refusePrepare = false;
	output.refuseCommit = true;
	CHECK(c.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM);
	CHECK_EQUAL(3, output.current);
	output.refuseCommit = false;
	fxUndoAllocationFails = true;
	CHECK(c.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM);
	CHECK_EQUAL(3, output.current);
	CHECK(c.revert(BEFORE, nullptr) == Error::BUG);
}

TEST(FxRoutingUndoConsequence, RejectsDeletedReusedAndWrongSongTargets) {
	Patch p{};
	ConsequenceFxRouting c(&song, &output, p, p);
	song.firstOutput = nullptr;
	CHECK(c.prepareReversion(BEFORE) == Error::BUG);
	CHECK_EQUAL(0, output.prepareCalls);
	song.firstOutput = &output;
	output.fxIdentity_ = 43; // Same address, different output instance.
	CHECK(c.prepareReversion(BEFORE) == Error::BUG);
	CHECK_EQUAL(0, output.prepareCalls);
	Song another{}; currentSong = &another;
	CHECK(c.prepareReversion(BEFORE) == Error::BUG);
}

TEST(FxRoutingUndoConsequence, SynthRouteUndoAndRedoUseItsIndependentOwner) {
	SoundInstrument synth;
	deluge::fx_routing::SoundRoutingOwner owner;
	owner.identityValue = 77; owner.current = 3; synth.owner = &owner;
	song.firstOutput = &synth;
	Patch before{}, after{}; before.cableCount = 1; after.cableCount = 3;
	ConsequenceFxRouting c(&song, &synth, &synth, &owner, before, after);
	CHECK(c.prepareReversion(BEFORE) == Error::NONE);
	CHECK_EQUAL(1, owner.current);
	CHECK(c.revert(BEFORE, nullptr) == Error::NONE);
	CHECK(c.prepareReversion(AFTER) == Error::NONE);
	CHECK_EQUAL(3, owner.current);
	CHECK(c.revert(AFTER, nullptr) == Error::NONE);
	owner.refusePrepare = true;
	CHECK(c.prepareReversion(BEFORE) == Error::INSUFFICIENT_RAM);
	CHECK_EQUAL(3, owner.current);
	owner.refusePrepare = false;
	owner.retired = true;
	CHECK(c.prepareReversion(BEFORE) == Error::BUG);
	CHECK_EQUAL(3, owner.current);
}

TEST(FxRoutingUndoConsequence, KitRouteRejectsRemovedOrReplacedSoundDrum) {
	Kit kit;
	SoundDrum drum;
	deluge::fx_routing::SoundRoutingOwner owner;
	owner.identityValue = 23; owner.current = 4; drum.owner = &owner;
	kit.firstDrum = &drum; song.firstOutput = &kit;
	Patch before{}, after{}; before.cableCount = 2; after.cableCount = 4;
	ConsequenceFxRouting c(&song, &kit, &drum, &owner, before, after);
	CHECK(c.prepareReversion(BEFORE) == Error::NONE);
	CHECK_EQUAL(2, owner.current);
	CHECK(c.revert(BEFORE, nullptr) == Error::NONE);
	kit.firstDrum = nullptr;
	owner.retired = true;
	CHECK(c.prepareReversion(AFTER) == Error::BUG);
	CHECK_EQUAL(2, owner.current);
	kit.firstDrum = &drum;
	owner.retired = true;
	CHECK(c.prepareReversion(AFTER) == Error::BUG);
	CHECK_EQUAL(2, owner.current);
}
