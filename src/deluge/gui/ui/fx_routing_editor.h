// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gui/ui/fx_routing_editor_state.h"
#include "gui/ui/fx_routing_pad_selection.h"
#include "gui/ui/ui.h"
#include "processing/fx_routing/kit_bus_target.h"

class AudioClip;
class AudioOutput;
class Clip;
class Output;
class Sound;
namespace deluge::fx_routing { class AudioRoutingOwner; class SoundRoutingOwner; }
class Action;
class ConsequenceFxRouting;
class Song;
namespace deluge::gui::menu_item { template <typename T> class Value; }

class FxRoutingEditor final : public UI {
#ifdef FX_CATEGORY_NAVIGATION_TEST
	friend struct FxEditorCategoryProbe;
#endif
#ifdef FX_PAD_MOVEMENT_TEST
	friend struct FxEditorPadProbe;
#endif
	friend class RoutingControlItem;
	bool latchDim_{};
public:
	ActionResult timerCallback() override;
	bool isValue(uint16_t id) const {
		const auto* module = state_.findModule(id);
		return module && module->type == deluge::fx_routing::ModuleType::Value;
	}
	bool opened() override;
	void focusRegained() override;
	bool getGreyoutColsAndRows(uint32_t* cols, uint32_t* rows) override {
		*cols = *rows = 0;
		return true;
	}
	ActionResult padAction(int32_t x, int32_t y, int32_t velocity) override;
	ActionResult buttonAction(deluge::hid::Button button, bool on, bool inCardRoutine) override;
	void selectEncoderAction(int8_t offset) override;
	ActionResult horizontalEncoderAction(int32_t offset) override;
	ActionResult verticalEncoderAction(int32_t offset, bool inCardRoutine) override;
	void modEncoderAction(int32_t which, int32_t offset) override;
	void modButtonAction(uint8_t which, bool on) override;
	void modEncoderButtonAction(uint8_t which, bool on) override;
	bool renderMainPads(uint32_t rows, RGB image[][kDisplayWidth + kSideBarWidth],
	                    uint8_t occupancy[][kDisplayWidth + kSideBarWidth], bool drawUndefinedArea) override;
	bool renderSidebar(uint32_t rows, RGB image[][kDisplayWidth + kSideBarWidth],
	                   uint8_t occupancy[][kDisplayWidth + kSideBarWidth]) override;
	void renderOLED(deluge::hid::display::oled_canvas::Canvas& canvas) override;
	void resetGraph(bool blank);
	bool loadPreset(const deluge::fx_routing::Patch& patch);
	bool canRevert() const { return targetStillValid(); }
	bool nativeParameterOpen() const { return mode_ == Mode::ParameterDetail; }
	void routingChangedByUndo();
	void invalidateClip(const Clip* clip);
	UIType getUIType() override { return UIType::CONTEXT_MENU; }

private:
	using State = deluge::gui::fx_routing::EditorState;
	enum class Mode { Grid, CableActions, ParameterDetail, RootActions, Placing, ConfirmRemove, Connections,
	                  BrowseCategories, BrowseModules, ModuleActions, ColorChoice };
	uint16_t nextLfoId() const;
	uint16_t availableModule(int index) const;
	int availableModuleCount() const;
	int availableModuleCount(uint8_t category) const;
	uint8_t availableCategory(int index) const;
	int availableCategoryCount() const;
	bool targetStillValid() const;
	void closeInvalidTarget();
	deluge::gui::menu_item::Value<int32_t>* parameterAt(uint8_t x, uint8_t y, const char*& label,
	                                                   uint16_t* moduleId = nullptr) const;
	bool openModuleMenu(uint16_t moduleId, deluge::gui::menu_item::Value<int32_t>* parameter);
	void moveHeldModule(int32_t dx, int32_t dy);
	bool apply(State::Result result, bool gainEdit = false);
	bool applyAudio(bool gainEdit);
	bool applySound(bool gainEdit);
	ConsequenceFxRouting* gainTargetLocked(uint32_t gesture) const;
	uint32_t matchingGainLocked(int selected) const;
	void commitEdit(Action* action, ConsequenceFxRouting* consequence, int gainCable);
	const deluge::fx_routing::Patch& currentPatch() const;
	bool audioSelectionValidLocked() const;
	bool snapshotAudioPatch(deluge::fx_routing::Patch& patch) const;
	bool soundSelectionValidLocked() const;
	void refresh();
	State state_{};
	deluge::gui::fx_routing::PadSelection padSelection_{};
	Song* song_{};
	Clip* clip_{};
	Output* track_{};
	AudioOutput* output_{};
	bool kitBus_{};
	deluge::fx_routing::KitBusTarget kitTarget_{};
	uint64_t outputIdentity_{};
	uint32_t outputMembership_{};
	deluge::fx_routing::AudioRoutingOwner* audioOwner_{};
	Sound* sound_{};
	deluge::fx_routing::SoundRoutingOwner* soundOwner_{};
	uint32_t soundOwnerIdentity_{};
	const char* parameterLabel_{};
	Mode mode_{Mode::Grid};
	Mode parameterReturnMode_{Mode::Grid};
	void disconnectSelected();
	int browsedCable() const;
	int choice_{};
	uint8_t category_{};
	uint16_t movingModule_{};
	uint8_t parameterParentDepth_{};
	bool addingModule_{};
	bool replacingModule_{};
	bool colorFromModuleActions_{};
	uint16_t actionModule_{};
	bool parameterSelected_{};
	uint8_t page_{}, selectedEndpointPage_{};
	uint8_t addColumn_{}, addRow_{}, addPage_{};
	bool hasSelectedEndpoint_{}, endpointLatched_{};
	bool connectionPending() const {
		return hasSelectedEndpoint_ && (endpointLatched_ || page_ != selectedEndpointPage_);
	}
	deluge::fx_routing::Endpoint selectedEndpoint_{};
	uint8_t connectionIndices_[deluge::fx_routing::kMaxCables]{};
	uint8_t connectionCount_{};
	deluge::fx_routing::Endpoint connectionOrigin_{};
	uint32_t lastGainGesture_{};
	uint32_t activeGainGesture_{};
	deluge::fx_routing::Endpoint gainSource_{}, gainDestination_{};
};

extern FxRoutingEditor fxRoutingEditor;
