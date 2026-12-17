#include "preset_processor_settings.h"
#include "prepared_modfx_firmware.h"
#include "processing/fx_routing/transition.h"
bool stagePreset(const deluge::fx_routing::Patch& graph, ParamManager& manager,
                 ModControllableAudio& owner, deluge::fx_routing::GraphPreset& result) {
	return deluge::fx_routing::captureNativeValues(graph, deluge::fx_routing::RoutingState::Domain::Sound, manager, result)
	       && deluge::fx_routing::captureProcessorSettings(owner, result);
}
bool applyPreset(const deluge::fx_routing::GraphPreset& preset, ModelStackWithThreeMainThings* stack,
                 ParamManager& manager, ModControllableAudio& owner) {
	return deluge::fx_routing::applyNativeAndProcessorSettings(preset, deluge::fx_routing::RoutingState::Domain::Sound,
	                                                            stack, manager, owner);
}
bool prepareGrain() {
	deluge::fx_routing::PreparedModFX prepared(deluge::fx_routing::firmwareModFXFactory());
	return prepared.prepare(ModFXType::GRAIN);
}
void pollProcessor(deluge::fx_routing::Transition& transition, deluge::fx_routing::RoutingState& state,
                   uint32_t generation) {
	transition.poll(state, true, generation);
}
