#define main shared_reference_main
#include "shared_stage/render.cpp"
#undef main
#include "storage/fx_routing_preset_change.h"
#include <cassert>

static int notifications = 0;
extern "C" void notifyAutomation(void*, ParamManager*, bool) __asm__("__ZN4View29notifyParamAutomationOccurredEP12ParamManagerb");
extern "C" void notifyAutomation(void*, ParamManager*, bool) { ++notifications; }

int main() {
	functionsInit();
	TestTrack track;
	ParamManagerForTimeline manager;
	assert(manager.setupUnpatched() == ::Error::NONE);
	GlobalEffectable::initParams(&manager);
	using namespace deluge::modulation::params;
	using namespace deluge::fx_routing;
	auto* controls = manager.getUnpatchedParamSet();
	auto graph = RoutingState::defaultPatch(RoutingState::Domain::Audio);
	visitNativeBindings(RoutingState::Domain::Audio, [&](const auto& binding) {
		if (hasPresetModule(graph, binding.module))
			controls->params[binding.id].setCurrentValueBasicForSetup(1000 + binding.module * 100 + static_cast<int>(binding.field));
	});
	controls->params[UNPATCHED_LPF_FREQ].setCurrentValueBasicForSetup(12345);
	controls->params[UNPATCHED_DELAY_RATE].setCurrentValueBasicForSetup(67890);
	track.clippingAmount = 9;
	track.lpfMode = FilterMode::TRANSISTOR_24DB;
	track.hpfMode = FilterMode::HPLADDER;
	track.filterRoute = FilterRoute::PARALLEL;
	track.compressor.setAttack(100000000);
	track.compressor.setRelease(200000000);
	track.compressor.setRatio(300000000);
	track.compressor.setBlend(400000000);
	track.compressor.setSidechain(500000000);
	GraphPreset preset{};
	assert(captureNativeValues(graph, RoutingState::Domain::Audio, manager, preset));
	assert(captureProcessorSettings(track, preset));
	visitNativeBindings(RoutingState::Domain::Audio, [&](const auto& binding) {
		if (hasPresetModule(graph, binding.module)) controls->params[binding.id].setCurrentValueBasicForSetup(0);
	});
	controls->params[UNPATCHED_LPF_FREQ].setCurrentValueBasicForSetup(5);
	controls->params[UNPATCHED_DELAY_RATE].setCurrentValueBasicForSetup(6);
	track.clippingAmount = 1;
	track.lpfMode = FilterMode::TRANSISTOR_12DB;
	track.hpfMode = FilterMode::SVF_BAND;
	track.filterRoute = FilterRoute::LOW_TO_HIGH;
	track.compressor.setAttack(0);
	track.compressor.setRelease(0);
	track.compressor.setRatio(0);
	track.compressor.setBlend(0);
	track.compressor.setSidechain(0);
	alignas(std::max_align_t) char buffer[MODEL_STACK_MAX_SIZE]{};
	auto* stack = setupModelStackWithThreeMainThingsButNoNoteRow(buffer, nullptr, &track, nullptr, &manager);
	auto* change = PresetChange::create(preset, RoutingState::Domain::Audio, manager, track);
	assert(change && change->ready(true, manager, track));
	assert(change->apply(true, stack, manager, track));
	assert(controls->getValue(UNPATCHED_LPF_FREQ) == 12345 && track.compressor.getAttack() == 100000000);
	assert(change->apply(false, stack, manager, track));
	assert(controls->getValue(UNPATCHED_LPF_FREQ) == 5 && track.compressor.getAttack() == 0);
	change->destroy();
	auto corrupt = preset;
	for (unsigned i = 0; i < corrupt.valueCount; ++i)
		if (corrupt.values[i].field == static_cast<uint8_t>(ProcessorField::SaturationAmount)) corrupt.values[i].value = 16;
	assert(!applyNativeAndProcessorSettings(corrupt, RoutingState::Domain::Audio, stack, manager, track));
	assert(controls->getValue(UNPATCHED_LPF_FREQ) == 5 && track.clippingAmount == 1);
	assert(applyNativeAndProcessorSettings(preset, RoutingState::Domain::Audio, stack, manager, track));
	assert(controls->getValue(UNPATCHED_LPF_FREQ) == 12345 && controls->getValue(UNPATCHED_DELAY_RATE) == 67890);
	visitNativeBindings(RoutingState::Domain::Audio, [&](const auto& binding) {
		if (!hasPresetModule(graph, binding.module)) return;
		bool found = false;
		for (unsigned i = 0; i < preset.valueCount; ++i) {
			const auto& value = preset.values[i];
			if (value.module == binding.module && value.field == static_cast<uint8_t>(binding.field)) {
				assert(controls->getValue(binding.id) == value.value); found = true;
			}
		}
		assert(found);
	});
	assert(track.clippingAmount == 9 && track.lpfMode == FilterMode::TRANSISTOR_24DB
	       && track.hpfMode == FilterMode::HPLADDER && track.filterRoute == FilterRoute::PARALLEL);
	assert(track.compressor.getAttack() == 100000000 && track.compressor.getRelease() == 200000000
	       && track.compressor.getRatio() == 300000000 && track.compressor.getBlend() == 400000000
	       && track.compressor.getSidechain() == 500000000);
}
