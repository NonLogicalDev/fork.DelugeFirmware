#define main shared_reference_main
#include "shared_stage/render.cpp"
#undef main
#include "storage/fx_routing_preset_change.h"
#include "modulation/params/param_node.h"
#include <cassert>

extern "C" void notifyAutomation(void*, ParamManager*, bool)
    __asm__("__ZN4View29notifyParamAutomationOccurredEP12ParamManagerb");
extern "C" void notifyAutomation(void*, ParamManager*, bool) {}
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}

static void checkNodes(AutoParam& param, int firstPos, int firstValue, int secondPos, int secondValue) {
	auto& nodes = param.nodes;
	assert(nodes.getNumElements() == 2);
	assert(nodes.getElement(0)->pos == firstPos && nodes.getElement(0)->value == firstValue);
	assert(nodes.getElement(1)->pos == secondPos && nodes.getElement(1)->value == secondValue);
}

int main() {
	functionsInit();
	using namespace deluge::fx_routing;
	using namespace deluge::modulation::params;
	TestTrack source, destination;
	ParamManagerForTimeline sourceManager, destManager;
	assert(sourceManager.setupUnpatched() == ::Error::NONE);
	assert(destManager.setupUnpatched() == ::Error::NONE);
	GlobalEffectable::initParams(&sourceManager);
	GlobalEffectable::initParams(&destManager);
	auto& sourceBass = sourceManager.getUnpatchedParamSet()->params[UNPATCHED_BASS];
	auto& destBass = destManager.getUnpatchedParamSet()->params[UNPATCHED_BASS];
	sourceBass.setCurrentValueBasicForSetup(123456);
	destBass.setCurrentValueBasicForSetup(654321);
	assert(sourceBass.setNodeAtPos(7, 111, false) >= 0);
	assert(sourceBass.setNodeAtPos(14, 222, false) >= 0);
	assert(destBass.setNodeAtPos(3, 333, false) >= 0);
	assert(destBass.setNodeAtPos(21, 444, false) >= 0);
	GraphPreset preset{};
	auto graph = RoutingState::defaultPatch(RoutingState::Domain::Audio);
	assert(captureNativeValues(graph, RoutingState::Domain::Audio, sourceManager, preset));
	assert(captureProcessorSettings(source, preset));
	alignas(std::max_align_t) char storage[MODEL_STACK_MAX_SIZE]{};
	auto* stack = setupModelStackWithThreeMainThingsButNoNoteRow(storage, nullptr, &destination, nullptr, &destManager);
	auto* change = PresetChange::create(preset, RoutingState::Domain::Audio, destManager, destination);
	assert(change);
	for (bool redo : {true, false, true}) {
		assert(change->ready(redo, destManager, destination));
		assert(change->apply(redo, stack, destManager, destination));
		assert(destBass.getCurrentValue() == (redo ? 123456 : 654321));
		checkNodes(destBass, 3, 333, 21, 444);
		checkNodes(sourceBass, 7, 111, 14, 222);
	}
	change->destroy();
}
