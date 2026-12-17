// SPDX-License-Identifier: GPL-3.0-or-later
#include "processing/fx_routing/audio_routing_owner.h"
#include "gui/ui/fx_routing_editor_state.h"
#include <cstdlib>
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}
#include "model/global_effectable/global_effectable_for_clip.h"
#include "model/fx_routing/render_context.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace fx = deluge::fx_routing;
namespace params = deluge::modulation::params;

class TestTrack final : public GlobalEffectableForClip {
public:
	Output* toOutput() override { return nullptr; }
	using GlobalEffectableForClip::renderOutput;
	using ModControllableAudio::processFX;
	bool renderGlobalEffectableForClip(ModelStackWithTimelineCounter*, std::span<StereoSample> block, int32_t*, int32_t*,
	                                   int32_t, int32_t, bool, bool, int32_t, int32_t, int32_t) override {
		for (auto& sample : block) {
			const int32_t v = (position++ & 8) ? (1 << 23) : -(1 << 23);
			sample = {v, -v};
		}
		return true;
	}
	uint32_t position{};
};

static uint64_t render(OutputType type, int16_t depth, bool enabled, uint32_t rate = 0x00100000, uint8_t shape = 1,
                       uint16_t disconnected = 0, bool leftOnly = false, bool constant = false) {
	TestTrack track;
	ParamManager paramsManager;
	assert(paramsManager.setupUnpatched() == Error::NONE);
	GlobalEffectable::initParams(&paramsManager);
	auto* values = paramsManager.getUnpatchedParamSet();
	constexpr auto bass = params::UNPATCHED_BASS;
	values->params[bass].setCurrentValueBasicForSetup(0);
	track.delay.syncLevel = SYNC_LEVEL_NONE;
	auto patch = fx::RoutingState::defaultPatch();
	if (disconnected) {
		int kept = 0;
		for (int i = 0; i < patch.cableCount; ++i) {
			const auto& edge = patch.cables[i];
			if (edge.from.module != disconnected && edge.to.module != disconnected)
				patch.cables[kept++] = edge;
			else if (leftOnly && edge.to.port == fx::Port::RightInput)
				patch.cables[kept++] = edge;
		}
		patch.cableCount = kept;
	}
	if (constant) {
		patch.modules[patch.moduleCount++] = {.id = 257, .type = fx::ModuleType::Value, .page = 3, .valuePercent = 50};
		patch.cables[patch.cableCount++] = {{257, fx::Port::ControlOutput}, {fx::kEqualizerId, fx::Port::EqualizerBass}, depth, false};
		patch.cables[patch.cableCount++] = {{257, fx::Port::ControlOutput}, {fx::kEqualizerId, fx::Port::EqualizerTreble}, static_cast<int16_t>(-depth), false};
	}
	else if (enabled) {
		patch.modules[patch.moduleCount++] = {.id = 256, .type = fx::ModuleType::Lfo, .page = 3, .runtimeIdentity = 0,
		                                                 .lfoRate = rate, .lfoShape = shape};
		patch.cables[patch.cableCount++] = {{256, fx::Port::ControlOutput}, {fx::kEqualizerId, fx::Port::EqualizerBass}, depth, false};
	}
	const fx::AudioRoutingOwner::Allocator allocator{std::malloc, std::free};
	auto* owner = fx::AudioRoutingOwner::create(allocator, (fx::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample));
	auto* initial = fx::AudioRoutingOwner::InitialPreparation::create(allocator);
	assert(owner && initial && initial->snapshotLocked(patch));
	assert(owner->prepareInitial(*initial, true) == fx::Error::None);
	assert(initial->discard());
	owner->transition().panic(owner->state(), true);
	auto routing = owner->renderContext(nullptr);
	assert((routing.control != nullptr) == enabled);
	bool heardRight = false;
	uint64_t digest = 1469598103934665603ull;
	for (int block = 0; block < 16; ++block) {
		std::array<StereoSample, 64> output{};
		std::array<int32_t, 64> reverb{};
		routing.reverbBuffer = reverb.data();
		track.renderOutput(nullptr, &paramsManager, output, reverb.data(), 1 << 27, 0, false, true,
		                   type, nullptr, &routing);
		for (auto sample : output) {
			if (disconnected) assert(sample.l == 0 && (leftOnly || sample.r == 0));
			heardRight |= sample.r != 0;
			digest = (digest ^ static_cast<uint32_t>(sample.l)) * 1099511628211ull;
			digest = (digest ^ static_cast<uint32_t>(sample.r)) * 1099511628211ull;
		}
		if (constant) {
			assert(routing.control->apply(0, fx::Port::EqualizerBass) == int64_t(INT32_MAX / 2) * depth / 100);
			assert(routing.control->apply(0, fx::Port::EqualizerTreble) == -routing.control->apply(0, fx::Port::EqualizerBass));
			assert(routing.control->apply(0, fx::Port::EqualizerBassFreq) == 0);
		}
		assert(values->getValue(bass) == 0);
	}
	if (leftOnly) assert(heardRight);
	assert(owner->discardUnattached());
	return digest;
}

static int32_t sample(fx::ControlRuntime& runtime, uint32_t identity) {
	fx::Plan plan{};
	plan.count = 1;
	plan.instructions[0] = {.op = fx::Op::Lfo, .input = 0, .moduleId = 256, .gainQ27 = static_cast<int32_t>(identity)};
	runtime.beginSegment(plan);
	assert(runtime.render(0, 256, identity, 64, 0x00100000, 1));
	assert(runtime.add(0, 100, fx::Port::EqualizerBass));
	return runtime.apply(0, fx::Port::EqualizerBass);
}

static void identities() {
	fx::ControlRuntime first, second;
	assert(sample(first, 1) == sample(second, 1));
	(void)sample(first, 1);
	// A separately owned, fresh LFO and a same-ID replacement start identically.
	const auto fresh = sample(second, 2);
	assert(sample(first, 2) == fresh);
	// The prior instance survives a plan transition that temporarily used its replacement.
	const auto firstOld = sample(first, 1);
	(void)sample(second, 1);
	assert(firstOld == sample(second, 1));
	// Repeated replacements reclaim only inactive slots and do not exhaust the runtime.
	for (uint32_t identity = 3; identity < 80; ++identity) (void)sample(first, identity);
}

static bool rejectRuntime;
static int outstanding;
static void* allocate(size_t bytes) {
	if (rejectRuntime && bytes == sizeof(fx::ControlRuntime)) return nullptr;
	auto* result = std::malloc(bytes);
	if (result) ++outstanding;
	return result;
}
static void release(void* memory) {
	if (memory) --outstanding;
	std::free(memory);
}

static void publication() {
	using Owner = fx::AudioRoutingOwner;
	const Owner::Allocator allocator{allocate, release};
	fx::AudioRoutingRegistry registry;
	int output{}, song{};
	auto* owner = Owner::create(allocator, (fx::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample));
	auto* initial = Owner::InitialPreparation::create(allocator);
	auto patch = fx::RoutingState::defaultPatch();
	assert(owner && initial && initial->snapshotLocked(patch));
	assert(owner->prepareInitial(*initial, true) == fx::Error::None && !owner->control());
	assert(initial->discard() && owner->attachInSongLocked(registry, &output, &song));
	patch.modules[patch.moduleCount++] = {.id = 256, .type = fx::ModuleType::Lfo, .page = 3};
	patch.cables[patch.cableCount++] = {{256, fx::Port::ControlOutput}, {fx::kEqualizerId, fx::Port::EqualizerBass}, 75, false};
	using Editor = deluge::gui::fx_routing::EditorState;
	Editor editor;
	assert(editor.open(fx::RoutingState::defaultPatch()));
	const auto slot = patch.moduleCount - 1;
	assert(editor.replacePatch(patch) == Editor::Result::Changed);
	const auto first = editor.draft().modules[slot].runtimeIdentity;
	assert(first && !patch.modules[slot].runtimeIdentity);
	assert(editor.replacePatch(patch) == Editor::Result::Changed);
	assert(editor.draft().modules[slot].runtimeIdentity != first);
	assert(editor.configureControlLfo(256, 0x00200000, 1) == Editor::Result::Changed);
	assert(editor.lastValidPlan().hasControl);
	const int original = outstanding;
	for (int attempt = 0; attempt < 3; ++attempt) {
		auto* edit = Owner::PreparedEdit::create(allocator);
		assert(edit && edit->snapshotLocked(registry, *owner, &song, patch, true, 0));
		rejectRuntime = attempt == 0;
		assert(edit->prepare() == (rejectRuntime ? fx::Error::NoMemory : fx::Error::None));
		rejectRuntime = false;
		assert(!owner->control() && !owner->state().hasCustomPatch());
		if (attempt == 2) assert(edit->commitLocked(&song, true, 0) == fx::Error::None);
		assert(edit->discard());
		if (attempt < 2) assert(outstanding == original && !owner->control());
	}
	assert(owner->control() && owner->state().hasCustomPatch());
	const auto& saved = owner->state().patch();
	assert(saved.modules[saved.moduleCount - 1].runtimeIdentity != 0);
	Delay delay;
	assert(owner->retireLocked(registry, delay));
	assert(registry.claimReclaimLocked() == owner);
	assert(owner->destroyClaimed() && !outstanding);
}

static void tails(bool infinite) {
	using namespace deluge::fx_routing;
	TestTrack track;
	ParamManager pm;
	assert(pm.setupUnpatched() == ::Error::NONE);
	ModControllableAudio::initParams(&pm);
	track.delay.syncLevel = SYNC_LEVEL_NONE;
	RoutingState::Storage storage;
	RoutingState graph(storage);
	Transition transition;
	GainRamps gains;
	DelayHandoff handoff;
	const Plan* previous = nullptr;
	std::array<StereoSample, (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES> scratch{};
	RenderContext routing{&transition, &gains, &previous, &handoff, 0, scratch};
	auto patch = RoutingState::blankPatch();
	patch.modules[patch.moduleCount++] = {kDelayId, ModuleType::Delay, 0, 0, 1};
	patch.cables[0] = {{kDelayId, Port::DelayWet}, {kOutputId, Port::Input}, 0, false};
	patch.cables[1] = {{kInputId, Port::Output}, {kDelayId, Port::Input}, 0, false};
	auto wire = [&](int count) {
		patch.cableCount = count;
		assert(graph.setPatch(patch) == fx::Error::None);
		transition.poll(graph, true);
		assert(Transition::usesDelay(graph.acquirePlan().get()));
	};
	auto play = [&](int blocks, bool impulse = false) {
		bool heard = false;
		while (blocks--) {
			std::array<StereoSample, 64> block{};
			if (impulse) block[0] = {1 << 25, 1 << 25};
			Delay::State state{.userDelayRate = 536870912,
			                   .delayFeedbackAmount = infinite ? 1050000000 : 850000000, .analog_saturation = 5};
			const bool fed = Transition::feedsDelay(transition.current());
			track.delay.setupWorkingState(state, 1u << 24, fed);
			int32_t volume = 1 << 27;
			track.processFX(block, ModFXType::NONE, 0, 0, state, &volume, &pm, true, 0, &routing);
			for (auto s : block) heard |= s.l || s.r;
			impulse = false;
		}
		return heard;
	};
	wire(2);
	transition.panic(graph, true);
	play(16);
	play(1, true);
	wire(1);
	play(4);
	assert(play(12));
	wire(0);
	play(4);
	assert(!play(12) && track.delay.isActive());
	wire(1);
	play(4);
	assert(play(12));
	if (infinite) {
		wire(0);
		play(700);
		assert(transition.delayTail.asleep());
		wire(1);
	}
	play(700);
	assert(!play(10));
	assert(!track.delay.isActive());
}

int main() {
	functionsInit();
	tails(false);
	tails(true);
	std::puts("Delay: drain, silent grace, reconnect, finite sleep and hidden infinite expiry passed");
	publication();
	identities();
	for (const auto type : {OutputType::KIT, OutputType::AUDIO}) {
		const auto reference = render(type, 0, false);
		for (auto id : {fx::kInputId, fx::kOutputId}) assert(reference != render(type, 0, false, 0, 1, id));
		render(type, 0, false, 0, 1, fx::kOutputId, true);
		assert(reference == render(type, 0, true));
		assert(reference != render(type, 60, true, 0, 1, 0, false, true));
		const auto positive = render(type, 100, true);
		const auto negative = render(type, -100, true);
		assert(reference != positive && reference != negative && positive != negative);
		assert(positive != render(type, 100, true, 0x00200000, 1));
		assert(positive != render(type, 100, true, 0x00100000, 3));
	}
	std::puts("Audio and Kit: unwired IN, OUT, left OUT, LFO depth, shape, rate, owner state and unchanged Bass base passed");
}
