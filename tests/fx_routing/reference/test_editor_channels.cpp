// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/ui/fx_routing_editor_state.h"
#include "model/fx_routing/routing_state.h"
#include <cassert>

using namespace deluge::fx_routing;
using deluge::gui::fx_routing::EditorState;

int main() {
	EditorState state;
	assert(state.open(RoutingState::fixedRenderPatch()));
	assert(!state.canReplaceModule(kEqualizerId, kDelayId)); // A different Delay already owns that singleton.
	assert(state.canReplaceModule(kEqualizerId, kEqualizerId));
	assert(state.lastValidPlan().defaultRoute);
	const auto beforeColor = state.lastValidPlan();
	assert(state.setModuleColor(kInputId, 6) == EditorState::Result::Changed);
	assert(state.draft().modules[0].color == 6 && !RoutingState::isCanonical(state.draft()));
	assert(state.lastValidPlan().defaultRoute && state.lastValidPlan().count == beforeColor.count);
	for (int i = 0; i < beforeColor.count; ++i) {
		const auto& a = beforeColor.instructions[i];
		const auto& b = state.lastValidPlan().instructions[i];
		assert(a.op == b.op && a.input == b.input && a.output == b.output && a.wet == b.wet
		       && a.source == b.source && a.destination == b.destination && a.gainQ27 == b.gainQ27);
	}
	assert(state.setModuleColor(kInputId, 9) == EditorState::Result::Rejected);
	assert(state.draft().modules[0].color == 6);
	assert(state.rollbackLastEdit() && state.draft().modules[0].color == 0);
	assert(state.setModuleColor(kInputId, 4) == EditorState::Result::Changed);
	assert(state.moveModule(kInputId, 2, 0, 1) == EditorState::Result::Changed);
	assert(state.findModule(kInputId)->color == 4);
	assert(state.open(RoutingState::fixedRenderPatch()));
	// A gain edit must leave the canonical topology while no longer using the fixed fast path.
	Patch changed = RoutingState::fixedRenderPatch();
	changed.cables[1].gainMilliDb = -6000;
	Plan changedPlan{};
	assert(compile(changed, changedPlan) == Error::None && !changedPlan.defaultRoute);
	Endpoint endpoint{};
	assert(state.endpointAt(0, 0, endpoint) && endpoint == (Endpoint{kInputId, Port::LeftOutput}));
	assert(state.endpointAt(1, 0, endpoint) && endpoint == (Endpoint{kInputId, Port::RightOutput}));
	assert(state.endpointAt(14, 0, endpoint) && endpoint == (Endpoint{kOutputId, Port::LeftInput}));
	assert(state.endpointAt(15, 0, endpoint) && endpoint == (Endpoint{kOutputId, Port::RightInput}));
	assert(state.endpointAt(1, 2, endpoint) && endpoint == (Endpoint{kEqualizerId, Port::LeftInput}));
	assert(state.endpointAt(2, 2, endpoint) && endpoint == (Endpoint{kEqualizerId, Port::RightInput}));
	assert(state.endpointAt(3, 2, endpoint) && endpoint == (Endpoint{kEqualizerId, Port::EqualizerBass}));
	assert(!state.endpointAt(4, 2, endpoint)); // Bass Frequency remains parameter-only.
	assert(state.endpointAt(7, 2, endpoint) && endpoint == (Endpoint{kEqualizerId, Port::LeftOutput}));
	assert(state.endpointAt(8, 2, endpoint) && endpoint == (Endpoint{kEqualizerId, Port::RightOutput}));
	assert(state.endpointAt(5, 4, endpoint) && endpoint == (Endpoint{kDelayId, Port::DelayMixLeft}));
	assert(state.endpointAt(6, 4, endpoint) && endpoint == (Endpoint{kDelayId, Port::DelayMixRight}));
	assert(state.endpointAt(7, 4, endpoint) && endpoint == (Endpoint{kDelayId, Port::DelayWetLeft}));
	assert(state.endpointAt(8, 4, endpoint) && endpoint == (Endpoint{kDelayId, Port::DelayWetRight}));
	assert(state.press(0, 0) == EditorState::Result::EndpointSelected);
	assert(state.press(1, 2) == EditorState::Result::CableSelected);
	state.release(0, 0); state.release(1, 2);
	assert(state.press(0, 0) == EditorState::Result::EndpointSelected);
	assert(state.press(15, 0) == EditorState::Result::Changed); // Left input routed to right output.
	state.release(15, 0); state.release(0, 0);
	assert(state.draft().cableCount == 7);
	assert(state.moveModule(kOutputId, 0, 0, 1) == EditorState::Result::Changed);
	assert(state.connectAcrossPages({kInputId, Port::RightOutput}, {kOutputId, Port::LeftInput})
	       == EditorState::Result::Changed);
	assert(state.connectAcrossPages({kInputId, Port::LeftOutput}, {kOutputId, Port::LeftOutput})
	       == EditorState::Result::Rejected);
	assert(!state.canAddModule(kEqualizerId, 0, 6)); // Existing singleton is hidden from the browser.
	assert(state.removeModule(kEqualizerId) != EditorState::Result::Rejected);
	assert(!state.canAddModule(kEqualizerId, 9, 6)); // Eight pads would extend beyond the grid.
	assert(!state.canAddModule(kEqualizerId, 1, 4)); // Delay already owns this footprint.
	assert(state.canAddModule(kEqualizerId, 1, 2));
	assert(state.addModule(kEqualizerId, 1, 2) != EditorState::Result::Rejected);
	assert(!state.canAddModule(kEqualizerId, 0, 6));
	Patch replace = RoutingState::fixedRenderPatch();
	replace.moduleCount = 3;
	replace.modules[2] = replace.modules[3];
	replace.modules[1].color = 7;
	replace.cableCount = 2;
	replace.cables[0] = {{kInputId, Port::LeftOutput}, {kEqualizerId, Port::RightInput}, -6000, false};
	replace.cables[1] = {{kEqualizerId, Port::RightOutput}, {kOutputId, Port::LeftInput}, -3000, true};
	assert(state.open(replace));
	assert(state.canReplaceModule(kEqualizerId, kDelayId));
	assert(state.replaceModule(kEqualizerId, kDelayId) == EditorState::Result::Changed);
	assert(state.findModule(kDelayId)->color == 7);
	assert(state.draft().cables[0].to == (Endpoint{kDelayId, Port::RightInput}));
	assert(state.draft().cables[1].from == (Endpoint{kDelayId, Port::DelayMixRight}));
	assert(state.draft().cables[0].gainMilliDb == -6000);
	assert(state.draft().cables[1].gainMilliDb == -3000 && state.draft().cables[1].muted);
	assert(state.rollbackLastEdit() && EditorState::samePatch(state.draft(), replace));
	replace.modules[1].id = kDelayId;
	replace.modules[1].type = ModuleType::Delay;
	replace.cables[0].to.module = kDelayId;
	replace.cables[1].from = {kDelayId, Port::DelayWetRight};
	assert(state.open(replace));
	assert(!state.canReplaceModule(kDelayId, kEqualizerId));
	assert(state.canReplaceModule(kDelayId, kDelayId)); // Keeping the same module preserves its wet output.
	assert(state.replaceModule(kDelayId, kEqualizerId) == EditorState::Result::Rejected);
	assert(EditorState::samePatch(state.draft(), replace)); // A rejected replacement is non-destructive.
	assert(state.open(RoutingState::fixedRenderPatch()));
	assert(state.addModule(kReverbSendId, 0, 0, 1) == EditorState::Result::Changed);
	assert(state.addModule(kReverbBusId, 0, 1, 1) == EditorState::Result::Changed);
	assert(state.addModule(kModFxId, 0, 2, 1) == EditorState::Result::Changed);
	assert(!state.canAddModule(kReverbBusId, 4, 1, 1));
	assert(state.endpointAt(0, 0, endpoint, 1) && endpoint == (Endpoint{kReverbSendId, Port::LeftInput}));
	assert(state.endpointAt(1, 0, endpoint, 1) && endpoint == (Endpoint{kReverbSendId, Port::RightInput}));
	assert(!state.endpointAt(2, 0, endpoint, 1)); // The amount pad is not an audio port.
	assert(state.endpointAt(3, 0, endpoint, 1) && endpoint == (Endpoint{kReverbSendId, Port::MonoOutput}));
	assert(state.endpointAt(0, 1, endpoint, 1) && endpoint == (Endpoint{kReverbBusId, Port::MonoInput}));
	assert(state.endpointAt(8, 2, endpoint, 1) && endpoint == (Endpoint{kModFxId, Port::GrainReverb}));
	assert(state.connectAcrossPages({kInputId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput})
	       == EditorState::Result::Changed);
	assert(state.press(3, 0, 1) == EditorState::Result::EndpointSelected);
	assert(state.press(0, 1, 1) == EditorState::Result::Changed);
	state.release(3, 0, 1); state.release(0, 1, 1);
	assert(state.press(8, 2, 1) == EditorState::Result::EndpointSelected);
	assert(state.press(0, 1, 1) == EditorState::Result::Changed);
	state.release(8, 2, 1); state.release(0, 1, 1);
	const Patch reverbBeforeReplace = state.draft();
	assert(!state.canReplaceModule(kReverbSendId, kStutterId));
	assert(!state.canReplaceModule(kModFxId, kStutterId)); // Grain output has no replacement port.
	assert(state.replaceModule(kModFxId, kStutterId) == EditorState::Result::Rejected);
	assert(EditorState::samePatch(state.draft(), reverbBeforeReplace));
	assert(state.removeModule(kReverbBusId) == EditorState::Result::Changed);
	assert(!state.hasModule(kReverbBusId));
	assert(state.addModule(kSaturationId, 0, 3, 1) == EditorState::Result::Changed);
	assert(state.addModule(kFiltersId, 0, 4, 1) == EditorState::Result::Changed);
	assert(state.addModule(kBitReductionId, 0, 5, 1) == EditorState::Result::Changed);
	assert(!state.canAddModule(kFiltersId, 0, 6, 1)); // Singleton is already present.
	assert(state.endpointAt(0, 3, endpoint, 1) && endpoint == (Endpoint{kSaturationId, Port::LeftInput}));
	assert(state.endpointAt(3, 3, endpoint, 1) && endpoint == (Endpoint{kSaturationId, Port::RightOutput}));
	assert(state.endpointAt(0, 4, endpoint, 1) && endpoint == (Endpoint{kFiltersId, Port::LeftInput}));
	assert(!state.endpointAt(2, 4, endpoint, 1)); // Filter controls are parameter pads, not audio ports.
	assert(state.endpointAt(9, 4, endpoint, 1) && endpoint == (Endpoint{kFiltersId, Port::RightOutput}));
	assert(state.endpointAt(4, 5, endpoint, 1) && endpoint == (Endpoint{kBitReductionId, Port::LeftOutput}));
	assert(!state.endpointAt(3, 5, endpoint, 1));
	assert(state.connectAcrossPages({kInputId, Port::LeftOutput}, {kSaturationId, Port::LeftInput})
	       == EditorState::Result::Changed);
	assert(state.press(2, 3, 1) == EditorState::Result::EndpointSelected);
	assert(state.press(1, 4, 1) == EditorState::Result::Changed);
	state.release(2, 3, 1); state.release(1, 4, 1);
	assert(state.canReplaceModule(kSaturationId, kStutterId));
	assert(state.replaceModule(kSaturationId, kStutterId) == EditorState::Result::Changed);
	bool replacementInput = false, replacementOutput = false;
	for (unsigned i = 0; i < state.draft().cableCount; ++i) {
		const auto& cable = state.draft().cables[i];
		replacementInput |= cable.to == Endpoint{kStutterId, Port::LeftInput};
		replacementOutput |= cable.from == Endpoint{kStutterId, Port::LeftOutput}
		                     && cable.to == Endpoint{kFiltersId, Port::RightInput};
	}
	assert(replacementInput && replacementOutput);
	const Patch fullDefault = RoutingState::defaultPatch();
	Plan fullDefaultPlan{};
	assert(fullDefault.moduleCount == 14 && fullDefault.cableCount == 26);
	assert(compile(fullDefault, fullDefaultPlan) == Error::None);
	assert(fullDefaultPlan.legacyPreFXWithBusModFX && fullDefaultPlan.explicitReverb);
	assert(state.open(fullDefault)); // Every visible module and cable has a valid pad layout.
	assert(state.endpointAt(14, 0, endpoint, 1) && endpoint == (Endpoint{kReverbBusId, Port::MonoInput}));
	assert(state.endpointAt(9, 4, endpoint) && endpoint == (Endpoint{kModFxId, Port::GrainReverb}));
	Patch legacy = RoutingState::fixedRenderPatch();
	legacy.cableCount = 1;
	legacy.cables[0] = {{kInputId, Port::Output}, {kOutputId, Port::Input}, 0, false};
	assert(!state.open(legacy)); // Combined stereo cables cannot be represented by these mono pads.
}
