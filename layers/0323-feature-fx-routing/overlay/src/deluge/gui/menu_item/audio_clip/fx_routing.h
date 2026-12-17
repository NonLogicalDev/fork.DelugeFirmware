// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gui/menu_item/runtime_feature/fx_toggle.h"
#include "gui/menu_item/selection.h"
#include "gui/menu_item/submenu.h"
#include "gui/ui/fx_routing_editor.h"
#include "model/clip/clip.h"
#include "model/fx_routing/routing_mode.h"
#include "model/output.h"
#include "model/song/song.h"
#include "playback/playback_handler.h"

namespace deluge::gui::menu_item::audio_clip {
// Song and Performance share the Kit master FX menu. Their last selected Clip is not a routing target.
inline Output* currentFxTrack() {
	if (!runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting) || !currentSong
	    || !rootUIIsClipMinderScreen()) {
		return nullptr;
	}
	auto* clip = getCurrentClip();
	auto* track = clip ? clip->output : nullptr;
	if (track && (track->type == OutputType::AUDIO || track->type == OutputType::SYNTH || track->type == OutputType::KIT)) {
		return track;
	}
	return nullptr;
}

class FxRoutingMode final : public Selection {
public:
	using Selection::Selection;
	bool isRelevant(ModControllableAudio*, int32_t) const override { return currentFxTrack() != nullptr; }

	deluge::vector<std::string_view> getOptions(OptType) override {
		return {l10n::getView(l10n::String::STRING_FOR_NL_FX_FIXED), l10n::getView(l10n::String::STRING_FOR_NL_FX_GRAPH)};
	}

	void readCurrentValue() override {
		auto* track = currentFxTrack();
		setValue(track && track->fxRoutingMode() == deluge::fx_routing::RoutingMode::Graph);
	}

	void writeCurrentValue() override {
		auto* track = currentFxTrack();
		if (!track) {
			setValue(0);
			display->displayPopup(l10n::get(l10n::String::STRING_FOR_DISABLED));
			return;
		}
		const bool graph = getValue() != 0;
		if (graph == (track->fxRoutingMode() == deluge::fx_routing::RoutingMode::Graph)) return;

		// A tempo-less recording has the transport switched on but neither clock active.
		if (!playbackHandler.playbackState && runtime_feature::setTrackFXRoutingSafely(track, graph)) return;
		readCurrentValue();
		display->displayPopup(l10n::get(playbackHandler.playbackState ? l10n::String::STRING_FOR_NL_FX_STOP
		                                                            : l10n::String::STRING_FOR_NL_FX_BUSY));
	}
};

class RoutingAction final : public MenuItem {
public:
	enum class Action { Edit, Cancel, Default, Blank };
	explicit RoutingAction(Action action) : action_(action) {}

	std::string_view getName() const override {
		if (action_ == Action::Edit) return "Edit";
		if (action_ == Action::Cancel) return l10n::getView(l10n::String::STRING_FOR_NL_FX_CANCEL);
		return display->have7SEG() ? "YES" : "Confirm";
	}

	bool shouldEnterSubmenu() override { return false; }
	MenuItem* selectButtonPress() override {
		if (action_ != Action::Edit) soundEditor.goUpOneLevel();
		if (action_ == Action::Cancel) return NO_NAVIGATION;

		auto* track = currentFxTrack();
		if (!track) return NO_NAVIGATION;
		if (track->fxRoutingMode() != deluge::fx_routing::RoutingMode::Graph) {
			display->displayPopup(l10n::get(l10n::String::STRING_FOR_NL_FX_SELECT_GRAPH));
		}
		else if (openUI(&fxRoutingEditor) && action_ != Action::Edit) {
			fxRoutingEditor.resetGraph(action_ == Action::Blank);
		}
		return NO_NAVIGATION;
	}

private:
	Action action_;
};

class ConfirmRoutingReset final : public Submenu {
public:
	ConfirmRoutingReset(l10n::String label, RoutingAction::Action action)
	    : Submenu(label, {&cancel_, &confirm_}), confirm_(action) {}

	void beginSession(MenuItem* = nullptr) override {
		// Submenu normally remembers the last choice. Never restore Confirm.
		Submenu::beginSession(&cancel_);
	}

private:
	RoutingAction cancel_{RoutingAction::Action::Cancel};
	RoutingAction confirm_;
};

class FxRouting final : public Submenu {
public:
	explicit FxRouting(l10n::String label) : Submenu(label, {&edit_, &defaults_, &blank_}) {}
	bool isRelevant(ModControllableAudio*, int32_t) const override { return currentFxTrack() != nullptr; }

private:
	RoutingAction edit_{RoutingAction::Action::Edit};
	ConfirmRoutingReset defaults_{l10n::String::STRING_FOR_NL_FX_DEFAULT, RoutingAction::Action::Default};
	ConfirmRoutingReset blank_{l10n::String::STRING_FOR_NL_FX_BLANK, RoutingAction::Action::Blank};
};
} // namespace deluge::gui::menu_item::audio_clip
