// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/ui/fx_routing_editor_state.h"
#include "gui/ui/fx_routing_pad_selection.h"
#include <cassert>

using namespace deluge::fx_routing;
using deluge::gui::fx_routing::EditorState;
using deluge::gui::fx_routing::PadSelection;

static void tailPaths() {
	auto graph = RoutingState::defaultPatch();
	Plan plan{};
	assert(compile(graph, plan) == Error::None);
	assert(plan.delayRoute == TailRoute::Fed && plan.modRoute == TailRoute::Fed);
	auto unplug = [&](uint16_t module) {
		int keep = 0;
		for (int i = 0; i < graph.cableCount; ++i)
			if (graph.cables[i].from.module != module) graph.cables[keep++] = graph.cables[i];
		graph.cableCount = keep;
		assert(compile(graph, plan) == Error::None);
	};
	unplug(kInputId);
	assert(plan.delayRoute == TailRoute::Draining && plan.modRoute == TailRoute::Draining);
	assert(plan.stutterRoute == TailRoute::Draining);
	unplug(kCompressorId);
	assert(plan.delayRoute == TailRoute::Draining); // Recorder and Reverb Bus still listen.
	unplug(kStutterId);
	assert(plan.delayRoute == TailRoute::Hidden && plan.stutterRoute == TailRoute::Hidden);
	assert(plan.modRoute == TailRoute::Draining); // Grain has a separate bus send.
	unplug(kModFxId);
	assert(plan.modRoute == TailRoute::Hidden);
	assert(compile(RoutingState::blankPatch(), plan) == Error::None);
	assert(plan.delayRoute == TailRoute::Absent && plan.modRoute == TailRoute::Absent);
}

int main() {
	tailPaths();
	// Follow the hardware guide: page 1, row 6, LFO at column 11 and Bass at column 4.
	for (auto domain : {RoutingState::Domain::Audio, RoutingState::Domain::Sound}) {
		EditorState full;
		assert(full.open(RoutingState::defaultPatch(domain), domain));
		assert(full.addControlLfo(256, 1, 10, 5, 0) == EditorState::Result::Changed);
		assert(full.press(10, 5) == EditorState::Result::EndpointSelected);
		assert(full.press(3, 5) == EditorState::Result::Changed);
		full.release(3, 5); full.release(10, 5);
		assert(full.lastValidPlan().hasControl);
		assert(full.adjustGain(-75) == EditorState::Result::Changed);
		assert(full.draft().cables[full.selectedCable()].gainMilliDb == 25);
		for (uint16_t id = 257; full.draft().moduleCount < kMaxModules; ++id) {
			assert(full.addControlLfo(id, id, id - 257, 1, 3) == EditorState::Result::Changed);
			assert(full.connectAcrossPages({id, Port::ControlOutput}, {kEqualizerId, Port::EqualizerBass})
			       == EditorState::Result::Changed);
		}
		assert(!full.canAddControlLfo(300, 12, 1, 3));
	}
	{
		Plan preserved{}; preserved.count = 37; preserved.instructions[0].moduleId = 1234;
		const auto valid = RoutingState::fixedRenderPatch();
		assert(compile(valid, preserved, 0) == Error::BufferCapacity);
		assert(preserved.count == 37 && preserved.instructions[0].moduleId == 1234);
		Patch invalid = valid;
		invalid.cables[0].from.port = Port::EqualizerBass;
		assert(compile(invalid, preserved) == Error::InvalidPort);
		assert(preserved.count == 37 && preserved.instructions[0].moduleId == 1234);
	}
	EditorState editor;
	assert(editor.open(RoutingState::fixedRenderPatch(), RoutingState::Domain::Sound));
	assert(editor.addControlLfo(256, 11, 0, 6, 0) == EditorState::Result::Changed);
	assert(editor.addControlLfo(256, 12, 2, 6, 0) == EditorState::Result::Rejected);
	PadSelection taps;
	assert(taps.press(0, 3, 2, kEqualizerId) == PadSelection::Press::Select);
	assert(editor.press(3, 2) == EditorState::Result::EndpointSelected);
	taps.release(0, 3, 2); editor.release(3, 2);
	assert(taps.press(0, 3, 2, kEqualizerId) == PadSelection::Press::Edit);
	taps.release(0, 3, 2);
	assert(taps.press(1, 3, 2, kEqualizerId) == PadSelection::Press::Select);
	taps.release(1, 3, 2);
	assert(editor.press(0, 6) == EditorState::Result::EndpointSelected);
	assert(editor.press(3, 2) == EditorState::Result::Changed);
	editor.release(0, 6); editor.release(3, 2);
	assert(editor.draft().cables[editor.selectedCable()].gainMilliDb == 100);
	// Reverse the release order and verify the two releases end the gesture.
	assert(editor.press(3, 2) == EditorState::Result::EndpointSelected);
	assert(editor.press(0, 6) == EditorState::Result::CableSelected);
	editor.release(0, 6); editor.release(3, 2);
	assert(!editor.gestureActive());
	assert(editor.adjustGain(-150) == EditorState::Result::Changed);
	assert(editor.draft().cables[editor.selectedCable()].gainMilliDb == -50);
	assert(editor.configureControlLfo(256, 0x00200000, 3) == EditorState::Result::Changed);
	assert(editor.findModule(256)->runtimeIdentity == 11 && editor.findModule(256)->lfoShape == 3);
	EditorState reopened;
	assert(reopened.open(editor.lastValidPatch(), RoutingState::Domain::Sound));
	assert(reopened.findModule(256)->lfoShape == 3 && reopened.findModule(256)->lfoRate == 0x00200000);
	assert(editor.configureControlLfo(256, 0x00200000, 4) == EditorState::Result::Rejected);
	assert(editor.findModule(256)->lfoShape == 3 && editor.lastValidPlan().hasControl);
	assert(editor.replaceControlLfo(256, 11) == EditorState::Result::Rejected);
	assert(editor.replaceControlLfo(256, 12) == EditorState::Result::Changed);
	assert(editor.findModule(256)->runtimeIdentity == 12 && editor.findModule(256)->lfoShape == 1);
	assert(editor.draft().cableCount == 7);
	assert(editor.removeModule(256) == EditorState::Result::Changed && editor.draft().cableCount == 6);
	assert(editor.addControlLfo(256, 13, 0, 6, 1) == EditorState::Result::Changed);
	assert(editor.connectAcrossPages({256, Port::ControlOutput}, {kEqualizerId, Port::EqualizerBass}) == EditorState::Result::Changed);
	assert(editor.draft().cables[editor.selectedCable()].gainMilliDb == 100);
	EditorState macro;
	assert(macro.open(RoutingState::defaultPatch(), RoutingState::Domain::Audio));
	assert(macro.addControlLfo(257, 16, 0, 6, 3, true) == EditorState::Result::Changed);
	assert(macro.configureValue(257, -65) == EditorState::Result::Changed);
	assert(macro.findModule(257)->valuePercent == -65);
	for (auto port : {Port::EqualizerBass, Port::EqualizerBassFreq, Port::EqualizerTreble,
	                  Port::EqualizerTrebleFreq, Port::ReverbAmount}) {
		const auto id = port == Port::ReverbAmount ? kReverbSendId : kEqualizerId;
		assert(macro.connectAcrossPages({257, Port::ControlOutput}, {id, port}) == EditorState::Result::Changed);
	}
	assert(macro.replacePatch(RoutingState::blankPatch()) == EditorState::Result::Changed);
	assert(macro.draft().moduleCount == 2 && !macro.draft().cableCount);
	assert(macro.hasModule(kInputId) && macro.hasModule(kOutputId));
	assert(macro.replacePatch(RoutingState::defaultPatch()) == EditorState::Result::Changed);
	EditorState audio;
	assert(audio.open(RoutingState::fixedRenderPatch(), RoutingState::Domain::Audio));
	assert(audio.addControlLfo(256, 13, 0, 7, 0) == EditorState::Result::Changed);
	assert(audio.press(3, 2) == EditorState::Result::EndpointSelected);
	assert(audio.press(0, 7) == EditorState::Result::Changed);
	audio.release(3, 2); audio.release(0, 7);
	assert(audio.adjustGain(-200) == EditorState::Result::Changed);
	assert(audio.draft().cables[audio.selectedCable()].gainMilliDb == -100);
	assert(audio.connectAcrossPages({256, Port::ControlOutput}, {kEqualizerId, Port::LeftInput}) == EditorState::Result::Rejected);
	assert(audio.connectAcrossPages({kInputId, Port::LeftOutput}, {kEqualizerId, Port::EqualizerBass}) == EditorState::Result::Rejected);
	assert(audio.addModule(kLevelPanId, 0, 6) == EditorState::Result::Changed);
	assert(audio.addModule(kCompressorId, 6, 6) == EditorState::Result::Changed);
	assert(audio.addModule(kRecorderId, 12, 6) == EditorState::Result::Changed);
	Endpoint p{};
	assert(audio.endpointAt(0, 6, p) && p == (Endpoint{kLevelPanId, Port::LeftInput}));
	assert(!audio.endpointAt(2, 6, p) && !audio.endpointAt(3, 6, p));
	assert(audio.endpointAt(4, 6, p) && p == (Endpoint{kLevelPanId, Port::LeftOutput}));
	assert(audio.endpointAt(6, 6, p) && p == (Endpoint{kCompressorId, Port::LeftInput}));
	assert(!audio.endpointAt(8, 6, p));
	assert(audio.endpointAt(9, 6, p) && p == (Endpoint{kCompressorId, Port::LeftOutput}));
	assert(audio.endpointAt(12, 6, p) && p == (Endpoint{kRecorderId, Port::LeftInput}));
	assert(!audio.endpointAt(14, 6, p));
}
