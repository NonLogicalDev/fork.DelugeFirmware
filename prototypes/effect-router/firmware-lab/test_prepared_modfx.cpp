#include "prepared_modfx.h"
#include "processing/fx_routing/transition.h"
#include <cassert>
#include <cstdlib>
#include <cstring>

struct FactoryState { int allocs{}, frees{}, created{}, destroyed{}; bool failAlloc{}, failGrain{}, grainReady{true}; };
static void* allocate(void* context, size_t size) {
	auto& state = *static_cast<FactoryState*>(context); ++state.allocs;
	return state.failAlloc ? nullptr : std::malloc(size);
}
static void release(void* context, void* memory) {
	++static_cast<FactoryState*>(context)->frees; std::free(memory);
}
static GranularProcessor* createGrain(void* context) {
	auto& state = *static_cast<FactoryState*>(context); ++state.created;
	return state.failGrain ? nullptr : reinterpret_cast<GranularProcessor*>(std::malloc(1));
}
static bool grainReady(void* context, const GranularProcessor*) { return static_cast<FactoryState*>(context)->grainReady; }
static void destroyGrain(void* context, GranularProcessor* grain) {
	++static_cast<FactoryState*>(context)->destroyed; std::free(grain);
}
int main() {
	using namespace deluge::fx_routing;
	uint32_t generation = 99;
	assert(nextProcessorGeneration(1, generation) && generation == 2);
	assert(!nextProcessorGeneration(UINT32_MAX, generation) && generation == 2);
	FactoryState state;
	ModFXResourceFactory factory{&state, allocate, release, createGrain, grainReady, destroyGrain};
	StereoSample oldBuffer[1]{{123, -456}};
	StereoSample* playingBuffer = oldBuffer;
	ModFXType playingType = ModFXType::PHASER;
	{
		PreparedModFX prepared(factory);
		state.failAlloc = true;
		assert(!prepared.prepare(ModFXType::CHORUS));
		assert(playingType == ModFXType::PHASER && playingBuffer == oldBuffer && oldBuffer[0].l == 123);
		state.failAlloc = false;
		assert(prepared.prepare(ModFXType::CHORUS) && prepared.ready());
		for (int i = 0; i < kModFXBufferSize; ++i) assert(prepared.buffer()[i].l == 0 && prepared.buffer()[i].r == 0);
		assert(playingType == ModFXType::PHASER && playingBuffer == oldBuffer);
		state.failGrain = true;
		assert(!prepared.prepare(ModFXType::GRAIN));
		assert(state.frees == 1 && playingBuffer == oldBuffer);
		state.failGrain = false; state.grainReady = false;
		assert(!prepared.prepare(ModFXType::GRAIN));
		assert(state.destroyed == 1 && playingBuffer == oldBuffer);
		state.grainReady = true;
		assert(prepared.prepare(ModFXType::GRAIN) && prepared.grain());
	}
	assert(state.created == 3 && state.destroyed == 2);
	assert(playingType == ModFXType::PHASER && playingBuffer == oldBuffer);
	{
		PreparedModFX prepared(factory);
		assert(prepared.prepare(ModFXType::CHORUS));
		DetachedModFX detached{};
		assert(prepared.take(detached) && detached.type == ModFXType::CHORUS && detached.buffer);
		assert(!prepared.ready() && !prepared.take(detached));
		release(&state, detached.buffer);
	}
	// A change of processor settings must cross the fade boundary even when
	// the graph plan is unchanged. A failed preparation never requests one.
	RoutingState::Storage graphStorage{};
	RoutingState graph(graphStorage);
	Transition transition;
	transition.panic(graph, true, 1);
	PreparedModFX prepared(factory);
	state.failAlloc = true;
	assert(!prepared.prepare(ModFXType::CHORUS));
	assert(transition.stage() == Transition::Stage::Stable && transition.processorGeneration() == 1);
	state.failAlloc = false;
	assert(prepared.prepare(ModFXType::CHORUS));
	transition.poll(graph, true, 2);
	assert(transition.stage() == Transition::Stage::FadeOut);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) transition.nextGain();
	assert(transition.atSwitch() && transition.fadeCursor().gain == 0);
	assert(playingType == ModFXType::PHASER && playingBuffer == oldBuffer);
	// A stale owner rejects the handoff at silence and leaves old resources in
	// place while the transition fades the old branch back in.
	transition.rejectSwitch();
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) transition.nextGain();
	transition.finishSegment();
	assert(transition.processorGeneration() == 1 && playingBuffer == oldBuffer);
	transition.poll(graph, true, 2);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) transition.nextGain();
	assert(transition.atSwitch());
	DetachedModFX next{};
	assert(prepared.take(next));
	playingBuffer = next.buffer; playingType = next.type;
	assert(transition.finishSegment() && transition.processorGeneration() == 2);
	// Simulate an outstanding reader of the old processor: release is deferred
	// until after that reader stops. The fixture does not implement that lease.
	assert(oldBuffer[0].l == 123 && oldBuffer[0].r == -456);
	for (unsigned i = 0; i < Transition::kFadeFrames; ++i) transition.nextGain();
	transition.finishSegment();
	assert(transition.stage() == Transition::Stage::Stable && playingType == ModFXType::CHORUS);
	release(&state, playingBuffer);
}
