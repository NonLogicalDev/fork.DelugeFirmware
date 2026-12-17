// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/sound_routing_owner.h"
#include "processing/fx_routing/sound_retirement_generation.h"
#include <cassert>
#include <cstdlib>

using namespace deluge::fx_routing;
static int allocations, releases, attempt, failAt;
#ifndef FX_OWNER_REAL_DELAY
static int delayInitializations;
#else
extern uint32_t fx_test_allocations, fx_test_deallocations;
extern void (*fx_test_before_deallocate)();
static SoundRoutingOwner* reentrantServiceOwner;
static bool reenteredService;
static void reenterService() { reenteredService = true; reentrantServiceOwner->service(); }
#endif
static bool audioBusy;
static bool locked;
static SoundRoutingOwner::RetirementQueue* retireDuringAllocation;
static SoundRoutingOwner::RetirementQueue* retireDuringRelease;
static SoundRoutingOwner* retiringOwner;
static SoundRoutingOwner* releaseOwner;
static SoundRetirementGeneration* generationDuringAllocation;
static SoundRoutingOwner* renderDuringAllocation;
static SoundRoutingOwner* cancelOwner;
static SoundRoutingOwner::PreparedEdit* cancelEditDuringRelease;
static SoundRoutingOwner::PreparedActivation* cancelActivationDuringRelease;
static const Patch* cancelPatch;
static int recursiveCancellations;
#ifdef FX_OWNER_REAL_DELAY
static void reenterActivationCancellation() {
	++recursiveCancellations;
	cancelActivationDuringRelease->cancel();
	assert(cancelOwner->prepareActivation(false, *cancelActivationDuringRelease, 536870912)
	       == deluge::fx_routing::Error::Busy);
}
#endif
static bool isAudioBusy() { return audioBusy; }
static void enter() { assert(!locked); locked = true; }
static void leave() { assert(locked); locked = false; }
static void* allocate(size_t size) {
	assert(!locked);
	if (++attempt == failAt) return nullptr;
	if (renderDuringAllocation) {
		auto* owner = renderDuringAllocation;
		renderDuringAllocation = nullptr;
		owner->beginRender(false);
	}
	if (generationDuringAllocation) {
		generationDuringAllocation->retireLocked();
		generationDuringAllocation = nullptr;
	}
	if (retireDuringAllocation) {
		auto* queue = retireDuringAllocation;
		retireDuringAllocation = nullptr;
		assert(queue->retire(*retiringOwner));
		queue->reclaimQuiescent();
	}
	++allocations;
	return std::malloc(size);
}
static void release(void* p) {
	assert(!locked);
	if (cancelEditDuringRelease) {
		++recursiveCancellations;
		cancelEditDuringRelease->cancel();
		assert(cancelOwner->preparePatch(*cancelPatch, true, *cancelEditDuringRelease) == deluge::fx_routing::Error::Busy);
	}
	if (cancelActivationDuringRelease) {
		++recursiveCancellations;
		cancelActivationDuringRelease->cancel();
		assert(cancelOwner->prepareActivation(true, *cancelActivationDuringRelease) == deluge::fx_routing::Error::Busy);
	}
	if (retireDuringRelease) {
		auto* queue = retireDuringRelease;
		retireDuringRelease = nullptr;
		assert(queue->retire(*releaseOwner));
		queue->reclaimQuiescent(); // Re-entry must leave the new owner queued.
	}
	++releases;
	std::free(p);
}
#ifndef FX_OWNER_REAL_DELAY
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}
::Error DelayBuffer::init(uint32_t, uint32_t, bool, bool) { ++delayInitializations; return ::Error::NONE; }
void DelayBuffer::discard() {}
#endif

int main() {
	SoundRetirementGeneration generations;
	const uint32_t beforeRetirement = generations.snapshot();
	assert(generations.current(beforeRetirement));
	generations.retireLocked();
	assert(!generations.current(beforeRetirement));
	SoundRetirementGeneration nearWrap(UINT32_MAX - 1);
	const auto last = nearWrap.snapshot();
	nearWrap.retireLocked();
	nearWrap.retireLocked();
	assert(!nearWrap.current(last) && !nearWrap.current(UINT32_MAX));
	SoundRetirementGeneration population;
	const auto beforeListChange = population.snapshot();
	population.beginListChangeLocked();
	const auto duringListChange = population.snapshot();
	assert(!population.current(beforeListChange) && !population.current(duringListChange));
	population.beginListChangeLocked();
	population.endListChangeLocked();
	assert(!population.current(population.snapshot())); // A nested list change is still in progress.
	population.endListChangeLocked();
	assert(population.current(population.snapshot()) && !population.current(duringListChange));
	SoundRoutingOwner::Allocator allocator{allocate, release};
	SoundRoutingOwner::RetirementQueue queue(isAudioBusy, enter, leave);
	SoundRoutingOwner::ServiceQueue serviceQueue(isAudioBusy, enter, leave);
	constexpr size_t scratchBytes = (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample);
	SoundRetirementGeneration editorGeneration;
	const auto editorSnapshot = editorGeneration.snapshot();
	generationDuringAllocation = &editorGeneration;
	auto* staleCandidate = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(staleCandidate && staleCandidate->primeForLiveSound());
	assert(!editorGeneration.current(editorSnapshot)); // A Sound died while owner allocation yielded.
	assert(staleCandidate->discardUnattached() && allocations == releases);
	auto* abandoned = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(abandoned && abandoned->primeForLiveSound());
	auto abandonedPatch = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	abandonedPatch.cables[0].gainMilliDb = -1000;
	for (int failure = 1; failure <= 4; ++failure) {
		attempt = 0;
		failAt = failure;
		SoundRoutingOwner* prepared = abandoned;
		assert(SoundRoutingOwner::createPreparedForLive(allocator, scratchBytes, abandonedPatch, prepared)
		       == deluge::fx_routing::Error::NoMemory);
		assert(!prepared && allocations == releases + 1); // The original abandoned owner remains live.
	}
	failAt = 0;
	attempt = 0;
	SoundRoutingOwner* loaded = nullptr;
	assert(SoundRoutingOwner::createPreparedForLive(allocator, scratchBytes, abandonedPatch, loaded)
	       == deluge::fx_routing::Error::None);
	assert(loaded && loaded->readyToAttach() && loaded->hasCustomPatch() && loaded->hasScratch());
	assert(loaded->discardUnattached() && allocations == releases + 1);
	auto invalidDomain = RoutingState::defaultPatch(RoutingState::Domain::Audio);
	assert(SoundRoutingOwner::createPreparedForLive(allocator, scratchBytes, invalidDomain, loaded)
	       == deluge::fx_routing::Error::InvalidModule);
	assert(!loaded && allocations == releases + 1);
	SoundRoutingOwner::PreparedEdit abandonedEdit;
	assert(abandoned->preparePatch(abandonedPatch, true, abandonedEdit) == deluge::fx_routing::Error::None);
	assert(!abandoned->discardUnattached()); // The edit still references the owner.
	assert(abandonedEdit.commit() == deluge::fx_routing::Error::None);
	assert(abandoned->discardUnattached());
	assert(allocations == releases);
	for (int failure = 1; failure <= 2; ++failure) {
		auto* failedLoad = SoundRoutingOwner::create(allocator, scratchBytes);
		assert(failedLoad && failedLoad->primeForLiveSound());
		attempt = 0;
		failAt = failure;
		SoundRoutingOwner::PreparedEdit edit;
		assert(failedLoad->preparePatch(abandonedPatch, true, edit) == deluge::fx_routing::Error::NoMemory);
		assert(failedLoad->discardUnattached());
		failAt = 0;
		assert(allocations == releases);
	}
	auto* abandonedBypass = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(abandonedBypass && abandonedBypass->primeForLiveSound());
	auto bypassOnLoad = RoutingState::blankPatch();
	bypassOnLoad.cableCount = 1;
	bypassOnLoad.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	SoundRoutingOwner::PreparedEdit bypassEdit;
	assert(abandonedBypass->preparePatch(bypassOnLoad, true, bypassEdit) == deluge::fx_routing::Error::None);
	assert(bypassEdit.commit() == deluge::fx_routing::Error::None);
	assert(abandonedBypass->discardUnattached()); // A pending Delay handoff belongs to the detached owner.
	assert(allocations == releases);
	auto* attached = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(attached && attached->markAttached());
	assert(!attached->markAttached() && !attached->discardUnattached());
	assert(queue.retire(*attached));
	queue.reclaimQuiescent();
	assert(allocations == releases);
	auto* actionOwner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(actionOwner && actionOwner->primeForLiveSound() && actionOwner->markAttached());
	assert(actionOwner->pinActionLocked() && actionOwner->actionTargetAliveLocked());
	Delay detachedDelay;
	assert(queue.retire(*actionOwner, &detachedDelay));
	assert(!actionOwner->actionTargetAliveLocked() && !actionOwner->pinActionLocked());
	queue.reclaimQuiescent();
	assert(!queue.empty()); // The history action holds the retired owner alive.
	actionOwner->unpinAction();
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);
	auto* owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && !owner->hasCustomPatch() && !owner->hasScratch());
	auto patch = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	auto invalidLayout = patch;
	invalidLayout.modules[1].row = 0; // Bit Reduction overlaps the Input footprint.
	const int beforeInvalid = allocations;
	SoundRoutingOwner::PreparedEdit invalid;
	assert(owner->preparePatch(invalidLayout, true, invalid) == deluge::fx_routing::Error::InvalidModule);
	assert(allocations == beforeInvalid && !owner->hasCustomPatch());
	auto* tiny = SoundRoutingOwner::create(allocator, 1);
	auto tinyPatch = patch;
	tinyPatch.cables[0].gainMilliDb = -1000;
	SoundRoutingOwner::PreparedEdit tooSmall;
	assert(tiny->preparePatch(tinyPatch, true, tooSmall) == deluge::fx_routing::Error::BufferCapacity);
	assert(!tiny->hasCustomPatch() && !tiny->hasScratch());
	assert(queue.retire(*tiny));
	queue.reclaimQuiescent();
	SoundRoutingOwner::PreparedEdit canonical;
	assert(owner->preparePatch(patch, true, canonical) == deluge::fx_routing::Error::None);
	assert(canonical.commit() == deluge::fx_routing::Error::None && !owner->hasScratch());
	patch.cables[0].gainMilliDb = -12000;
	for (int failedAllocation = 1; failedAllocation <= 2; ++failedAllocation) {
		attempt = 0;
		failAt = failedAllocation;
		SoundRoutingOwner::PreparedEdit failed;
		assert(owner->preparePatch(patch, true, failed) == deluge::fx_routing::Error::NoMemory);
		assert(!owner->hasCustomPatch() && !owner->hasScratch());
	}
	failAt = 0;
	attempt = 0;
	SoundRoutingOwner::PreparedEdit first, stale;
	assert(owner->preparePatch(patch, true, first) == deluge::fx_routing::Error::None);
	assert(owner->preparePatch(patch, true, stale) == deluge::fx_routing::Error::None);
	assert(first.commit() == deluge::fx_routing::Error::None && owner->hasCustomPatch() && owner->hasScratch());
	assert(!owner->readyToAttach()); // A detached custom owner was not primed for a live Sound.
	assert(stale.commit() == deluge::fx_routing::Error::Busy);
	assert(queue.retire(*owner));
	assert(queue.retire(*owner)); // Repeated retirement must not link the owner twice.
	queue.reclaimQuiescent();
	assert(!queue.empty()); // A prepared edit keeps the retired owner alive.
	stale.cancel();
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	// Prepare every owner before committing any one of them. A later allocation
	// failure must leave both routes and their published resources unchanged.
	auto* firstOwner = SoundRoutingOwner::create(allocator, scratchBytes);
	auto* secondOwner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(firstOwner && secondOwner && firstOwner->markAttached() && secondOwner->markAttached());
	SoundRoutingOwner::PreparedEdit firstRoute, secondRoute;
	assert(firstOwner->preparePatch(patch, false, firstRoute) == deluge::fx_routing::Error::None);
	assert(secondOwner->preparePatch(patch, false, secondRoute) == deluge::fx_routing::Error::None);
	assert(firstRoute.commit() == deluge::fx_routing::Error::None && secondRoute.commit() == deluge::fx_routing::Error::None);
	SoundRoutingOwner::PreparedActivation firstActivation, secondActivation;
	assert(firstOwner->prepareActivation(true, firstActivation) == deluge::fx_routing::Error::None);
	attempt = 0; failAt = 1;
	assert(secondOwner->prepareActivation(true, secondActivation) == deluge::fx_routing::Error::NoMemory);
	failAt = 0;
	firstActivation.cancel();
	assert(!firstOwner->hasScratch() && !secondOwner->hasScratch());
	assert(firstOwner->generation() == 1 && secondOwner->generation() == 1);
	assert(firstOwner->prepareActivation(true, firstActivation) == deluge::fx_routing::Error::None);
	assert(secondOwner->prepareActivation(true, secondActivation) == deluge::fx_routing::Error::None);
	assert(firstActivation.canCommit() && secondActivation.canCommit());
	assert(firstActivation.commit() == deluge::fx_routing::Error::None);
	assert(secondActivation.commit() == deluge::fx_routing::Error::None);
	assert(firstOwner->hasScratch() && secondOwner->hasScratch());
	assert(queue.retire(*firstOwner) && queue.retire(*secondOwner));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	SoundRoutingOwner::PreparedEdit disabled;
	assert(owner->preparePatch(patch, false, disabled) == deluge::fx_routing::Error::None);
	assert(disabled.commit() == deluge::fx_routing::Error::None && owner->hasCustomPatch() && !owner->hasScratch());
	auto noScratch = owner->beginRender(true); // Even the first render must not select a route without scratch.
	assert(noScratch.transition->stage() == Transition::Stage::Stable && !noScratch.transition->current());
	owner->beginRender(false);
	noScratch = owner->beginRender(true);
	assert(noScratch.transition->stage() == Transition::Stage::Stable && !noScratch.transition->current());
	SoundRoutingOwner::PreparedEdit enable;
	assert(owner->preparePatch(patch, true, enable) == deluge::fx_routing::Error::None);
	assert(enable.commit() == deluge::fx_routing::Error::None && owner->hasScratch());
	const int allocationsBeforeRender = allocations;
	auto render = owner->beginRender(true);
	assert(render.domain == RoutingState::Domain::Sound && allocations == allocationsBeforeRender);
	assert(!queue.retire(*owner)); // Rendered Delay buffers must be transferred.
	Delay delay;
	assert(queue.retire(*owner, &delay));
	audioBusy = true;
	queue.reclaimQuiescent();
	assert(!queue.empty());
	audioBusy = false;
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	auto bypass = RoutingState::blankPatch();
	bypass.cableCount = 1;
	bypass.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(owner->primeForLiveSound());
	assert(!owner->primeForLiveSound());
	SoundRoutingOwner::PreparedEdit loadBypass;
	assert(owner->preparePatch(bypass, false, loadBypass) == deluge::fx_routing::Error::None);
	assert(loadBypass.commit() == deluge::fx_routing::Error::None);
	assert(!owner->readyToAttach()); // A disabled custom route has no prepared scratch.
	SoundRoutingOwner::PreparedEdit activateBypass;
	assert(owner->preparePatch(bypass, true, activateBypass) == deluge::fx_routing::Error::None);
	assert(activateBypass.commit() == deluge::fx_routing::Error::None);
	assert(owner->readyToAttach());
	assert(owner->markAttached());
	owner->beginRender(false); // The fixed path still has Delay while the feature is off.
	auto bypassRender = owner->beginRender(true);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) bypassRender.transition->nextGain();
	assert(bypassRender.transition->atSwitch());
	Delay bypassDelay;
	assert(bypassRender.delayHandoff->adopt(bypassDelay, bypassRender.generation) == DelayHandoff::Result::Applied);
	bypassRender.transition->finishSegment();
	// No sample clock and no live rate yet. Rewire twice during fade-in.
	SoundRoutingOwner::PreparedEdit silentAttach, silentDetach;
	assert(owner->preparePatch(RoutingState::defaultPatch(RoutingState::Domain::Sound), true, silentAttach, 0)
	       == deluge::fx_routing::Error::None);
	assert(silentAttach.commit() == deluge::fx_routing::Error::None);
	assert(owner->preparePatch(bypass, true, silentDetach, 0) == deluge::fx_routing::Error::None);
	assert(silentDetach.commit() == deluge::fx_routing::Error::None);
	assert(bypassRender.transition->stage() == Transition::Stage::FadeIn);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) bypassRender.transition->nextGain();
	bypassRender.transition->finishSegment();
	owner->service();
	auto deferred = owner->beginRender(false); // No handoff yet: retain the playing graph.
	assert(deferred.transition->stage() == Transition::Stage::Stable && deferred.transition->current());
	SoundRoutingOwner::PreparedEdit deactivateBypass;
#ifndef FX_OWNER_REAL_DELAY
	const int previousInitializations = delayInitializations;
#else
	const auto previousInitializations = fx_test_allocations;
#endif
	assert(owner->preparePatch(bypass, false, deactivateBypass, 536870912) == deluge::fx_routing::Error::None);
#ifndef FX_OWNER_REAL_DELAY
	assert(delayInitializations == previousInitializations + 1);
#else
	assert(fx_test_allocations == previousInitializations + 1);
#endif
	assert(deactivateBypass.commit() == deluge::fx_routing::Error::None);
	bypassRender = owner->beginRender(false);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) bypassRender.transition->nextGain();
	assert(bypassRender.transition->atSwitch());
#ifdef FX_OWNER_REAL_DELAY
	const auto beforeRenderAllocations = fx_test_allocations;
	const auto beforeRenderFrees = fx_test_deallocations;
#endif
	assert(bypassRender.delayHandoff->adopt(bypassDelay, bypassRender.generation) == DelayHandoff::Result::Applied);
	bypassRender.transition->finishSegment();
#ifdef FX_OWNER_REAL_DELAY
	assert(bypassDelay.secondaryBuffer.isActive());
	assert(fx_test_allocations == beforeRenderAllocations && fx_test_deallocations == beforeRenderFrees);
#endif
	assert(queue.retire(*owner, &bypassDelay));
#ifdef FX_OWNER_REAL_DELAY
	assert(!bypassDelay.secondaryBuffer.isActive() && fx_test_deallocations == beforeRenderFrees);
#endif
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);
#ifdef FX_OWNER_REAL_DELAY
	assert(fx_test_allocations == fx_test_deallocations);
#endif

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	owner->beginRender(true);
	SoundRoutingOwner::PreparedEdit pendingPanic;
	assert(owner->preparePatch(bypass, true, pendingPanic) == deluge::fx_routing::Error::None);
	assert(pendingPanic.commit() == deluge::fx_routing::Error::None);
	auto panicRender = owner->beginRender(true);
	assert(panicRender.transition->stage() == Transition::Stage::FadeOut);
	owner->panic(true);
	panicRender = owner->beginRender(true);
	assert(panicRender.transition->stage() == Transition::Stage::Stable && !panicRender.delayHandoff->pending());
	owner->service();
	Delay panicDelay;
	assert(queue.retire(*owner, &panicDelay));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	auto* copy = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner->identity() != copy->identity());
	SoundRoutingOwner::PreparedEdit sourceEdit, copyEdit;
	assert(owner->preparePatch(patch, false, sourceEdit) == deluge::fx_routing::Error::None);
	assert(sourceEdit.commit() == deluge::fx_routing::Error::None);
	assert(copy->preparePatch(owner->patch(), true, copyEdit) == deluge::fx_routing::Error::None);
	assert(copyEdit.commit() == deluge::fx_routing::Error::None);
	auto copyPatch = copy->patch();
	copyPatch.cables[0].gainMilliDb = -24000;
	SoundRoutingOwner::PreparedEdit changeCopy;
	assert(copy->preparePatch(copyPatch, true, changeCopy) == deluge::fx_routing::Error::None);
	assert(changeCopy.commit() == deluge::fx_routing::Error::None);
	assert(owner->patch().cables[0].gainMilliDb == -12000 && copy->patch().cables[0].gainMilliDb == -24000);
	assert(queue.retire(*owner) && queue.retire(*copy));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	releaseOwner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(queue.retire(*owner));
	retireDuringRelease = &queue;
	queue.reclaimQuiescent();
	assert(!queue.empty() && !locked);
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	auto* source = SoundRoutingOwner::create(allocator, scratchBytes);
	auto* destination = SoundRoutingOwner::create(allocator, scratchBytes);
	SoundRoutingOwner::PreparedEdit setSource;
	assert(source->preparePatch(patch, false, setSource) == deluge::fx_routing::Error::None);
	assert(setSource.commit() == deluge::fx_routing::Error::None);
	retiringOwner = source;
	retireDuringAllocation = &queue;
	SoundRoutingOwner::PreparedEdit copyFromRetired;
	assert(destination->preparePatch(source->patch(), true, copyFromRetired) == deluge::fx_routing::Error::None);
	assert(queue.empty()); // The source was reclaimed inside the yielding allocation.
	assert(copyFromRetired.commit() == deluge::fx_routing::Error::None);
	assert(destination->patch().cables[0].gainMilliDb == -12000);
	assert(queue.retire(*destination));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	source = SoundRoutingOwner::create(allocator, scratchBytes);
	SoundRoutingOwner::PreparedEdit copySource;
	assert(source->preparePatch(patch, false, copySource) == deluge::fx_routing::Error::None);
	assert(copySource.commit() == deluge::fx_routing::Error::None);
	const Patch snapshot = source->patch(); // The Sound copy path takes this before allocations can yield.
	retiringOwner = source;
	retireDuringAllocation = &queue;
	SoundRoutingOwner* copied = nullptr;
	assert(SoundRoutingOwner::createPreparedForLive(allocator, scratchBytes, snapshot, copied)
	       == deluge::fx_routing::Error::None);
	assert(queue.empty() && copied && copied->patch().cables[0].gainMilliDb == -12000);
	assert(copied->discardUnattached());
	assert(allocations == releases);

	// A feature toggle can reuse an already-prepared bypass handoff, or cancel
	// it if the setting is reversed before audio starts the transition.
	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->primeForLiveSound());
	SoundRoutingOwner::PreparedEdit pendingRoute;
	assert(owner->preparePatch(bypass, true, pendingRoute) == deluge::fx_routing::Error::None);
	assert(pendingRoute.commit() == deluge::fx_routing::Error::None && owner->markAttached());
	const auto routeGeneration = owner->generation();
	SoundRoutingOwner::PreparedActivation reuse;
	assert(owner->prepareActivation(true, reuse) == deluge::fx_routing::Error::None);
	assert(reuse.commit() == deluge::fx_routing::Error::None && owner->generation() == routeGeneration);
	SoundRoutingOwner::PreparedActivation reverse;
	assert(owner->prepareActivation(false, reverse) == deluge::fx_routing::Error::None);
	assert(reverse.commit() == deluge::fx_routing::Error::None && owner->generation() == routeGeneration);
	owner->service();
	SoundRoutingOwner::PreparedActivation on;
	assert(owner->prepareActivation(true, on) == deluge::fx_routing::Error::None);
	assert(on.commit() == deluge::fx_routing::Error::None);
	auto active = owner->beginRender(true);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) active.transition->nextGain();
	Delay toggleDelay;
	assert(active.delayHandoff->adopt(toggleDelay, active.generation) == DelayHandoff::Result::Applied);
	active.transition->finishSegment();
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) active.transition->nextGain();
	active.transition->finishSegment();
	owner->service();
	SoundRoutingOwner::PreparedActivation missingRate;
	assert(owner->prepareActivation(false, missingRate) == deluge::fx_routing::Error::Busy);
	SoundRoutingOwner::PreparedActivation off;
	assert(owner->prepareActivation(false, off, 536870912) == deluge::fx_routing::Error::None);
	assert(off.commit() == deluge::fx_routing::Error::None);
	active = owner->beginRender(false);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) active.transition->nextGain();
	assert(active.delayHandoff->adopt(toggleDelay, active.generation) == DelayHandoff::Result::Applied);
	active.transition->finishSegment();
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) active.transition->nextGain();
	active.transition->finishSegment();
	owner->service();
	assert(queue.retire(*owner, &toggleDelay));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->primeForLiveSound());
	SoundRoutingOwner::PreparedEdit queuedRoute;
	assert(owner->preparePatch(bypass, true, queuedRoute) == deluge::fx_routing::Error::None);
	assert(queuedRoute.commit() == deluge::fx_routing::Error::None && owner->markAttached());
	auto queuedRender = owner->beginRender(true);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) queuedRender.transition->nextGain();
	Delay queuedDelay;
	assert(queuedDelay.primaryBuffer.init(536870912) == ::Error::NONE);
#ifdef FX_OWNER_REAL_DELAY
	const auto delayReleasesBeforeQueue = fx_test_deallocations;
#endif
	assert(queuedRender.delayHandoff->adopt(queuedDelay, queuedRender.generation) == DelayHandoff::Result::Applied);
	const int releasesBeforeQueue = releases;
	serviceQueue.enqueue(*owner);
	serviceQueue.enqueue(*owner); // Repeated notifications must not link the node twice.
	assert(releases == releasesBeforeQueue);
#ifdef FX_OWNER_REAL_DELAY
	assert(fx_test_deallocations == delayReleasesBeforeQueue);
#endif
	assert(queue.retire(*owner, &queuedDelay));
	queue.reclaimQuiescent();
	assert(!queue.empty()); // The service queue still owns a pin.
	audioBusy = true;
	serviceQueue.serviceQuiescent();
	queue.reclaimQuiescent();
	assert(!queue.empty());
	audioBusy = false;
#ifdef FX_OWNER_REAL_DELAY
	reentrantServiceOwner = owner;
	fx_test_before_deallocate = reenterService;
#endif
	serviceQueue.serviceQuiescent();
#ifdef FX_OWNER_REAL_DELAY
	assert(reenteredService && fx_test_deallocations == delayReleasesBeforeQueue + 1);
#endif
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->markAttached());
	SoundRoutingOwner::PreparedEdit disabledRoute;
	assert(owner->preparePatch(patch, false, disabledRoute) == deluge::fx_routing::Error::None);
	assert(disabledRoute.commit() == deluge::fx_routing::Error::None);
	owner->beginRender(false);
	attempt = 0; failAt = 1;
	SoundRoutingOwner::PreparedActivation allocationFailure;
	assert(owner->prepareActivation(true, allocationFailure) == deluge::fx_routing::Error::NoMemory);
	assert(!owner->hasScratch() && owner->generation() == 1);
	failAt = 0;
	SoundRoutingOwner::PreparedActivation allocateScratch;
	assert(owner->prepareActivation(true, allocateScratch) == deluge::fx_routing::Error::None);
	assert(allocateScratch.commit() == deluge::fx_routing::Error::None && owner->hasScratch());
	Delay disabledDelay;
	assert(queue.retire(*owner, &disabledDelay));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->markAttached());
	SoundRoutingOwner::PreparedEdit staleBase;
	assert(owner->preparePatch(patch, false, staleBase) == deluge::fx_routing::Error::None);
	assert(staleBase.commit() == deluge::fx_routing::Error::None);
	SoundRoutingOwner::PreparedActivation staleActivation;
	assert(owner->prepareActivation(true, staleActivation) == deluge::fx_routing::Error::None);
	auto newerPatch = patch;
	newerPatch.cables[0].gainMilliDb = -3000;
	SoundRoutingOwner::PreparedEdit newerEdit;
	assert(owner->preparePatch(newerPatch, false, newerEdit) == deluge::fx_routing::Error::None);
	assert(newerEdit.commit() == deluge::fx_routing::Error::None);
	assert(!staleActivation.canCommit());
	staleActivation.cancel();
	retiringOwner = owner;
	retireDuringAllocation = &queue;
	SoundRoutingOwner::PreparedActivation retiredActivation;
	assert(owner->prepareActivation(true, retiredActivation) == deluge::fx_routing::Error::Busy);
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	retiringOwner = owner;
	retireDuringAllocation = &queue;
	SoundRoutingOwner::PreparedEdit yielded;
	assert(owner->preparePatch(patch, true, yielded) == deluge::fx_routing::Error::Busy);
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	// Rendering can begin while preparation allocates, without changing the
	// graph generation. The old rendered-state snapshot must not be accepted.
	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->markAttached());
	renderDuringAllocation = owner;
	SoundRoutingOwner::PreparedEdit firstRenderDuringEdit;
	assert(owner->preparePatch(patch, true, firstRenderDuringEdit) == deluge::fx_routing::Error::Busy);
	Delay firstRenderDelay;
	assert(queue.retire(*owner, &firstRenderDelay));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	// An actual graph transition can complete while a transaction is prepared,
	// yet leave the graph generation unchanged. Its previous Delay topology is
	// part of the transaction and must be checked again at commit.
	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->markAttached());
	SoundRoutingOwner::PreparedEdit topologyBase;
	assert(owner->preparePatch(bypass, true, topologyBase) == deluge::fx_routing::Error::None);
	assert(topologyBase.commit() == deluge::fx_routing::Error::None);
	owner->beginRender(false);
	const auto topologyGeneration = owner->generation();
	SoundRoutingOwner::PreparedEdit staleTopologyEdit;
	assert(owner->preparePatch(patch, true, staleTopologyEdit, 536870912) == deluge::fx_routing::Error::None);
	SoundRoutingOwner::PreparedActivation switchOn;
	assert(owner->prepareActivation(true, switchOn, 536870912) == deluge::fx_routing::Error::None);
	assert(switchOn.commit() == deluge::fx_routing::Error::None);
	auto topologyRender = owner->beginRender(true);
	Delay topologyDelay;
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) topologyRender.transition->nextGain();
	assert(topologyRender.delayHandoff->adopt(topologyDelay, topologyRender.generation) == DelayHandoff::Result::Applied);
	assert(topologyRender.transition->finishSegment());
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) topologyRender.transition->nextGain();
	topologyRender.transition->finishSegment();
	owner->service();
	assert(owner->generation() == topologyGeneration && !staleTopologyEdit.canCommit());
	staleTopologyEdit.cancel();
	SoundRoutingOwner::PreparedActivation staleTopologyActivation;
	assert(owner->prepareActivation(false, staleTopologyActivation, 536870912) == deluge::fx_routing::Error::None);
	SoundRoutingOwner::PreparedActivation switchOff;
	assert(owner->prepareActivation(false, switchOff, 536870912) == deluge::fx_routing::Error::None);
	assert(switchOff.commit() == deluge::fx_routing::Error::None);
	topologyRender = owner->beginRender(false);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) topologyRender.transition->nextGain();
	assert(topologyRender.delayHandoff->adopt(topologyDelay, topologyRender.generation) == DelayHandoff::Result::Applied);
	assert(topologyRender.transition->finishSegment());
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) topologyRender.transition->nextGain();
	topologyRender.transition->finishSegment();
	owner->service();
	assert(owner->generation() == topologyGeneration && !staleTopologyActivation.canCommit());
#ifdef FX_OWNER_REAL_DELAY
	cancelOwner = owner;
	cancelActivationDuringRelease = &staleTopologyActivation;
	const int beforeHandoffReentry = recursiveCancellations;
	fx_test_before_deallocate = reenterActivationCancellation;
#endif
	staleTopologyActivation.cancel();
#ifdef FX_OWNER_REAL_DELAY
	assert(recursiveCancellations == beforeHandoffReentry + 1);
	cancelActivationDuringRelease = nullptr;
#endif
	assert(queue.retire(*owner, &topologyDelay));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);

	owner = SoundRoutingOwner::create(allocator, scratchBytes);
	assert(owner && owner->markAttached());
	SoundRoutingOwner::PreparedEdit recursiveEdit;
	assert(owner->preparePatch(patch, true, recursiveEdit) == deluge::fx_routing::Error::None);
	cancelOwner = owner;
	cancelPatch = &patch;
	cancelEditDuringRelease = &recursiveEdit;
	const int beforeEditReentry = recursiveCancellations;
	recursiveEdit.cancel();
	assert(recursiveCancellations == beforeEditReentry + 2); // Scratch and graph storage.
	cancelEditDuringRelease = nullptr;
	assert(owner->preparePatch(patch, false, recursiveEdit) == deluge::fx_routing::Error::None);
	assert(recursiveEdit.commit() == deluge::fx_routing::Error::None);
	SoundRoutingOwner::PreparedActivation recursiveActivation;
	assert(owner->prepareActivation(true, recursiveActivation) == deluge::fx_routing::Error::None);
	cancelActivationDuringRelease = &recursiveActivation;
	const int beforeActivationReentry = recursiveCancellations;
	recursiveActivation.cancel();
	assert(recursiveCancellations == beforeActivationReentry + 1);
	cancelActivationDuringRelease = nullptr;
	assert(owner->prepareActivation(true, recursiveActivation) == deluge::fx_routing::Error::None);
	recursiveActivation.cancel();
	assert(queue.retire(*owner));
	queue.reclaimQuiescent();
	assert(queue.empty() && allocations == releases);
}
