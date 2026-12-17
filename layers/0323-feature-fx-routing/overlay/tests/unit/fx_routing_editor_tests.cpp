#include "CppUTest/TestHarness.h"
#include "gui/ui/fx_routing_editor_state.h"
#include "gui/ui/fx_routing_pad_selection.h"
#include "model/fx_routing/routing_state.h"

using namespace deluge::fx_routing;
using deluge::gui::fx_routing::EditorState;

static Patch defaultPatch() {
	Patch p{};
	p.moduleCount = 4;
	p.modules = {{{1, ModuleType::Input, 0, 0, 0}, {2, ModuleType::Equalizer, 0, 1, 2},
	              {3, ModuleType::Delay, 0, 1, 4}, {4, ModuleType::Output, 0, 14, 0}}};
	p.cableCount = 3;
	p.cables[0] = {{1, Port::LeftOutput}, {2, Port::LeftInput}, 0, false};
	p.cables[1] = {{2, Port::LeftOutput}, {3, Port::LeftInput}, 0, false};
	p.cables[2] = {{3, Port::DelayMixLeft}, {4, Port::LeftInput}, 0, false};
	return p;
}

TEST_GROUP(FxRoutingEditor) {};

TEST(FxRoutingEditor, SoundDomainRejectsVoiceOnlyStagesWithoutChangingItsDraft) {
	using Domain = RoutingState::Domain;
	EditorState editor;
	const auto sound = RoutingState::defaultPatch(Domain::Sound);
	CHECK(editor.open(sound, Domain::Sound));
	CHECK(!editor.canAddModule(kSaturationId, 0, 0, 3));
	CHECK(!editor.canAddModule(kFiltersId, 0, 0, 3));
	CHECK(!editor.canReplaceModule(kBitReductionId, kFiltersId));
	CHECK(editor.replacePatch(RoutingState::defaultPatch()) == EditorState::Result::Rejected);
	CHECK(EditorState::samePatch(editor.draft(), sound));
	CHECK(EditorState::samePatch(editor.lastValidPatch(), sound));
	CHECK(!editor.open(RoutingState::defaultPatch(), Domain::Sound));
	CHECK(EditorState::samePatch(editor.draft(), sound));
	CHECK(editor.open(RoutingState::defaultPatch())); // Audio remains the default domain.
}

TEST(FxRoutingEditor, EditRequiresAReleasedRepeatOfTheSamePhysicalPad) {
	using Pad = deluge::gui::fx_routing::PadSelection;
	Pad pad;
	CHECK(pad.press(0, 3, 2, 2) == Pad::Press::Select);
	CHECK(pad.selected(0, 3, 2));
	CHECK(!pad.selected(1, 3, 2));
	CHECK(pad.press(0, 3, 2, 2) == Pad::Press::Held);
	pad.release(1, 3, 2); // A release on another page cannot release this pad.
	CHECK(pad.held());
	pad.release(0, 3, 2);
	CHECK(pad.press(0, 3, 2, 2) == Pad::Press::Edit);
	pad.release(0, 3, 2);
	CHECK(pad.press(1, 3, 2, 2) == Pad::Press::Select);
	pad.release(1, 3, 2);
	CHECK(pad.press(1, 3, 2, 3) == Pad::Press::Select);
	pad.moved(1, 0);
	CHECK(pad.held()); // The original physical release still owns the hold.
	CHECK(!pad.selected(1, 3, 2));
	CHECK(pad.selected(1, 4, 2));
	pad.release(1, 3, 2);
	CHECK(pad.press(1, 4, 2, 3) == Pad::Press::Select);
	pad.release(1, 4, 2);
	CHECK(pad.press(1, 4, 2, 3) == Pad::Press::Edit);
}

TEST(FxRoutingEditor, RepeatedConnectionSelectsInsteadOfDeleting) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(1, 2) == EditorState::Result::CableSelected);
	e.release(0, 0);
	CHECK(e.press(14, 0) == EditorState::Result::None); // Second pad is still held.
	e.release(1, 2);
	CHECK_EQUAL(3, e.draft().cableCount);
	CHECK_EQUAL(0, e.selectedCable());
}

TEST(FxRoutingEditor, DisconnectedGraphCanBeRewired) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.press(1, 2) == EditorState::Result::EndpointSelected);
	CHECK(e.press(0, 0) == EditorState::Result::CableSelected); // Reverse order.
	e.release(0, 0); e.release(1, 2);
	CHECK(e.disconnect() == EditorState::Result::Changed);
	CHECK_EQUAL(2, e.lastValidPatch().cableCount);
	CHECK(e.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(14, 0) == EditorState::Result::Changed);
	e.release(14, 0); e.release(0, 0);
	CHECK_EQUAL(3, e.lastValidPatch().cableCount);
	CHECK_EQUAL(-12000, e.draft().cables[e.selectedCable()].gainMilliDb);
}

TEST(FxRoutingEditor, InvalidConnectionDoesNotChangeDraftAndGainClamps) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.press(1, 4) == EditorState::Result::EndpointSelected);
	CHECK(e.press(1, 2) == EditorState::Result::Rejected); // Two input ports.
	CHECK(e.lastError() == Error::InvalidPort);
	e.release(1, 4); e.release(1, 2);
	CHECK_EQUAL(3, e.draft().cableCount);
	CHECK(e.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(1, 2) == EditorState::Result::CableSelected);
	e.release(1, 2); e.release(0, 0);
	CHECK(e.adjustGain(-1000) == EditorState::Result::Changed);
	CHECK_EQUAL(-120000, e.draft().cables[e.selectedCable()].gainMilliDb);
	CHECK(e.adjustGain(1000) == EditorState::Result::Changed);
	CHECK_EQUAL(24000, e.draft().cables[e.selectedCable()].gainMilliDb);
	CHECK(e.toggleMute() == EditorState::Result::Changed);
	CHECK(e.draft().cables[e.selectedCable()].muted);
	CHECK(e.toggleMute() == EditorState::Result::Changed);
	CHECK(!e.draft().cables[e.selectedCable()].muted);
}

TEST(FxRoutingEditor, MovingValidatesFootprintWithoutChangingPlan) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	auto before = e.lastValidPlan();
	CHECK(e.moveModule(kEqualizerId, 2, 6) == EditorState::Result::Changed);
	CHECK_EQUAL(2, e.draft().modules[1].column);
	CHECK_EQUAL(6, e.draft().modules[1].row);
	CHECK_EQUAL(before.count, e.lastValidPlan().count);
	CHECK_EQUAL(before.buffers, e.lastValidPlan().buffers);
	CHECK(!e.lastValidPlan().defaultRoute); // This test route contains only the left channel.
	CHECK(e.moveModule(kEqualizerId, 14, 6) == EditorState::Result::Rejected);
	CHECK(e.moveModule(kEqualizerId, 1, 4) == EditorState::Result::Rejected);
	CHECK_EQUAL(6, e.draft().modules[1].row);
}

TEST(FxRoutingEditor, DelayFootprintKeepsMixWetAndFitsGrid) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	Endpoint endpoint{};
	CHECK(e.endpointAt(5, 4, endpoint));
	CHECK(endpoint.port == Port::DelayMixLeft);
	CHECK(e.endpointAt(7, 4, endpoint));
	CHECK(endpoint.port == Port::DelayWetLeft);
	CHECK(!e.endpointAt(9, 4, endpoint));
	CHECK(e.moveModule(kDelayId, 8, 4) == EditorState::Result::Changed);
	CHECK(e.moveModule(kDelayId, 9, 4) == EditorState::Result::Rejected);
}

TEST(FxRoutingEditor, LayoutPagesAreIndependentAndDoNotChangeAudio) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	const auto before = e.lastValidPlan();
	CHECK(e.moveModule(kEqualizerId, 1, 4, 1) == EditorState::Result::Changed);
	CHECK_EQUAL(1, e.draft().modules[1].page);
	CHECK_EQUAL(before.count, e.lastValidPlan().count);
	CHECK(!e.lastValidPlan().defaultRoute);
	Endpoint endpoint{};
	CHECK(!e.endpointAt(5, 4, endpoint, 1)); // Delay remains on page zero.
	CHECK(e.endpointAt(5, 4, endpoint, 0));
	CHECK_EQUAL(kDelayId, endpoint.module);
	CHECK(e.endpointAt(1, 4, endpoint, 1));
	CHECK_EQUAL(kEqualizerId, endpoint.module);
}

TEST(FxRoutingEditor, SameGridPositionOnDifferentPagesIsNotTheSamePad) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.moveModule(kOutputId, 0, 0, 1) == EditorState::Result::Changed);
	CHECK(e.press(0, 0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(0, 0, 1) == EditorState::Result::Changed);
	CHECK_EQUAL(4, e.draft().cableCount);
	e.release(0, 0, 1);
	CHECK(e.gestureActive()); // Releasing page one's pad must not release page zero's pad.
	e.release(0, 0, 0);
	CHECK(!e.gestureActive());
}

TEST(FxRoutingEditor, CrossPageConnectionRequiresRealEndpointsOnDifferentPages) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	const Endpoint input{kInputId, Port::LeftOutput};
	const Endpoint output{kOutputId, Port::LeftInput};
	CHECK(e.connectAcrossPages(input, output) == EditorState::Result::Rejected);
	CHECK_EQUAL(3, e.draft().cableCount);
	CHECK(e.moveModule(kOutputId, 0, 0, 1) == EditorState::Result::Changed);
	CHECK(e.connectAcrossPages({kInputId, Port::Input}, output) == EditorState::Result::Rejected);
	CHECK_EQUAL(3, e.draft().cableCount);
	CHECK(e.connectAcrossPages(input, output) == EditorState::Result::Changed);
	CHECK_EQUAL(4, e.draft().cableCount);
	CHECK(e.connectAcrossPages(output, input) == EditorState::Result::CableSelected);
	CHECK_EQUAL(4, e.draft().cableCount);
}

TEST(FxRoutingEditor, InsertPreservesDownstreamGainAndRejectsWiredSingleton) {
	auto patch = defaultPatch();
	patch.cableCount = 1;
	patch.cables[0] = {{1, Port::LeftOutput}, {4, Port::LeftInput}, -12000, false};
	EditorState e;
	CHECK(e.open(patch));
	CHECK(e.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(14, 0) == EditorState::Result::CableSelected);
	e.release(14, 0); e.release(0, 0);
	CHECK(e.insertSelected(kEqualizerId) == EditorState::Result::Changed);
	CHECK_EQUAL(2, e.draft().cableCount);
	CHECK_EQUAL(0, e.draft().cables[0].gainMilliDb);
	CHECK_EQUAL(-12000, e.draft().cables[1].gainMilliDb);
	CHECK(e.insertSelected(kEqualizerId) == EditorState::Result::Rejected);
	CHECK_EQUAL(2, e.draft().cableCount);
	CHECK(e.bypassSelected() == EditorState::Result::Changed);
	CHECK_EQUAL(1, e.draft().cableCount);
	CHECK_EQUAL(-12000, e.draft().cables[0].gainMilliDb);
}

TEST(FxRoutingEditor, RemovingAndReplacingSingletonKeepsLastValidUntilRouteIsComplete) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.removeModule(kInputId) == EditorState::Result::Rejected);
	CHECK(e.removeModule(kEqualizerId) == EditorState::Result::Changed);
	CHECK(!e.hasModule(kEqualizerId));
	CHECK_EQUAL(3, e.lastValidPatch().moduleCount);
	CHECK(e.addModule(kEqualizerId, 1, 4) == EditorState::Result::Rejected);
	CHECK(e.addModule(kEqualizerId, 1, 2) == EditorState::Result::Changed);
	CHECK(e.hasModule(kEqualizerId));
	CHECK(e.addModule(kEqualizerId, 1, 3) == EditorState::Result::Rejected);
	CHECK(e.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(e.press(14, 0) == EditorState::Result::Changed);
}

TEST(FxRoutingEditor, StutterHasStereoPortsAndCanReplaceAnotherProcessor) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.canAddModule(kStutterId, 0, 6));
	CHECK(e.addModule(kStutterId, 0, 6) == EditorState::Result::Changed);
	Endpoint point{};
	CHECK(e.endpointAt(0, 6, point) && point == (Endpoint{kStutterId, Port::LeftInput}));
	CHECK(e.endpointAt(1, 6, point) && point == (Endpoint{kStutterId, Port::RightInput}));
	CHECK(!e.endpointAt(2, 6, point)); // Rate is a parameter pad, not an audio endpoint.
	CHECK(e.endpointAt(3, 6, point) && point == (Endpoint{kStutterId, Port::LeftOutput}));
	CHECK(e.endpointAt(4, 6, point) && point == (Endpoint{kStutterId, Port::RightOutput}));
	CHECK(!e.canAddModule(kStutterId, 0, 7));
	CHECK(e.removeModule(kStutterId) == EditorState::Result::Changed);
	CHECK(e.canReplaceModule(kEqualizerId, kStutterId));
	CHECK(e.replaceModule(kEqualizerId, kStutterId) == EditorState::Result::Changed);
	CHECK(e.hasModule(kStutterId) && !e.hasModule(kEqualizerId));
}

TEST(FxRoutingEditor, ModFxHasStereoPortsAndFourParameterPads) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	CHECK(e.addModule(kModFxId, 0, 6) == EditorState::Result::Changed);
	Endpoint point{};
	CHECK(e.endpointAt(0, 6, point) && point == (Endpoint{kModFxId, Port::LeftInput}));
	CHECK(e.endpointAt(1, 6, point) && point == (Endpoint{kModFxId, Port::RightInput}));
	for (int x = 2; x <= 5; ++x) CHECK(!e.endpointAt(x, 6, point));
	CHECK(e.endpointAt(6, 6, point) && point == (Endpoint{kModFxId, Port::LeftOutput}));
	CHECK(e.endpointAt(7, 6, point) && point == (Endpoint{kModFxId, Port::RightOutput}));
	CHECK(!e.canAddModule(kModFxId, 0, 7));
}

TEST(FxRoutingEditor, DraftPublicationUndoRedoAndBusyReservation) {
	RoutingState::Storage storage;
	RoutingState output{storage};
	CHECK(output.setPatch(defaultPatch()) == Error::None);
	EditorState editor;
	CHECK(editor.open(output.patch()));
	const auto before = output.patch();
	CHECK(editor.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(editor.press(1, 2) == EditorState::Result::CableSelected);
	editor.release(1, 2); editor.release(0, 0);
	CHECK(editor.disconnect() == EditorState::Result::Changed);
	CHECK(EditorState::samePatch(output.patch(), before));
	CHECK(editor.press(0, 0) == EditorState::Result::EndpointSelected);
	CHECK(editor.press(14, 0) == EditorState::Result::Changed);
	editor.release(14, 0); editor.release(0, 0);
	const auto after = editor.lastValidPatch();
	RoutingState::Prepared edit;
	CHECK(output.preparePatch(after, edit) == Error::None);
	CHECK(EditorState::samePatch(output.patch(), before));
	edit.commit();
	CHECK(EditorState::samePatch(output.patch(), after));
	RoutingState::Prepared undo;
	CHECK(output.preparePatch(before, undo) == Error::None);
	undo.commit();
	CHECK(EditorState::samePatch(output.patch(), before));
	RoutingState::Prepared redo;
	CHECK(output.preparePatch(after, redo) == Error::None);
	redo.commit();
	CHECK(EditorState::samePatch(output.patch(), after));

	// A pinned old render slot cannot be overwritten by the next edit.
	auto oldLease = output.acquirePlan();
	auto other = after;
	other.cables[other.cableCount - 1].gainMilliDb = -13000;
	RoutingState::Prepared change;
	CHECK(output.preparePatch(other, change) == Error::None);
	change.commit();
	auto activeLease = output.acquirePlan();
	RoutingState::Prepared blocked;
	CHECK(output.preparePatch(after, blocked) == Error::Busy);
	CHECK(EditorState::samePatch(output.patch(), other));
}

TEST(FxRoutingEditor, RejectedPublicationRestoresDisconnectedGraph) {
	EditorState e;
	CHECK(e.open(defaultPatch()));
	e.press(0, 0); e.press(1, 2); e.release(0, 0); e.release(1, 2);
	CHECK(e.disconnect() == EditorState::Result::Changed);
	const auto draft = e.draft();
	e.press(0, 0);
	CHECK(e.press(14, 0) == EditorState::Result::Changed);
	CHECK(e.rollbackLastEdit());
	CHECK(EditorState::samePatch(draft, e.draft()));
	CHECK(EditorState::samePatch(draft, e.lastValidPatch()));
	CHECK(e.replacePatch(draft) == EditorState::Result::Changed);
	CHECK(EditorState::samePatch(draft, e.draft()));
}
