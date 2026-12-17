// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/audio_routing_owner.h"
#include <cassert>
#include <cstdlib>

using namespace deluge::fx_routing;
using RoutingError = deluge::fx_routing::Error;
extern uint32_t fx_test_allocations, fx_test_deallocations;
extern void (*fx_test_before_deallocate)();

static int attempts, allocations, releases, failAt;
static AudioRoutingOwner* preparingOwner;
static AudioRoutingOwner::InitialPreparation* preparingContext;
static const Patch* reentrantPatch;
static AudioRoutingOwner* cleaningOwner;
static AudioRoutingRegistry* cleaningRegistry;
static Delay* cleaningDelay;
static bool sawReentry;
static int reenteredDelayReleases;
static void (*duringAllocation)();
static AudioRoutingOwner::PreparedEdit* cleaningEdit;
static AudioRoutingOwner::PreparedActivation* cleaningActivation;
static void* allocate(size_t size) {
	if (duringAllocation) { auto callback = duringAllocation; duringAllocation = nullptr; callback(); }
	if (++attempts == failAt) return nullptr;
	++allocations;
	return std::malloc(size);
}
static void release(void* pointer) {
	if (preparingOwner) assert(!preparingOwner->discardUnattached());
	if (preparingContext) {
		assert(!preparingContext->discard());
		assert(!preparingContext->snapshotLocked(*reentrantPatch));
	}
	if (cleaningEdit && pointer != cleaningEdit) assert(!cleaningEdit->discard());
	if (cleaningActivation && pointer != cleaningActivation) assert(!cleaningActivation->discard());
	if (cleaningOwner && pointer != cleaningOwner) assert(!cleaningOwner->destroyClaimed());
	if (cleaningOwner && pointer == cleaningOwner) assert(!cleaningRegistry->claimReclaimLocked());
	++releases;
	std::free(pointer);
}
static void retireDuringFree() {
	sawReentry = true;
	const auto delayAllocations = fx_test_allocations, delayReleases = fx_test_deallocations;
	const int ownerAllocations = allocations, ownerReleases = releases;
	assert(cleaningOwner->retireLocked(*cleaningRegistry, *cleaningDelay));
	assert(fx_test_allocations == delayAllocations && fx_test_deallocations == delayReleases);
	assert(allocations == ownerAllocations && releases == ownerReleases);
	assert(cleaningOwner->targetLocked() == nullptr);
	assert(cleaningRegistry->claimReclaimLocked() == nullptr); // The service pin survives deletion.
	cleaningOwner->servicePinned(); // Nested cleanup must be harmless.
}
static void reenterDuringOwnerCleanup() {
	++reenteredDelayReleases;
	assert(!cleaningOwner->destroyClaimed());
	assert(!cleaningRegistry->claimReclaimLocked());
	fx_test_before_deallocate = reenterDuringOwnerCleanup;
}
static void retireDuringAllocation() {
	assert(cleaningOwner->retireLocked(*cleaningRegistry, *cleaningDelay));
	assert(!cleaningRegistry->claimReclaimLocked()); // Preparation holds the pin.
}
static void renderSwitchToBypass(AudioRoutingOwner& owner, Delay& delay) {
	assert(owner.handoff().prepare(0, owner.generation() - 1, false));
	owner.transition().poll(owner.state(), true);
	assert(owner.transition().stage() == Transition::Stage::FadeOut);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) owner.transition().nextGain();
	assert(owner.transition().atSwitch());
	assert(owner.handoff().adopt(delay, owner.generation() - 1) == DelayHandoff::Result::Applied);
	assert(owner.transition().finishSegment());
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) owner.transition().nextGain();
	assert(!owner.transition().finishSegment());
	assert(owner.transition().stage() == Transition::Stage::Stable);
	owner.servicePinned();
}

int main() {
	int song{};
	constexpr uint32_t rate = 536870912;
	constexpr size_t scratchBytes = 7 * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample);
	AudioRoutingOwner::Allocator allocator{allocate, release};
	assert(!AudioRoutingOwner::create({nullptr, release}, scratchBytes));
	failAt = 1;
	assert(!AudioRoutingOwner::create(allocator, scratchBytes));
	failAt = 0;
	attempts = allocations = releases = 0;
	auto* owner = AudioRoutingOwner::create(allocator, scratchBytes);
	assert(owner);
	failAt = attempts + 1;
	assert(!AudioRoutingOwner::InitialPreparation::create(allocator));
	failAt = 0;
	auto* initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(initial);
	Patch custom = RoutingState::defaultPatch();
	custom.modules[0].color = 1;
	assert(initial->snapshotLocked(custom));
	reentrantPatch = &custom;
	custom.modules[0].color = 2;
	preparingOwner = owner;
	preparingContext = initial;
	failAt = attempts + 1;
	assert(owner->prepareInitial(*initial, true) == RoutingError::NoMemory);
	failAt = attempts + 2;
	assert(owner->prepareInitial(*initial, true) == RoutingError::NoMemory);
	assert(allocations - releases == 2); // Only the unpublished owner and context remain.
	preparingOwner = nullptr;
	preparingContext = nullptr;
	failAt = 0;
	assert(owner->prepareInitial(*initial, true) == RoutingError::None);
	assert(owner->state().patch().modules[0].color == 1);
	assert(owner->state().hasCustomPatch() && owner->state().hasStorage() && owner->hasScratch());
	assert(owner->prepareInitial(*initial, true) == RoutingError::Busy);

	AudioRoutingRegistry registry;
	int output{};
	assert(owner->attachInSongLocked(registry, &output, &song));
	assert(registry.pinLocked(*owner));
	Delay delay{};
	assert(delay.primaryBuffer.init(rate) == ::Error::NONE);
	assert(delay.secondaryBuffer.init(rate) == ::Error::NONE);
	assert(owner->handoff().prepare(rate, 1, true));
	assert(owner->handoff().adopt(delay, 2) == DelayHandoff::Result::Stale);
	cleaningOwner = owner;
	cleaningRegistry = &registry;
	cleaningDelay = &delay;
	fx_test_before_deallocate = retireDuringFree;
	const auto delayAllocations = fx_test_allocations;
	const auto delayReleases = fx_test_deallocations;
	owner->servicePinned();
	assert(sawReentry && !delay.primaryBuffer.isActive() && !delay.secondaryBuffer.isActive());
	assert(fx_test_allocations == delayAllocations && fx_test_deallocations == delayReleases + 1);
	assert(!owner->destroyClaimed());
	assert(registry.unpinLocked(*owner));
	assert(registry.claimReclaimLocked() == owner);
	// Every detached Delay-buffer free re-enters while the owner is still alive.
	fx_test_before_deallocate = reenterDuringOwnerCleanup;
	assert(owner->destroyClaimed());
	fx_test_before_deallocate = nullptr;
	cleaningOwner = nullptr;
	assert(reenteredDelayReleases == 2);
	assert(fx_test_deallocations == delayReleases + 3);
	assert(initial->discard());
	assert(allocations == releases);

	// A leaked plan lease cannot let a claimed owner free its plan storage.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None);
	assert(owner->attachInSongLocked(registry, &output, &song));
	auto lease = owner->state().acquirePlan();
	assert(lease.get());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner);
	assert(!owner->destroyClaimed());
	assert(registry.requeueClaimedLocked(*owner));
	lease = {};
	assert(registry.claimReclaimLocked() == owner);
	assert(owner->destroyClaimed());
	assert(initial->discard());
	assert(allocations == releases);

	// A disabled route keeps its prepared graph but acquires scratch only when
	// an edit or feature activation successfully transfers a large enough block.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, false) == RoutingError::None);
	assert(!owner->hasScratch());
	void* candidate = allocate(scratchBytes);
	assert(candidate);
	assert(!owner->adoptScratchLocked(candidate, scratchBytes - 1) && candidate);
	assert(owner->adoptScratchLocked(candidate, scratchBytes) && !candidate);
	assert(owner->scratch().size_bytes() == scratchBytes);
	assert(owner->discardUnattached());
	assert(initial->discard());
	assert(allocations == releases);

	// A live edit snapshots its patch under exclusion and allocates off the
	// audio path. A failed allocation leaves the route unchanged.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	Patch normal = RoutingState::defaultPatch();
	assert(owner && initial && initial->snapshotLocked(normal));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None);
	assert(initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	auto* edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	assert(edit && edit->snapshotLocked(registry, *owner, &song, custom, true, rate));
	failAt = attempts + 2; // Storage succeeds, scratch fails.
	assert(edit->prepare() == RoutingError::NoMemory);
	assert(edit->prepare() == RoutingError::Busy);
	assert(!owner->state().hasCustomPatch());
	cleaningEdit = edit;
	assert(edit->discard());
	cleaningEdit = nullptr;
	failAt = 0;
	edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	assert(edit && edit->snapshotLocked(registry, *owner, &song, custom, true, rate));
	custom.modules[0].color = 3; // Later source changes cannot affect the snapshot.
	assert(edit->prepare() == RoutingError::None);
	assert(!edit->canCommitLocked(&song, false, rate));
	const auto beforeCommitAllocations = allocations, beforeCommitReleases = releases;
	assert(edit->commitLocked(&song, true, rate) == RoutingError::None);
	assert(allocations == beforeCommitAllocations && releases == beforeCommitReleases);
	assert(owner->state().patch().modules[0].color == 2 && owner->generation() == 2);
	assert(edit->discard());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// Deleting the Output while allocation yields cannot free the pinned owner
	// or allow the now-stale edit to publish.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(normal));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	assert(edit && edit->snapshotLocked(registry, *owner, &song, custom, true, rate));
	cleaningOwner = owner; cleaningRegistry = &registry; cleaningDelay = &delay;
	duringAllocation = retireDuringAllocation;
	assert(edit->prepare() == RoutingError::None);
	assert(!edit->canCommitLocked(&song, true, rate));
	assert(edit->commitLocked(&song, true, rate) == RoutingError::Busy);
	cleaningOwner = nullptr;
	cleaningEdit = edit;
	assert(edit->discard());
	cleaningEdit = nullptr;
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// Stop rendering on a custom graph. Disconnect both inputs, edit a cable
	// on another page, then reconnect without advancing a single sample.
	{
		auto wired = RoutingState::defaultPatch();
		wired.modules[0].color = 2;
		auto* idle = AudioRoutingOwner::create(allocator, scratchBytes);
		auto* setup = AudioRoutingOwner::InitialPreparation::create(allocator);
		assert(idle && setup && setup->snapshotLocked(wired));
		assert(idle->prepareInitial(*setup, true) == RoutingError::None && setup->discard());
		assert(idle->attachInSongLocked(registry, &output, &song));
		idle->transition().panic(idle->state(), true);
		idle->rendered() = true;
		const auto* playing = idle->transition().current();
		assert(playing);
		uint32_t editRate = rate;
		auto publish = [&](const Patch& target) {
			auto* change = AudioRoutingOwner::PreparedEdit::create(allocator);
			assert(change && change->snapshotLocked(registry, *idle, &song, target, true, editRate));
			assert(change->prepare() == RoutingError::None);
			assert(change->commitLocked(&song, true, editRate) == RoutingError::None);
			assert(change->discard());
			assert(idle->transition().current() == playing);
		};
		auto cut = wired;
		auto disconnect = [&](uint16_t id) {
			for (int i = 0; i < cut.cableCount; ++i) {
				if (cut.cables[i].from.module != id) continue;
				cut.cables[i] = cut.cables[--cut.cableCount];
				publish(cut);
				return;
			}
			assert(false);
		};
		disconnect(kInputId);
		disconnect(kInputId);
		assert(!idle->handoff().pending());
		disconnect(kReverbSendId);
		assert(!idle->handoff().pending());
		cut = RoutingState::blankPatch();
		publish(cut);
		assert(idle->handoff().pending());
		cut.modules[0].color = 3;
		publish(cut);
		assert(idle->handoff().matchesTransition(false, rate, idle->generation() - 1));
		publish(wired);
		assert(!idle->handoff().pending());
		idle->servicePinned();

		// The first fade has already pinned both slots. Replace its destination,
		// including the pending Delay detach, without restarting the fade.
		publish(cut);
		idle->transition().poll(idle->state(), true);
		assert(idle->transition().stage() == Transition::Stage::FadeOut);
		idle->transition().nextGain();
		const auto remaining = idle->transition().limit(1000);
		publish(wired);
		assert(!idle->handoff().pending());
		assert(idle->transition().limit(1000) == remaining);
		assert(idle->transition().pending() == idle->state().acquirePlan().get());
		for (unsigned i = 0; i < remaining; ++i) idle->transition().nextGain();
		assert(idle->transition().finishSegment());
		assert(idle->transition().stage() == Transition::Stage::FadeIn);
		playing = idle->transition().current();
		publish(cut);
		publish(wired);
		publish(cut);
		assert(idle->handoff().matchesTransition(false, rate, idle->generation() - 1));
		assert(idle->transition().stage() == Transition::Stage::FadeIn);
		for (unsigned i = 0; i < Transition::kFadeFrames; ++i) idle->transition().nextGain();
		idle->transition().finishSegment();
		idle->transition().poll(idle->state(), true);
		assert(idle->transition().stage() == Transition::Stage::FadeOut);
		assert(!Transition::usesDelay(idle->transition().pending()));
		for (unsigned i = 0; i < Transition::kFadeFrames; ++i) idle->transition().nextGain();
		assert(idle->handoff().adopt(delay, idle->generation() - 1) == DelayHandoff::Result::Applied);
		assert(idle->transition().finishSegment());
		playing = idle->transition().current();
		publish(wired);
		assert(idle->handoff().pending());
		// A changed knob must not lock out all edits while the renderer is asleep.
		++editRate;
		wired.modules[0].color = 4;
		publish(wired);
		assert(idle->handoff().matchesTransition(true, rate, idle->generation() - 1));
		assert(idle->retireLocked(registry, delay));
		assert(registry.claimReclaimLocked() == idle && idle->destroyClaimed());
	}

	// Activation reuses a matching pending handoff and cancels an obsolete one;
	// neither action frees or allocates during commit.
	Patch bypass = RoutingState::blankPatch();
	bypass.cableCount = 2;
	bypass.cables[0] = {{kInputId, Port::LeftOutput}, {kOutputId, Port::LeftInput}, 0, false};
	bypass.cables[1] = {{kInputId, Port::RightOutput}, {kOutputId, Port::RightInput}, 0, false};
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(bypass));
	assert(owner->prepareInitial(*initial, false) == RoutingError::None && initial->discard());
	assert(owner->generation() == 1); // A freshly loaded route can toggle before any edit.
	assert(owner->attachInSongLocked(registry, &output, &song));
	owner->transition().panic(owner->state(), false);
	owner->rendered() = true;
	auto* activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, false, true, rate));
	assert(activation->prepare() == RoutingError::None);
	assert(!activation->canCommitLocked(&song, true, rate));
	const auto activationAllocations = allocations, activationReleases = releases;
	assert(activation->commitLocked(&song, false, rate) == RoutingError::None);
	assert(allocations == activationAllocations && releases == activationReleases);
	assert(owner->handoff().pending());
	assert(activation->discard());
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, false, true, rate));
	assert(activation->prepare() == RoutingError::None);
	assert(activation->commitLocked(&song, false, rate) == RoutingError::None); // Reuses the handoff.
	assert(activation->discard());
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, true, false, rate));
	assert(activation->prepare() == RoutingError::None);
	assert(activation->commitLocked(&song, true, rate) == RoutingError::None);
	assert(!owner->handoff().pending() && owner->handoff().needsReclaim());
	assert(activation->discard());
	assert(registry.pinLocked(*owner));
	owner->servicePinned();
	assert(registry.unpinLocked(*owner));
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// Activation scratch failure is cancellable and never publishes anything.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(bypass));
	assert(owner->prepareInitial(*initial, false) == RoutingError::None && initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, false, true, rate));
	failAt = attempts + 1;
	assert(activation->prepare() == RoutingError::NoMemory);
	assert(!activation->canCommitLocked(&song, false, rate));
	cleaningActivation = activation;
	assert(activation->discard());
	cleaningActivation = nullptr;
	failAt = 0;
	assert(!owner->hasScratch());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// Switching from a graph without Delay to the fixed path requires an
	// attached buffer. A changed live rate invalidates the prepared handoff.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(bypass));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	owner->transition().panic(owner->state(), true);
	owner->rendered() = true;
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, true, false, rate));
	assert(activation->prepare() == RoutingError::None);
	assert(!activation->canCommitLocked(&song, true, rate + 1));
	assert(activation->commitLocked(&song, true, rate + 1) == RoutingError::Busy);
	const auto rateAllocations = fx_test_allocations, rateReleases = fx_test_deallocations;
	assert(activation->commitLocked(&song, true, rate) == RoutingError::None);
	assert(fx_test_allocations == rateAllocations && fx_test_deallocations == rateReleases);
	assert(activation->discard());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// A feature activation also keeps its owner pinned if its track disappears
	// during scratch allocation, and discards its uncommitted allocation safely.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(bypass));
	assert(owner->prepareInitial(*initial, false) == RoutingError::None && initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, false, true, rate));
	cleaningOwner = owner; cleaningRegistry = &registry; cleaningDelay = &delay;
	duringAllocation = retireDuringAllocation;
	assert(activation->prepare() == RoutingError::None);
	assert(!activation->canCommitLocked(&song, false, rate));
	assert(activation->commitLocked(&song, false, rate) == RoutingError::Busy);
	cleaningOwner = nullptr;
	cleaningActivation = activation;
	assert(activation->discard());
	cleaningActivation = nullptr;
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// A render-side transition can reach a different stable topology without
	// changing the graph generation. Both contexts must reject that snapshot.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(bypass));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	owner->rendered() = true;
	owner->transition().panic(owner->state(), false); // Fixed path uses Delay.
	const auto unchangedGeneration = owner->generation();
	edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	assert(edit && edit->snapshotLocked(registry, *owner, &song, custom, true, rate));
	assert(edit->prepare() == RoutingError::None);
	renderSwitchToBypass(*owner, delay); // Stable bypass excludes Delay.
	assert(owner->generation() == unchangedGeneration);
	assert(!edit->canCommitLocked(&song, true, rate));
	assert(edit->commitLocked(&song, true, rate) == RoutingError::Busy);
	assert(edit->discard());

	owner->transition().panic(owner->state(), false);
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, false, true, rate));
	assert(activation->prepare() == RoutingError::None);
	renderSwitchToBypass(*owner, delay);
	assert(owner->generation() == unchangedGeneration);
	assert(!activation->canCommitLocked(&song, false, rate));
	assert(activation->commitLocked(&song, false, rate) == RoutingError::Busy);
	assert(activation->discard());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// A prebuilt destination owner can be taken in the audio callback without
	// allocation/free. Mismatches leave it owned by the source for later cleanup.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	auto* destination = AudioRoutingOwner::create(allocator, scratchBytes);
	auto* destinationInitial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && destination && destinationInitial);
	assert(initial->snapshotLocked(custom) && destinationInitial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(destination->prepareInitial(*destinationInitial, true) == RoutingError::None && destinationInitial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	const auto sourceGeneration = owner->generation();
	auto* unpreparedDestination = AudioRoutingOwner::create(allocator, scratchBytes);
	assert(unpreparedDestination);
	assert(!owner->installOverdubOwnerLocked(unpreparedDestination, &song, sourceGeneration, true));
	assert(unpreparedDestination->discardUnattached());
	assert(!owner->installOverdubOwnerLocked(destination, &song, sourceGeneration + 1, true));
	assert(owner->installOverdubOwnerLocked(destination, &song, sourceGeneration, true));
	assert(!owner->installOverdubOwnerLocked(destination, &song, sourceGeneration, true));
	assert(!destination->discardUnattached());
	assert(!destination->attachInSongLocked(registry, &output, &song));
	assert(!owner->takeOverdubOwnerLocked(&song, sourceGeneration, false));
	assert(!owner->takeOverdubOwnerLocked(&song, sourceGeneration + 1, true));
	const int beforeLaunchAllocations = allocations, beforeLaunchReleases = releases;
	assert(owner->takeOverdubOwnerLocked(&song, sourceGeneration, true) == destination);
	AudioRoutingRegistry exhausted(AudioRoutingRegistry::kExhausted - 1);
	assert(!destination->attachInSongLocked(exhausted, &output, nullptr));
	assert(owner->installOverdubOwnerLocked(destination, &song, sourceGeneration, true));
	assert(owner->takeOverdubOwnerLocked(&song, sourceGeneration, true) == destination);
	int newOutput{};
	assert(destination->attachInSongLocked(registry, &newOutput, &song));
	assert(allocations == beforeLaunchAllocations && releases == beforeLaunchReleases);
	assert(owner->retireLocked(registry, delay));
	assert(destination->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(registry.claimReclaimLocked() == destination && destination->destroyClaimed());
	assert(allocations == releases);

	// Retiring a source with an unconsumed candidate never destroys it in the
	// audio callback. A lease held on that candidate postpones reclamation; a
	// later pass can retry without losing the slot or either owner.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	destination = AudioRoutingOwner::create(allocator, scratchBytes);
	destinationInitial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && destination && destinationInitial);
	assert(initial->snapshotLocked(custom) && destinationInitial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(destination->prepareInitial(*destinationInitial, true) == RoutingError::None && destinationInitial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	auto destinationLease = destination->state().acquirePlan();
	assert(destinationLease.get());
	assert(owner->installOverdubOwnerLocked(destination, &song, owner->generation(), true));
	const int beforeRetireAllocations = allocations, beforeRetireReleases = releases;
	assert(owner->retireLocked(registry, delay));
	assert(allocations == beforeRetireAllocations && releases == beforeRetireReleases);
	assert(registry.claimReclaimLocked() == owner);
	assert(!owner->destroyClaimed());
	assert(registry.requeueClaimedLocked(*owner));
	destinationLease = {};
	assert(registry.claimReclaimLocked() == owner);
	cleaningOwner = owner; cleaningRegistry = &registry;
	assert(owner->destroyClaimed());
	cleaningOwner = nullptr;
	assert(allocations == releases);

	// A stale slot moves directly to deferred disposal while preserving source
	// availability. A leased candidate retries behind other retired owners.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	auto* staleDestination = AudioRoutingOwner::create(allocator, scratchBytes);
	auto* staleInitial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && staleDestination && staleInitial);
	assert(initial->snapshotLocked(custom) && staleInitial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(staleDestination->prepareInitial(*staleInitial, true) == RoutingError::None && staleInitial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	auto staleLease = staleDestination->state().acquirePlan();
	assert(staleLease.get());
	assert(owner->installOverdubOwnerLocked(staleDestination, &song, owner->generation(), true));
	assert(owner->hasMatchingOverdubOwnerLocked(&song, owner->generation(), true));
	assert(!owner->hasMatchingOverdubOwnerLocked(&song, owner->generation(), false));
	const int beforeDeferAllocations = allocations, beforeDeferReleases = releases;
	assert(owner->deferOverdubOwnerLocked(registry));
	assert(!owner->hasMatchingOverdubOwnerLocked(&song, owner->generation(), true));
	assert(allocations == beforeDeferAllocations && releases == beforeDeferReleases);
	assert(registry.claimReclaimLocked() == staleDestination);
	assert(!staleDestination->destroyClaimed());
	assert(registry.requeueClaimedLocked(*staleDestination));
	auto* laterDetached = AudioRoutingOwner::create(allocator, scratchBytes);
	assert(laterDetached && laterDetached->retireUnpublishedLocked(registry));
	assert(registry.readyCountLocked() == 2);
	assert(registry.claimReclaimLocked() == staleDestination);
	assert(!staleDestination->destroyClaimed() && registry.requeueClaimedLocked(*staleDestination));
	assert(registry.claimReclaimLocked() == laterDetached && laterDetached->destroyClaimed());
	staleLease = {};
	assert(registry.claimReclaimLocked() == staleDestination && staleDestination->destroyClaimed());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// Undo can unlink a live Output without destroying its owner; Redo joins
	// the same Output. A prepared transaction must not survive that ABA.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(owner->attachOfflineLocked(registry, &output));
	assert(!owner->targetLocked() && !owner->targetInSongLocked(&song));
	assert(registry.pinLocked(*owner)); // History may pin an offline owner.
	assert(!owner->discardUnattached());
	assert(registry.joinSongLocked(*owner, &song, &output));
	assert(owner->targetInSongLocked(&song) == &output);
	int otherSong{};
	assert(!owner->targetInSongLocked(&otherSong));
	edit = AudioRoutingOwner::PreparedEdit::create(allocator);
	assert(edit && edit->snapshotLocked(registry, *owner, &song, custom, true, rate));
	assert(edit->prepare() == RoutingError::None);
	const auto originalMembership = owner->membershipSnapshotLocked();
	assert(registry.leaveSongLocked(*owner, &song));
	assert(!owner->targetInSongLocked(&song) && !edit->canCommitLocked(&song, true, rate));
	assert(registry.joinSongLocked(*owner, &song, &output));
	assert(!owner->membershipCurrentLocked(originalMembership, &song));
	assert(!edit->canCommitLocked(&song, true, rate));
	assert(edit->commitLocked(&song, true, rate) == RoutingError::Busy);
	assert(edit->discard());
	activation = AudioRoutingOwner::PreparedActivation::create(allocator);
	assert(activation && activation->snapshotLocked(registry, *owner, &song, true, false, rate));
	assert(activation->prepare() == RoutingError::None);
	assert(registry.leaveSongLocked(*owner, &song));
	assert(registry.joinSongLocked(*owner, &song, &output));
	assert(!activation->canCommitLocked(&song, true, rate));
	assert(activation->discard());
	assert(registry.leaveSongLocked(*owner, &song));
	assert(owner->retireLocked(registry, delay));
	assert(!registry.claimReclaimLocked()); // History pin persists while offline.
	assert(registry.unpinLocked(*owner));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);

	// A reserved overdub from before Undo must not be reused after Redo,
	// even if source Output, Song, route and feature flag are unchanged.
	attempts = allocations = releases = 0;
	owner = AudioRoutingOwner::create(allocator, scratchBytes);
	initial = AudioRoutingOwner::InitialPreparation::create(allocator);
	auto* abaDestination = AudioRoutingOwner::create(allocator, scratchBytes);
	auto* abaInitial = AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && abaDestination && abaInitial);
	assert(initial->snapshotLocked(custom) && abaInitial->snapshotLocked(custom));
	assert(owner->prepareInitial(*initial, true) == RoutingError::None && initial->discard());
	assert(abaDestination->prepareInitial(*abaInitial, true) == RoutingError::None && abaInitial->discard());
	assert(owner->attachInSongLocked(registry, &output, &song));
	assert(owner->installOverdubOwnerLocked(abaDestination, &song, owner->generation(), true));
	int unrelatedSong{};
	assert(!owner->hasMatchingOverdubOwnerLocked(&unrelatedSong, owner->generation(), true));
	assert(registry.leaveSongLocked(*owner, &song));
	assert(registry.joinSongLocked(*owner, &song, &output));
	assert(!owner->hasMatchingOverdubOwnerLocked(&song, owner->generation(), true));
	assert(!owner->takeOverdubOwnerLocked(&song, owner->generation(), true));
	assert(owner->deferOverdubOwnerLocked(registry));
	assert(registry.claimReclaimLocked() == abaDestination && abaDestination->destroyClaimed());
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner && owner->destroyClaimed());
	assert(allocations == releases);
}
