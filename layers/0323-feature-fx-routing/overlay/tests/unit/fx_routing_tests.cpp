#include "CppUTest/TestHarness.h"
#include "model/fx_routing/compile.h"
#include "model/fx_routing/routing_state.h"
#include <algorithm>
#include <cstdint>
#include <utility>

using namespace deluge::fx_routing;

static Patch fixture() {
	Patch p{};
	p.moduleCount = 4;
	p.modules = {{{1, ModuleType::Input}, {2, ModuleType::Equalizer}, {3, ModuleType::Delay}, {4, ModuleType::Output}}};
	return p;
}
static void cable(Patch& p, uint16_t src, Port port, uint16_t dst, int32_t gain = 0, bool mute = false) {
	CHECK(p.cableCount < kMaxCables);
	p.cables[p.cableCount++] = {{src, port}, {dst, Port::Input}, gain, mute};
}
static bool equivalent(const Plan& a, const Plan& b) {
	if (a.count != b.count || a.buffers != b.buffers || a.defaultRoute != b.defaultRoute
	    || a.legacyModFxAtInput != b.legacyModFxAtInput || a.explicitReverb != b.explicitReverb
	    || a.explicitPreFX != b.explicitPreFX || a.legacyPreFXAtInput != b.legacyPreFXAtInput
	    || a.legacyPreFXWithBusModFX != b.legacyPreFXWithBusModFX
	    || a.legacySoundAtInput != b.legacySoundAtInput || a.reads != b.reads)
		return false;
	for (int i = 0; i < a.count; ++i) {
		auto& x = a.instructions[i];
		auto& y = b.instructions[i];
		if (x.op != y.op || x.input != y.input || x.output != y.output || x.wet != y.wet || x.moduleId != y.moduleId
		    || !(x.source == y.source) || !(x.destination == y.destination) || x.muted != y.muted
		    || x.gainQ27 != y.gainQ27)
			return false;
	}
	return true;
}
static int runPlan(const Plan& p) {
	int buffers[kMaxBuffers]{};
	buffers[0] = 100;
	for (int i = 0; i < p.count; ++i) {
		auto x = p.instructions[i];
		switch (x.op) {
		case Op::Clear:
			buffers[x.output] = 0;
			break;
		case Op::Add:
			if (!x.muted)
				buffers[x.output] += buffers[x.input];
			break;
		case Op::Equalize:
			buffers[x.input] = 0;
			buffers[x.output] = 0;
			break; // deliberately destructive
		case Op::Delay:
			buffers[x.output] = buffers[x.input] + 10;
			buffers[x.wet] = 10;
			break;
		case Op::Stutter:
		case Op::ModFX:
			buffers[x.output] = buffers[x.input];
			break;
		case Op::Finish:
			return buffers[x.input];
		case Op::ReverbSend:
		case Op::ReverbBus:
		case Op::Saturation:
		case Op::Filters:
		case Op::BitReduction:
			CHECK(false); // This scalar fixture does not model a reverb branch.
			break;
		}
	}
	CHECK(false);
	return 0;
}
TEST_GROUP(FxRouting){};
TEST(FxRouting, SoundDefaultPreservesDomainWithoutAllocatingAPlan) {
	using Domain = RoutingState::Domain;
	RoutingState sound{Domain::Sound};
	const auto soundDefault = RoutingState::defaultPatch(Domain::Sound);
	CHECK(sound.domain() == Domain::Sound);
	CHECK_EQUAL(12, soundDefault.moduleCount);
	CHECK_EQUAL(22, soundDefault.cableCount);
	for (unsigned i = 0; i < soundDefault.moduleCount; ++i) {
		CHECK(soundDefault.modules[i].id != kSaturationId);
		CHECK(soundDefault.modules[i].id != kFiltersId);
	}
	CHECK(RoutingState::isCanonical(soundDefault, Domain::Sound));
	CHECK(!RoutingState::isCanonical(soundDefault, Domain::Audio));
	CHECK(!RoutingState::isCanonical(RoutingState::defaultPatch(), Domain::Sound));
	Plan plan{};
	CHECK(compile(soundDefault, plan) == Error::None);
	CHECK(plan.explicitPreFX && plan.explicitReverb);
	CHECK(!plan.legacyPreFXAtInput && !plan.legacyPreFXWithBusModFX);
	CHECK(plan.legacySoundAtInput);
	auto altered = soundDefault;
	altered.cables[0].gainMilliDb = -1000;
	CHECK(compile(altered, plan) == Error::None && !plan.legacySoundAtInput);
	altered = soundDefault;
	altered.cables[0].muted = true;
	CHECK(compile(altered, plan) == Error::None && !plan.legacySoundAtInput);
	altered = soundDefault;
	altered.cables[altered.cableCount++] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	CHECK(compile(altered, plan) == Error::None && !plan.legacySoundAtInput);
	CHECK(sound.setPatch(soundDefault) == Error::None);
	CHECK(!sound.hasCustomPatch() && !sound.hasStorage() && !sound.acquirePlan().get());
	RoutingState::Storage slots;
	RoutingState editable{slots, Domain::Sound};
	auto moved = soundDefault;
	moved.modules[1].column++;
	CHECK(editable.setPatch(moved) == Error::None && editable.hasCustomPatch());
	editable.reset();
	CHECK(editable.domain() == Domain::Sound && !editable.hasCustomPatch());
	CHECK(RoutingState::isCanonical(editable.patch(), Domain::Sound));
}
TEST(FxRouting, SoundRejectsVoiceOnlyStagesBeforePublishingOrTakingStorage) {
	using Domain = RoutingState::Domain;
	RoutingState sound{Domain::Sound};
	RoutingState::Storage spare;
	RoutingState::Storage activeSlots;
	RoutingState active{activeSlots, Domain::Sound};
	auto accepted = RoutingState::defaultPatch(Domain::Sound);
	accepted.modules[1].column++;
	CHECK(active.setPatch(accepted) == Error::None && active.hasPublishedPlan());
	for (auto [id, type] : {std::pair{kSaturationId, ModuleType::Saturation}, std::pair{kFiltersId, ModuleType::Filters}}) {
		auto patch = RoutingState::defaultPatch(Domain::Sound);
		patch.modules[patch.moduleCount++] = {id, type, 2, 0, 1};
		Plan plan{};
		CHECK(compile(patch, plan) == Error::None); // Valid graph, but not for a Sound owner.
		RoutingState::Prepared prepared;
		CHECK(sound.preparePatch(patch, prepared, &spare) == Error::InvalidModule);
		CHECK(sound.prepareValidated(patch, plan, prepared, &spare) == Error::InvalidModule);
		CHECK(!sound.hasStorage() && !sound.hasPublishedPlan() && !sound.hasCustomPatch());
		CHECK(RoutingState::isCanonical(sound.patch(), Domain::Sound));
		CHECK(active.preparePatch(patch, prepared) == Error::InvalidModule);
		CHECK(active.hasPublishedPlan() && active.patch().modules[1].column == accepted.modules[1].column);
		RoutingState::Storage audioSlots;
		RoutingState audio{audioSlots};
		CHECK(audio.preparePatch(patch, prepared) == Error::None); // Audio supports these stages.
		prepared.cancel();
	}
}
TEST(FxRouting, DefaultChainReusesScratchWithoutAliasingDelayOutputs) {
	Plan plan{};
	const auto patch = RoutingState::fixedRenderPatch();
	CHECK(compile(patch, plan, 4) == Error::None);
	CHECK_EQUAL(4, plan.buffers);
	for (unsigned i = 0; i < plan.count; ++i) {
		const auto& op = plan.instructions[i];
		if (op.op == Op::Delay) {
			CHECK(op.input != op.output);
			CHECK(op.wet != op.input);
			CHECK(op.wet != op.output);
		}
	}
	CHECK(compile(patch, plan, 3) == Error::BufferCapacity);
}
TEST(FxRouting, PreparedEditDoesNotPublishUntilCommitAndCanBeCancelled) {
	RoutingState::Storage storage;
	RoutingState state{storage};
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	{
		RoutingState::Prepared prepared;
		CHECK(state.preparePatch(patch, prepared) == Error::None);
		CHECK(!state.hasCustomPatch() && !state.acquirePlan().get());
	} // Dropping a reservation leaves the current route and history untouched.
	CHECK(!state.hasCustomPatch());
	RoutingState::Prepared prepared;
	CHECK(state.preparePatch(patch, prepared) == Error::None);
	prepared.commit();
	CHECK(state.hasCustomPatch() && state.acquirePlan().get());
}
TEST(FxRouting, RecognizesOnlyExactUnitySerialModFxForLegacyRecorderGain) {
	auto patch = RoutingState::fixedRenderPatch();
	patch.modules[patch.moduleCount++] = {kModFxId, ModuleType::ModFX, 0, 0, 6};
	patch.cables[0].to = {kModFxId, Port::LeftInput};
	patch.cables[1].to = {kModFxId, Port::RightInput};
	patch.cables[patch.cableCount++] = {{kModFxId, Port::LeftOutput}, {kEqualizerId, Port::LeftInput}, 0, false};
	patch.cables[patch.cableCount++] = {{kModFxId, Port::RightOutput}, {kEqualizerId, Port::RightInput}, 0, false};
	Plan plan{};
	CHECK(compile(patch, plan) == Error::None && plan.legacyModFxAtInput);
	patch.cables[0].gainMilliDb = -1000;
	CHECK(compile(patch, plan) == Error::None && !plan.legacyModFxAtInput);
	patch.cables[0].gainMilliDb = 0;
	patch.cables[patch.cableCount++] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	CHECK(compile(patch, plan) == Error::None && !plan.legacyModFxAtInput);
}
TEST(FxRouting, OptionalStorageRemainsOwnedByCallerUntilPublicationAndCannotRetireWhilePinned) {
	RoutingState state;
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	RoutingState::Prepared edit;
	CHECK(state.preparePatch(patch, edit) == Error::NoMemory);
	CHECK(!state.hasStorage() && !state.hasCustomPatch());
	RoutingState::Storage storage;
	CHECK(state.preparePatch(patch, edit, &storage) == Error::None);
	CHECK(!state.hasStorage());
	CHECK(state.takeStorage() == nullptr);
	edit.cancel();
	CHECK(!state.hasStorage());
	CHECK(state.preparePatch(patch, edit, &storage) == Error::None);
	edit.commit();
	CHECK(state.hasStorage());
	auto lease = state.acquirePlan();
	CHECK(lease.get());
	CHECK(state.takeStorage() == nullptr);
	lease = {};
	CHECK(state.takeStorage() == &storage);
	CHECK(!state.hasStorage() && !state.acquirePlan().get());
}
TEST(FxRouting, InvalidReplacementReleasesPriorReservation) {
	RoutingState::Storage storage;
	RoutingState state{storage};
	auto valid = RoutingState::fixedRenderPatch();
	valid.cables[0].gainMilliDb = -12000;
	RoutingState::Prepared old, first, second;
	CHECK(state.preparePatch(valid, old) == Error::None);
	auto invalid = valid;
	invalid.cables[0].from.module = 999;
	CHECK(state.preparePatch(invalid, old) == Error::MissingEndpoint);
	CHECK(state.preparePatch(valid, first) == Error::None);
	CHECK(state.preparePatch(valid, second) == Error::None);
}
TEST(FxRouting, PreparedValidatedPlanIsPublishedOnlyAtCommit) {
	RoutingState::Storage storage;
	RoutingState state{storage};
	auto patch = RoutingState::fixedRenderPatch();
	patch.cables[0].gainMilliDb = -12000;
	Plan compiled{};
	CHECK(compile(patch, compiled) == Error::None);
	RoutingState::Prepared prepared;
	CHECK(state.prepareValidated(patch, compiled, prepared) == Error::None);
	CHECK(!state.hasCustomPatch() && !state.acquirePlan().get());
	prepared.commit();
	auto published = state.acquirePlan();
	CHECK(published.get() && equivalent(*published.get(), compiled));
}
TEST(FxRouting, PublishesWithoutOverwritingPinnedPlans) {
	RoutingState::Storage storage;
	RoutingState state{storage};
	CHECK(!state.hasCustomPatch());
	CHECK(!state.acquirePlan().get());
	auto patch = RoutingState::defaultPatch();
	CHECK(RoutingState::isCanonical(patch));
	CHECK(state.setPatch(patch) == Error::None && !state.hasCustomPatch());
	patch.cables[0].gainMilliDb = -12000;
	CHECK(state.setPatch(patch) == Error::None && state.hasCustomPatch());
	auto first = state.acquirePlan();
	CHECK(first.get());
	int firstGain = first.get()->instructions[1].gainQ27;
	CHECK_EQUAL(33713969, firstGain); // -12 dB, converted to Q27 at compile time.
	patch.cables[0].gainMilliDb = -18000;
	CHECK(state.setPatch(patch) == Error::None);
	auto second = state.acquirePlan();
	CHECK(second.get());
	CHECK(second.get()->instructions[1].gainQ27 != firstGain);
	patch.cables[0].gainMilliDb = -24000;
	CHECK(state.setPatch(patch) == Error::Busy);
	CHECK(first.get()->instructions[1].gainQ27 == firstGain);
	first = {};
	CHECK(state.setPatch(patch) == Error::None);
	state.reset();
	CHECK(!state.acquirePlan().get() && !state.hasCustomPatch());
	CHECK(second.get()); // Reset must not invalidate a plan pinned by rendering.
}
TEST(FxRouting, CompilesGraphsAndRejectsInvalidPatches) {
	Plan plan{};
	auto p = fixture();
	cable(p, 1, Port::Output, 2);
	cable(p, 2, Port::Output, 3);
	cable(p, 3, Port::DelayMix, 4);
	CHECK(compile(p, plan) == Error::None && plan.defaultRoute);
	auto reference = plan;
	p.modules[1].row = 7;
	p.modules[1].column = 15;
	CHECK(compile(p, plan) == Error::None && equivalent(plan, reference));
	std::swap(p.modules[0], p.modules[3]);
	std::swap(p.cables[0], p.cables[2]);
	CHECK(compile(p, plan) == Error::None && equivalent(plan, reference));
	p.cables[0].gainMilliDb = -1;
	CHECK(compile(p, plan) == Error::None && !plan.defaultRoute);

	// Dark Echoes: the input remains intact after the destructive EQ processes the wet branch.
	p = fixture();
	cable(p, 1, Port::Output, 4);
	cable(p, 1, Port::Output, 3);
	cable(p, 3, Port::DelayWet, 2);
	cable(p, 2, Port::Output, 4, -12000, true);
	CHECK(compile(p, plan) == Error::None && !plan.defaultRoute);
	int delayAt = -1, eqAt = -1, delayCount = 0;
	for (int i = 0; i < plan.count; ++i) {
		if (plan.instructions[i].op == Op::Delay) {
			delayAt = i;
			++delayCount;
		}
		if (plan.instructions[i].op == Op::Equalize)
			eqAt = i;
	}
	CHECK(delayAt >= 0 && eqAt > delayAt && delayCount == 1 && runPlan(plan) == 100);
	reference = plan;
	cable(p, 2, Port::Output, 3);
	CHECK(compile(p, plan) == Error::Cycle && equivalent(plan, reference));

	// Detached, muted cycles are still invalid.
	p = fixture();
	cable(p, 1, Port::Output, 4);
	cable(p, 2, Port::Output, 3, 0, true);
	cable(p, 3, Port::DelayWet, 2);
	CHECK(compile(p, plan) == Error::Cycle);
	// Direct bypass excludes disconnected effects; parallel outputs share one Delay invocation.
	p = fixture();
	cable(p, 1, Port::Output, 4);
	CHECK(compile(p, plan) == Error::None && runPlan(plan) == 100);
	for (int i = 0; i < plan.count; ++i) {
		CHECK(plan.instructions[i].op != Op::Equalize && plan.instructions[i].op != Op::Delay);
	}
	cable(p, 1, Port::Output, 3);
	cable(p, 3, Port::DelayMix, 4);
	cable(p, 3, Port::DelayWet, 4);
	CHECK(compile(p, plan) == Error::None);
	delayCount = 0;
	for (int i = 0; i < plan.count; ++i)
		delayCount += plan.instructions[i].op == Op::Delay;
	CHECK(delayCount == 1 && runPlan(plan) == 220);
	// A diamond executes both effects once and keeps the shared input available for both branches.
	p = fixture();
	cable(p, 1, Port::Output, 2);
	cable(p, 1, Port::Output, 3);
	cable(p, 2, Port::Output, 4);
	cable(p, 3, Port::DelayMix, 4);
	CHECK(compile(p, plan) == Error::None && plan.reads[0] == 2 && runPlan(plan) == 110);
	int eqCount = 0;
	delayCount = 0;
	for (int i = 0; i < plan.count; ++i) {
		eqCount += plan.instructions[i].op == Op::Equalize;
		delayCount += plan.instructions[i].op == Op::Delay;
	}
	CHECK(eqCount == 1 && delayCount == 1);
	p = fixture();
	cable(p, 1, Port::Output, 4);
	cable(p, 1, Port::Output, 3);
	cable(p, 3, Port::DelayMix, 4);
	cable(p, 3, Port::DelayWet, 4);
	CHECK(compile(p, plan, 1) == Error::BufferCapacity);
	// Reject duplicate cables, missing endpoints, bad port directions and bad gain.
	cable(p, 3, Port::DelayWet, 4);
	CHECK(compile(p, plan) == Error::DuplicateCable);
	--p.cableCount;
	p.cables[0].to.module = 999;
	CHECK(compile(p, plan) == Error::MissingEndpoint);
	p.cables[0].to.module = 4;
	p.cables[0].from.port = Port::Input;
	CHECK(compile(p, plan) == Error::InvalidPort);
	p.cables[0].from.port = Port::Output;
	p.cables[0].gainMilliDb = 24001;
	CHECK(compile(p, plan) == Error::InvalidGain);
	p.cables[0].gainMilliDb = 0;
	p.cableCount = kMaxCables + 1;
	CHECK(compile(p, plan) == Error::Capacity);
	p = fixture();
	CHECK(compile(p, plan) == Error::None);
	CHECK_EQUAL(2, plan.count);
	CHECK(plan.instructions[0].op == Op::Clear);
	CHECK(plan.instructions[1].op == Op::Finish);
	CHECK_EQUAL(plan.instructions[0].output, plan.instructions[1].input);
	p.modules[1].id = 1;
	CHECK(compile(p, plan) == Error::DuplicateModule);
	p = fixture();
	p.modules[1].type = ModuleType::Input;
	CHECK(compile(p, plan) == Error::DuplicateType);
	p = fixture();
	p.modules[1].id = 42;
	CHECK(compile(p, plan) == Error::InvalidModule);
	p = fixture();
	cable(p, 1, Port::Output, 4);
	cable(p, 2, Port::Output, 2);
	CHECK(compile(p, plan) == Error::SelfLoop);
}
