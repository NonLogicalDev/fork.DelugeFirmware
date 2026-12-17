// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/ui/fx_routing_editor.h"
#include "lib/printf.h"
#include "gui/ui/fx_routing_connection_display.h"
#include "storage/fx_routing_preset_change.h"
#include "playback/playback_handler.h"

#include "extern.h"
#include "gui/l10n/l10n.h"
#include "gui/l10n/strings.h"
#include "gui/ui/fx_routing_preset.h"
#include "gui/ui/sound_editor.h"
#include "gui/ui_timer_manager.h"
#include "gui/menu_item/patched_param/pan.h"
extern deluge::gui::menu_item::patched_param::Pan panMenu;
#include "gui/views/session_view.h"
#include "gui/menu_item/unpatched_param.h"
#include "gui/menu_item/unpatched_param/pan.h"
#include "gui/menu_item/audio_compressor/compressor_params.h"
#include "hid/display/oled.h"
using namespace deluge::hid::display;
#include "gui/menu_item/delay/amount_unpatched.h"
#include "gui/menu_item/patched_param/integer.h"
#include "gui/menu_item/delay/amount.h"
#include "gui/menu_item/eq/eq_unpatched_param.h"
#include "gui/menu_item/eq/eq_menu.h"
#include "gui/menu_item/horizontal_menu.h"
#include "gui/menu_item/fx/clipping.h"
#include "gui/menu_item/filter/mode.h"
#include "gui/menu_item/filter/param.h"
#include "gui/menu_item/stutter/rate.h"
#include "gui/menu_item/mod_fx/depth_unpatched.h"
#include "gui/menu_item/mod_fx/rate_unpatched.h"
#include "gui/menu_item/mod_fx/depth_patched.h"
#include "gui/menu_item/mod_fx/rate.h"
#include "gui/menu_item/mod_fx/feedback.h"
#include "gui/menu_item/mod_fx/offset.h"
#include "gui/menu_item/submenu/mod_fx.h"
#include "gui/menu_item/reverb/amount_unpatched.h"
#include "gui/menu_item/reverb/amount.h"
#include "hid/buttons.h"
#include "hid/led/pad_leds.h"
#include <cstring>
#include "hid/display/display.h"
#include "memory/general_memory_allocator.h"
#include "model/action/action_logger.h"
#include "model/clip/audio_clip.h"
#include "model/consequence/consequence_fx_routing.h"
#include "model/instrument/kit.h"
#include "model/settings/runtime_feature_settings.h"
#include "model/song/song.h"
#include "processing/audio_output.h"
#include "processing/fx_routing/bus.h"
#include "processing/engines/audio_engine.h"
#include "processing/fx_routing/sound_routing_owner.h"
#include "processing/sound/sound_drum.h"
#include "processing/sound/sound_instrument.h"
#include "OSLikeStuff/timers_interrupts/timers_interrupts.h"
#include "storage/flash_storage.h"
#include <algorithm>
#include <cstdio>
#include <new>

using namespace deluge::fx_routing;
using namespace deluge::gui::menu_item;
extern eq::EqUnpatchedParam bassMenu, bassFreqMenu, trebleMenu, trebleFreqMenu;
extern eq::EqMenu eqMenu;
extern HorizontalMenu globalDelayMenu;
extern HorizontalMenu delayMenu;
extern delay::Amount delayFeedbackMenu;
extern patched_param::Integer delayRateMenu;
extern delay::Amount_Unpatched globalDelayFeedbackMenu;
extern UnpatchedParam globalDelayRateMenu;
extern HorizontalMenu stutterMenu;
extern stutter::Rate stutterRateMenu;
extern submenu::ModFxHorizontalMenu globalModFXMenu;
extern submenu::ModFxHorizontalMenu modFXMenu;
extern mod_fx::Depth_Patched modFXDepthMenu;
extern mod_fx::Rate modFXRateMenu;
extern mod_fx::Depth_Unpatched globalModFXDepthMenu;
extern mod_fx::Rate_Unpatched globalModFXRateMenu;
extern mod_fx::Feedback modFXFeedbackMenu;
extern mod_fx::Offset modFXOffsetMenu;
extern reverb::Amount_Unpatched globalReverbSendAmountMenu;
extern reverb::Amount reverbAmountMenu;
extern HorizontalMenu globalReverbMenu;
extern HorizontalMenu reverbMenu;
extern fx::Clipping clippingMenu;
extern UnpatchedParam bitcrushMenu, srrMenu;
extern UnpatchedParam globalLevelMenu;
extern unpatched_param::Pan globalPanMenu;
extern patched_param::Integer volumeMenu;
extern audio_compressor::CompParam threshold;
extern HorizontalMenu audioCompMenu;
extern filter::FilterModeSelection lpfModeMenu, hpfModeMenu;
extern filter::UnpatchedFilterParam globalLPFFreqMenu, globalLPFResMenu, globalLPFMorphMenu;
extern filter::UnpatchedFilterParam globalHPFFreqMenu, globalHPFResMenu, globalHPFMorphMenu;
namespace {
HorizontalMenu routingSaturationMenu{deluge::l10n::String::STRING_FOR_SATURATION, {&clippingMenu}};
HorizontalMenu routingReductionMenu{deluge::l10n::String::STRING_FOR_DISTORTION, {&bitcrushMenu, &srrMenu}};
HorizontalMenu routingGlobalLevelMenu{deluge::l10n::String::STRING_FOR_VOLUME_LEVEL, {&globalLevelMenu, &globalPanMenu}};
HorizontalMenu routingSoundLevelMenu{deluge::l10n::String::STRING_FOR_VOLUME_LEVEL, {&volumeMenu, &panMenu}};
HorizontalMenu routingFiltersMenu{deluge::l10n::String::STRING_FOR_FILTERS,
    {&lpfModeMenu, &globalLPFFreqMenu, &globalLPFResMenu, &globalLPFMorphMenu,
     &hpfModeMenu, &globalHPFFreqMenu, &globalHPFResMenu, &globalHPFMorphMenu}};
}
FxRoutingEditor fxRoutingEditor;
class RoutingControlItem final : public MenuItem {
public:
	enum class Field { Rate, Shape, Level };
	RoutingControlItem(Field field, const char* label) : field_(field), label_(label) {}
	std::string_view getName() const override { return label_; }
	std::string_view getTitle() const override { return label_; }
	int32_t getOccupiedSlots() const override { return 2; }
	bool showNotification() const override { return false; }

	void selectEncoderAction(int32_t offset) override {
		auto& editor = fxRoutingEditor;
		const auto* m = editor.state_.findModule(editor.actionModule_);
		if (!m || !offset) return;
		if (field_ == Field::Level) {
			editor.apply(editor.state_.configureValue(m->id, std::clamp<int>(m->valuePercent + offset, -100, 100)));
		}
		else if (field_ == Field::Shape) {
			editor.apply(editor.state_.configureControlLfo(m->id, m->lfoRate, std::clamp<int>(m->lfoShape + offset, 0, 3)));
		}
		else {
			const int step = Buttons::isShiftButtonPressed() ? 1 : 10;
			const int hz100 = std::clamp<int>(centiHz(m->lfoRate) + offset * step, 1, 10000);
			const uint32_t rate = (uint64_t(hz100) << 32) / (kSampleRate * 100);
			editor.apply(editor.state_.configureControlLfo(m->id, rate, m->lfoShape));
		}
		readValueAgain();
	}
	void beginSession(MenuItem*) override { readValueAgain(); }
	void readValueAgain() override {
		if (display->have7SEG()) display->setScrollingText(formatted());
	}
	void getNotificationValue(StringBuf& value) override { value.append(formatted()); }
	void renderInHorizontalMenu(const SlotPosition& slot) override {
		OLED::main.drawStringCentered(formatted(), slot.start_x, slot.start_y + 3, kTextSpacingX, kTextSpacingY, slot.width);
	}
	void renderOLED() override {
		OLED::main.drawScreenTitle(getTitle(), false);
		OLED::main.drawStringCentered(formatted(), 0, 19, kTextSpacingX, kTextSpacingY, OLED_MAIN_WIDTH_PIXELS);
	}
private:
	static int centiHz(uint32_t rate) {
		return (uint64_t(rate) * (kSampleRate * 100) + (uint64_t{1} << 31)) >> 32;
	}
	const char* formatted() {
		const auto* m = fxRoutingEditor.state_.findModule(fxRoutingEditor.actionModule_);
		if (!m) return "-";
		if (field_ == Field::Shape) {
			static constexpr const char* shapes[] = {"SINE", "TRI", "SQUARE", "SAW"};
			return shapes[m->lfoShape & 3];
		}
		if (field_ == Field::Level) snprintf(text_, sizeof(text_), "%d%%", int(m->valuePercent));
		else {
			const int hz100 = centiHz(m->lfoRate);
			snprintf(text_, sizeof(text_), "%d.%02d", hz100 / 100, hz100 % 100);
		}
		return text_;
	}
	Field field_;
	const char* label_;
	char text_[16]{};
};

namespace {
class RoutingControlMenu final : public HorizontalMenu {
public:
	RoutingControlMenu(const char* title, std::initializer_list<MenuItem*> items)
	    : HorizontalMenu(deluge::l10n::String::STRING_FOR_RATE, items), label_(title) {}
	std::string_view getName() const override { return label_; }
	std::string_view getTitle() const override { return label_; }
private:
	const char* label_;
};
RoutingControlItem routingRate{RoutingControlItem::Field::Rate, "RATE HZ"};
RoutingControlItem routingShape{RoutingControlItem::Field::Shape, "SHAPE"};
RoutingControlItem routingLevel{RoutingControlItem::Field::Level, "VALUE"};
RoutingControlMenu routingLfoMenu{"LFO", {&routingRate, &routingShape}};
RoutingControlMenu routingValueMenu{"VALUE", {&routingLevel}};
}


namespace {
using Text = deluge::l10n::String;
constexpr Text rootLabels[] = {
    Text::STRING_FOR_NL_FX_LOAD,
    Text::STRING_FOR_NL_FX_SAVE_AS, Text::STRING_FOR_NL_FX_MOVE_EQ, Text::STRING_FOR_NL_FX_MOVE_DELAY,
    Text::STRING_FOR_NL_FX_ADD_EQ, Text::STRING_FOR_NL_FX_ADD_DELAY, Text::STRING_FOR_NL_FX_REMOVE_EQ,
    Text::STRING_FOR_NL_FX_REMOVE_DELAY, Text::STRING_FOR_NL_FX_UNDO, Text::STRING_FOR_NL_FX_REDO,
    Text::STRING_FOR_NL_FX_CANCEL};
const char* rootActionLabel(int index) { return deluge::l10n::get(rootLabels[index]); }

constexpr uint16_t kValueTemplate = UINT16_MAX - 1;
constexpr uint16_t kLfoTemplate = UINT16_MAX;
const char* categoryName(uint8_t category) {
	return category == 2 ? "CONTROL" : category == 1 ? "AUDIO I/O" : "EFFECTS";
}
bool controlPort(Port port) { return port == Port::ControlOutput || isControlInput(port); }
bool inputPort(Port port) { return isControlInput(port) || isInputPort(port); }
}

uint16_t FxRoutingEditor::nextLfoId() const {
	for (uint16_t id = 256; id <= 256 + kMaxModules; ++id)
		if (!state_.hasModule(id)) return id;
	return 0;
}

int FxRoutingEditor::availableModuleCount(uint8_t category) const {
	if (!replacingModule_ && state_.draft().moduleCount >= kMaxModules) return 0;
	const auto* selected = replacingModule_ ? state_.findModule(actionModule_) : nullptr;
	if (selected && isControlSource(selected->type)) return category == 2 ? 2 : 0;
	if (category == 2) return replacingModule_ ? 0 : 2;
	if (category == 1) return (!state_.hasModule(kReverbBusId) || (replacingModule_ && actionModule_ == kReverbBusId))
	                          + (!state_.hasModule(kRecorderId) || (replacingModule_ && actionModule_ == kRecorderId));
	return (!state_.hasModule(kEqualizerId) || (replacingModule_ && actionModule_ == kEqualizerId))
	       + (!state_.hasModule(kDelayId) || (replacingModule_ && actionModule_ == kDelayId))
	       + (!state_.hasModule(kStutterId) || (replacingModule_ && actionModule_ == kStutterId))
	       + (!state_.hasModule(kModFxId) || (replacingModule_ && actionModule_ == kModFxId))
	       + (!state_.hasModule(kReverbSendId) || (replacingModule_ && actionModule_ == kReverbSendId))
	       + (!sound_ && (!state_.hasModule(kSaturationId) || (replacingModule_ && actionModule_ == kSaturationId)))
	       + (!sound_ && (!state_.hasModule(kFiltersId) || (replacingModule_ && actionModule_ == kFiltersId)))
	       + (!state_.hasModule(kBitReductionId) || (replacingModule_ && actionModule_ == kBitReductionId))
	       + (!state_.hasModule(kLevelPanId) || (replacingModule_ && actionModule_ == kLevelPanId))
	       + (!state_.hasModule(kCompressorId) || (replacingModule_ && actionModule_ == kCompressorId));
}
int FxRoutingEditor::availableModuleCount() const { return availableModuleCount(category_); }
int FxRoutingEditor::availableCategoryCount() const {
	return (availableModuleCount(0) > 0) + (availableModuleCount(1) > 0) + (availableModuleCount(2) > 0);
}
uint8_t FxRoutingEditor::availableCategory(int index) const {
	for (uint8_t category = 0; category < 3; ++category)
		if (availableModuleCount(category) && index-- == 0) return category;
	return 0;
}

uint16_t FxRoutingEditor::availableModule(int index) const {
	if (category_ == 2) return index < availableModuleCount(2) ? (index ? kValueTemplate : kLfoTemplate) : 0;
	if (category_ == 1) {
		if ((!state_.hasModule(kReverbBusId) || (replacingModule_ && actionModule_ == kReverbBusId)) && index-- == 0) return kReverbBusId;
		if ((!state_.hasModule(kRecorderId) || (replacingModule_ && actionModule_ == kRecorderId)) && index == 0) return kRecorderId;
		return 0;
	}
	if ((!state_.hasModule(kEqualizerId) || (replacingModule_ && actionModule_ == kEqualizerId)) && index-- == 0) return kEqualizerId;
	if ((!state_.hasModule(kDelayId) || (replacingModule_ && actionModule_ == kDelayId)) && index-- == 0) return kDelayId;
	if ((!state_.hasModule(kStutterId) || (replacingModule_ && actionModule_ == kStutterId)) && index-- == 0) return kStutterId;
	if ((!state_.hasModule(kModFxId) || (replacingModule_ && actionModule_ == kModFxId)) && index-- == 0) return kModFxId;
	if ((!state_.hasModule(kReverbSendId) || (replacingModule_ && actionModule_ == kReverbSendId)) && index-- == 0) return kReverbSendId;
	if (!sound_ && (!state_.hasModule(kSaturationId) || (replacingModule_ && actionModule_ == kSaturationId)) && index-- == 0) return kSaturationId;
	if (!sound_ && (!state_.hasModule(kFiltersId) || (replacingModule_ && actionModule_ == kFiltersId)) && index-- == 0) return kFiltersId;
	if ((!state_.hasModule(kBitReductionId) || (replacingModule_ && actionModule_ == kBitReductionId)) && index-- == 0) return kBitReductionId;
	if ((!state_.hasModule(kLevelPanId) || (replacingModule_ && actionModule_ == kLevelPanId)) && index-- == 0) return kLevelPanId;
	if ((!state_.hasModule(kCompressorId) || (replacingModule_ && actionModule_ == kCompressorId)) && index == 0) return kCompressorId;
	return 0;
}

namespace {
const char* colorName(int color) {
	const char* names[] = {"AUTO", "CYAN", "BLUE", "GREEN", "AMBER", "RED", "MAGENTA", "VIOLET", "WHITE"};
	return names[std::clamp(color, 0, 8)];
}
const char* processorName(uint16_t id) {
	if (id >= 256) return id == kValueTemplate || fxRoutingEditor.isValue(id) ? "VALUE" : "LFO";
	if (id == kReverbSendId) return "REVERB SEND";
	if (id == kReverbBusId) return "REVERB BUS";
	if (id == kSaturationId) return "SATURATION";
	if (id == kFiltersId) return "FILTERS";
	if (id == kBitReductionId) return "BIT REDUCTION";
	if (id == kLevelPanId) return "LEVEL / PAN";
	if (id == kCompressorId) return "COMPRESSOR";
	if (id == kRecorderId) return "RECORDER";
	return deluge::l10n::get(id == kEqualizerId ? deluge::l10n::String::STRING_FOR_EQ
	       : id == kDelayId ? deluge::l10n::String::STRING_FOR_DELAY
	       : id == kStutterId ? deluge::l10n::String::STRING_FOR_STUTTER : deluge::l10n::String::STRING_FOR_MOD_FX);
}
RGB routingPadColor(RGB color, bool active) {
	// Preserve the module hue while keeping idle pads distinct from selected ports.
	constexpr uint8_t idleIntensity = 48;
	return active ? color : color.adjust(idleIntensity, 1);
}

RGB moduleColor(ModuleType type, uint8_t color, bool bright) {
	// Peak each hue at full scale. The hardware brightness setting applies to the entire grid.
	constexpr RGB palette[] = {{}, {0, 204, 255}, {54, 109, 255}, {0, 255, 80}, {255, 95, 0},
	                           {255, 0, 0}, {255, 0, 170}, {136, 0, 255}, {255, 255, 255}};
	if (color == 0) color = type == ModuleType::Equalizer ? 1 : type == ModuleType::Delay ? 4
	                        : type == ModuleType::Stutter ? 6 : type == ModuleType::ModFX ? 3 : 8;
	return routingPadColor(palette[std::min<uint8_t>(color, 8)], bright);
}
const char* endpointModuleName(Endpoint endpoint) {
	if (endpoint.port == Port::ControlOutput) return processorName(endpoint.module);
	if (endpoint.module == kInputId) return "INPUT";
	if (endpoint.module == kOutputId) return "OUTPUT";
	if (endpoint.module == kEqualizerId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_EQ);
	if (endpoint.module == kDelayId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_DELAY);
	if (endpoint.module == kStutterId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_STUTTER);
	if (endpoint.module == kModFxId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_MOD_FX);
	if (endpoint.module == kReverbSendId) return "VERB SEND";
	if (endpoint.module == kReverbBusId) return "VERB BUS";
	if (endpoint.module == kSaturationId) return "SATURATION";
	if (endpoint.module == kFiltersId) return "FILTERS";
	if (endpoint.module == kBitReductionId) return "BIT REDUCTION";
	if (endpoint.module == kLevelPanId) return "LEVEL/PAN";
	if (endpoint.module == kCompressorId) return "COMPRESSOR";
	if (endpoint.module == kRecorderId) return "RECORDER";
	return "?";
}
const char* endpointPortName(Endpoint endpoint) {
	switch (endpoint.port) {
	case Port::LeftInput: return "L IN";
	case Port::RightInput: return "R IN";
	case Port::LeftOutput: return "L OUT";
	case Port::RightOutput: return "R OUT";
	case Port::DelayMixLeft: return "L MIX";
	case Port::DelayMixRight: return "R MIX";
	case Port::DelayWetLeft: return "L WET";
	case Port::DelayWetRight: return "R WET";
	case Port::Input: return "L/R IN";
	case Port::Output: return "L/R OUT";
	case Port::DelayMix: return "L/R MIX";
	case Port::DelayWet: return "L/R WET";
	case Port::MonoInput: return "MONO IN";
	case Port::MonoOutput: return "MONO OUT";
	case Port::GrainReverb: return "GRAIN VERB";
	case Port::ControlOutput: return "OUT";
	case Port::EqualizerBass: return "BASS";
	case Port::EqualizerBassFreq: return "BASS FREQ";
	case Port::EqualizerTreble: return "TREBLE";
	case Port::EqualizerTrebleFreq: return "TREB FREQ";
	case Port::ReverbAmount: return "AMOUNT";
	}
	return "?";
}
const char* endpointName(Endpoint e) {
	if (e.port == Port::ControlOutput) return fxRoutingEditor.isValue(e.module) ? "VALUE / OUT" : "LFO / OUT";
	if (e.port == Port::EqualizerBass) return "EQ / BASS";
	if (e.port == Port::EqualizerBassFreq) return "EQ / BASS FREQ";
	if (e.port == Port::EqualizerTreble) return "EQ / TREBLE";
	if (e.port == Port::EqualizerTrebleFreq) return "EQ / TREBLE FREQ";
	if (e.port == Port::ReverbAmount) return "VERB / AMOUNT";
	if (isMonoPort(e.port)) {
		if (e.module == kInputId) return isRightPort(e.port) ? "IN / R OUT" : "IN / L OUT";
		if (e.module == kOutputId) return isRightPort(e.port) ? "OUT / R IN" : "OUT / L IN";
		if (e.module == kEqualizerId) return isInputPort(e.port) ? (isRightPort(e.port) ? "EQ / R IN" : "EQ / L IN")
		                                                              : (isRightPort(e.port) ? "EQ / R OUT" : "EQ / L OUT");
		if (e.module == kDelayId) {
			if (isInputPort(e.port)) return isRightPort(e.port) ? "DELAY / R IN" : "DELAY / L IN";
			if (isWetPort(e.port)) return isRightPort(e.port) ? "DELAY / R WET" : "DELAY / L WET";
			return isRightPort(e.port) ? "DELAY / R MIX" : "DELAY / L MIX";
		}
		if (e.module == kStutterId) return isInputPort(e.port) ? (isRightPort(e.port) ? "STUT / R IN" : "STUT / L IN")
		                                                      : (isRightPort(e.port) ? "STUT / R OUT" : "STUT / L OUT");
		if (e.module == kModFxId && e.port == Port::GrainReverb) return "MOD / GRAIN VERB";
		if (e.module == kReverbBusId) return "VERB BUS / IN";
		if (e.module == kReverbSendId) return e.port == Port::MonoOutput ? "VERB SEND / OUT"
		    : isRightPort(e.port) ? "VERB SEND / R IN" : "VERB SEND / L IN";
		if (e.module == kSaturationId) return isInputPort(e.port) ? (isRightPort(e.port) ? "SAT / R IN" : "SAT / L IN")
		                                                          : (isRightPort(e.port) ? "SAT / R OUT" : "SAT / L OUT");
		if (e.module == kFiltersId) return isInputPort(e.port) ? (isRightPort(e.port) ? "FILTER / R IN" : "FILTER / L IN")
		                                                       : (isRightPort(e.port) ? "FILTER / R OUT" : "FILTER / L OUT");
		if (e.module == kBitReductionId) return isInputPort(e.port) ? (isRightPort(e.port) ? "REDUCE / R IN" : "REDUCE / L IN")
		                                                            : (isRightPort(e.port) ? "REDUCE / R OUT" : "REDUCE / L OUT");
		if (e.module == kModFxId) return isInputPort(e.port) ? (isRightPort(e.port) ? "MOD / R IN" : "MOD / L IN")
		                                                    : (isRightPort(e.port) ? "MOD / R OUT" : "MOD / L OUT");
		if (e.module == kLevelPanId) return isInputPort(e.port) ? (isRightPort(e.port) ? "LEVEL / R IN" : "LEVEL / L IN")
		                                                        : (isRightPort(e.port) ? "LEVEL / R OUT" : "LEVEL / L OUT");
		if (e.module == kCompressorId) return isInputPort(e.port) ? (isRightPort(e.port) ? "COMP / R IN" : "COMP / L IN")
		                                                          : (isRightPort(e.port) ? "COMP / R OUT" : "COMP / L OUT");
		if (e.module == kRecorderId) return isRightPort(e.port) ? "REC / R IN" : "REC / L IN";
	}
	if (e.module == kInputId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_IN);
	if (e.module == kOutputId) return deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_OUT);
	if (e.module == kEqualizerId) return e.port == Port::Input ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_EQ_IN) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_EQ_OUT);
	if (e.module == kDelayId) return e.port == Port::Input ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_DELAY_IN) : e.port == Port::DelayWet ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_WET) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_MIX);
	return "?";
}
using Domain = RoutingState::Domain;
Domain presetDomain;
struct PresetHistory final : ConsequenceFxRouting::PresetValues {
	Song* song = currentSong;
	Clip* clip = song->getCurrentClip();
	Output* track = clip->output;
	ParamManagerForTimeline* manager = soundEditor.currentParamManager;
	ModControllableAudio* processor = soundEditor.currentModControllable;
	Sound* sound = presetDomain == Domain::Sound ? soundEditor.currentSound : nullptr;
	PresetChange* change{};

	bool currentLocked() const override {
		if (playbackHandler.playbackState || AudioEngine::audioRoutineLocked || currentSong != song
		    || song->getCurrentClip() != clip || clip->output != track || !manager || !processor
		    || manager != soundEditor.currentParamManager || processor != soundEditor.currentModControllable
		    || processor->delay.isActive()) return false;
		if (sound) return soundEditor.currentSound == sound && sound->skippingRendering;
		if (track->type == OutputType::AUDIO) return static_cast<AudioOutput*>(track)->isSkippingRendering();
		return track->type == OutputType::KIT && soundEditor.editingKitAffectEntire()
		       && !static_cast<Kit*>(track)->drumsWithRenderingActive.getNumElements();
	}
	bool ready(bool redo) const override {
		return currentLocked() && change && change->ready(redo, *manager, *processor);
	}
	void publish(bool redo) override {
		char memory[MODEL_STACK_MAX_SIZE];
		change->apply(redo, soundEditor.getCurrentModelStack(memory), *manager, *processor);
	}
	void destroy() override {
		if (change) change->destroy();
		this->~PresetHistory();
		delugeDealloc(this);
	}
};
PresetHistory* pendingPreset{};
bool validateValue(const Patch& patch, const PresetValue& value) {
	return fxRoutingEditor.canRevert() && soundEditor.currentModControllable
	       && recognizedPresetValue(patch, presetDomain, *soundEditor.currentModControllable, value);
}
bool validateSnapshot(const GraphPreset& snapshot) {
	return fxRoutingEditor.canRevert() && soundEditor.currentParamManager && soundEditor.currentModControllable
	       && validateCompletePreset(snapshot, presetDomain, *soundEditor.currentParamManager, *soundEditor.currentModControllable);
}
bool acceptPreset(const GraphPreset& preset) {
	using namespace deluge::l10n;
	if (playbackHandler.playbackState) { display->displayPopup(get(deluge::l10n::String::STRING_FOR_NL_FX_STOP)); return false; }
	if (pendingPreset || !validateSnapshot(preset)) return false;
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(PresetHistory));
	if (!memory) { display->displayError(::Error::INSUFFICIENT_RAM); return false; }
	if (!fxRoutingEditor.canRevert()) { delugeDealloc(memory); return false; }
	auto* history = new (memory) PresetHistory;
	if (history->currentLocked())
		history->change = PresetChange::create(preset, presetDomain, *history->manager, *history->processor);
	if (history->ready(true)) {
		pendingPreset = history;
		fxRoutingEditor.loadPreset(preset.graph);
		if (!pendingPreset) return true;
		pendingPreset = nullptr;
	}
	history->destroy();
	display->displayPopup(get(deluge::l10n::String::STRING_FOR_NL_FX_BUSY));
	return false;
}
void saveSnapshot(const Patch& patch) {
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(GraphPreset));
	if (!memory) { display->displayError(::Error::INSUFFICIENT_RAM); return; }
	auto* snapshot = new (memory) GraphPreset{};
	if (fxRoutingEditor.canRevert() && soundEditor.currentParamManager && soundEditor.currentModControllable
	    && captureNativeValues(patch, presetDomain, *soundEditor.currentParamManager, *snapshot)
	    && captureProcessorSettings(*soundEditor.currentModControllable, *snapshot))
		openRoutingPresetSave(*snapshot, validateSnapshot);
	else display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BUSY));
	snapshot->~GraphPreset();
	delugeDealloc(snapshot);
}
void showRoutingError(deluge::fx_routing::Error error) {
	using RoutingError = deluge::fx_routing::Error;
	switch (error) {
	case RoutingError::Busy: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BUSY)); break;
	case RoutingError::NoMemory: display->displayError(::Error::INSUFFICIENT_RAM); break;
	case RoutingError::Cycle: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_FEEDBACK)); break;
	case RoutingError::InvalidPort: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INCOMPATIBLE)); break;
	case RoutingError::DuplicateModule: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_ALREADY_WIRED)); break;
	case RoutingError::Capacity:
	case RoutingError::BufferCapacity:
	case RoutingError::InstructionCapacity: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_NO_SPACE)); break;
	default: display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INVALID)); break;
	}
}
}

bool FxRoutingEditor::opened() {
	output_ = nullptr;
	audioOwner_ = nullptr;
	sound_ = nullptr;
	soundOwner_ = nullptr;
	soundOwnerIdentity_ = 0;
	Patch soundPatch{};
	ENTER_CRITICAL_SECTION();
	song_ = currentSong;
	clip_ = song_ ? song_->getCurrentClip() : nullptr;
	track_ = clip_ ? clip_->output : nullptr;
	const auto trackType = track_ ? track_->type : OutputType::NONE;
	const bool enabled = track_ && graphEnabled(track_->fxRoutingMode(), runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting));
	kitBus_ = trackType == OutputType::KIT && soundEditor.editingKitAffectEntire();
	if (trackType == OutputType::SYNTH || (trackType == OutputType::KIT && !kitBus_)) sound_ = soundEditor.currentSound;
	if (trackType == OutputType::AUDIO) {
		output_ = static_cast<AudioOutput*>(track_);
		outputIdentity_ = output_->fxIdentity_;
		outputMembership_ = output_->routingMembershipSnapshotLocked();
	}
	EXIT_CRITICAL_SECTION();
	if (!track_ || !enabled) return false;
	if (kitBus_) {
		ENTER_CRITICAL_SECTION();
		const bool selected = kitTarget_.captureLocked(song_, clip_, static_cast<Kit*>(track_));
		auto* owner = selected ? kitTarget_.pinSelectedRoutingOwnerLocked() : nullptr;
		if (owner) {
			audioOwner_ = owner;
			soundPatch = owner->state().patch();
			Kit::kitRoutingOwnerRegistry().unpinLocked(*owner);
		}
		EXIT_CRITICAL_SECTION();
		if (!selected) return false;
		if (!owner) {
			soundPatch = RoutingState::defaultPatch();
			AudioRoutingOwner* candidate = nullptr;
			if (KitBusTarget::prepareUnpublishedRoutingOwner(soundPatch, true, candidate) != deluge::fx_routing::Error::None) return false;
			ENTER_CRITICAL_SECTION();
			const bool attached = audioSelectionValidLocked() && kitTarget_.attachSelectedRoutingOwnerLocked(candidate);
			if (attached) audioOwner_ = candidate;
			EXIT_CRITICAL_SECTION();
			if (!attached) { candidate->discardUnattached(); return false; }
		}
	}
	else if (trackType == OutputType::SYNTH || trackType == OutputType::KIT) {
		ENTER_CRITICAL_SECTION();
		const uint32_t generation = Sound::routingRetirementGeneration();
		const bool selected = Sound::routingRetirementGenerationIsCurrent(generation) && soundSelectionValidLocked();
		auto* owner = selected ? sound_->routingOwner() : nullptr;
		if (owner) {
			soundOwner_ = owner;
			soundOwnerIdentity_ = owner->identity();
			soundPatch = owner->patch();
		}
		EXIT_CRITICAL_SECTION();
		if (!selected) return false;
		if (!owner) {
			SoundRoutingOwner::Allocator allocator{
			    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
			    [](void* memory) { delugeDealloc(memory); }};
			constexpr size_t scratchBytes = (kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample);
			owner = SoundRoutingOwner::create(allocator, scratchBytes);
			if (!owner) return false;
			if (!owner->primeForLiveSound()) {
				owner->discardUnattached();
				return false;
			}
			ENTER_CRITICAL_SECTION();
			const bool attached = Sound::routingRetirementGenerationIsCurrent(generation)
			                      && soundSelectionValidLocked() && sound_->attachRoutingOwnerLocked(owner);
			if (attached) {
				soundOwner_ = owner;
				soundOwnerIdentity_ = owner->identity();
				soundPatch = owner->patch();
			}
			EXIT_CRITICAL_SECTION();
			if (!attached) { owner->discardUnattached(); return false; }
		}
	}
	else if (trackType == OutputType::AUDIO) {
		ENTER_CRITICAL_SECTION();
		const bool selected = audioSelectionValidLocked();
		auto* owner = selected ? AudioOutput::pinSelectedRoutingOwnerLocked(song_, clip_, output_, outputIdentity_) : nullptr;
		const bool legacyCustom = selected && !owner && output_->fxRouting.hasCustomPatch();
		if (owner) {
			audioOwner_ = owner;
			soundPatch = owner->state().patch();
			AudioOutput::routingOwnerRegistry().unpinLocked(*owner);
		}
		else if (selected && !legacyCustom) soundPatch = output_->fxRouting.patch();
		EXIT_CRITICAL_SECTION();
		// Never replace an embedded custom graph with a default owner. Its
		// migration must preserve active Delay and transition state separately.
		if (!selected || legacyCustom) return false;
		if (!owner) {
			AudioRoutingOwner* candidate = nullptr;
			if (AudioOutput::prepareUnpublishedRoutingOwner(soundPatch, true, candidate) != deluge::fx_routing::Error::None) return false;
			ENTER_CRITICAL_SECTION();
			const bool attached = audioSelectionValidLocked()
			                      && AudioOutput::attachSelectedRoutingOwnerLocked(song_, clip_, output_, outputIdentity_, outputMembership_, candidate);
			if (attached) { audioOwner_ = candidate; soundPatch = candidate->state().patch(); }
			EXIT_CRITICAL_SECTION();
			if (!attached) { candidate->discardUnattached(); return false; }
		}
	}
	else return false;
	if (!state_.open(soundPatch, sound_ ? RoutingState::Domain::Sound : RoutingState::Domain::Audio)) return false;
	mode_ = Mode::Grid;
	page_ = 0;
	hasSelectedEndpoint_ = endpointLatched_ = false;
	parameterSelected_ = false;
	padSelection_.clear();
	choice_ = 0;
	activeGainGesture_ = 0;
	focusRegained();
	return true;
}

bool FxRoutingEditor::targetStillValid() const {
	if (sound_) {
		ENTER_CRITICAL_SECTION();
		const bool valid = soundSelectionValidLocked() && sound_->routingOwner() == soundOwner_
		                   && soundOwner_ && soundOwner_->identity() == soundOwnerIdentity_;
		EXIT_CRITICAL_SECTION();
		return valid;
	}
	ENTER_CRITICAL_SECTION();
	const bool valid = audioSelectionValidLocked() && audioOwner_ && RoutingBus{kitBus_}.targetLocked(*audioOwner_, song_) == track_;
	EXIT_CRITICAL_SECTION();
	return valid;
}

bool FxRoutingEditor::audioSelectionValidLocked() const {
	if (kitBus_) return kitTarget_.currentLocked() && soundEditor.editingKitAffectEntire();
	return song_ && currentSong == song_ && clip_ && song_->getCurrentClip() == clip_
	       && output_ && track_ == output_ && clip_->output == track_ && track_->type == OutputType::AUDIO
	       && output_->fxIdentity_ == outputIdentity_
	       && output_->routingMembershipCurrentLocked(outputMembership_, song_)
	       && track_->fxRoutingMode() == RoutingMode::Graph
	       && runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting);
}

bool FxRoutingEditor::snapshotAudioPatch(Patch& patch) const {
	ENTER_CRITICAL_SECTION();
	const bool valid = audioSelectionValidLocked() && audioOwner_ && RoutingBus{kitBus_}.targetLocked(*audioOwner_, song_) == track_;
	if (valid) patch = audioOwner_->state().patch();
	EXIT_CRITICAL_SECTION();
	return valid;
}

bool FxRoutingEditor::soundSelectionValidLocked() const {
	if (!currentSong || currentSong != song_ || currentSong->getCurrentClip() != clip_
	    || !clip_ || clip_->output != track_ || !track_ || !sound_ || soundEditor.currentSound != sound_
	    || track_->fxRoutingMode() != RoutingMode::Graph
	    || !runtimeFeatureSettings.isOn(RuntimeFeatureSettingType::NLFXRouting)) return false;
	if (track_->type == OutputType::SYNTH)
		return static_cast<Sound*>(static_cast<SoundInstrument*>(track_)) == sound_;
	if (track_->type == OutputType::KIT) {
		Drum* selected = static_cast<Kit*>(track_)->selectedDrum;
		return selected && selected->type == DrumType::SOUND
		       && static_cast<Sound*>(static_cast<SoundDrum*>(selected)) == sound_;
	}
	return false;
}

const Patch& FxRoutingEditor::currentPatch() const {
	return soundOwner_->patch();
}

void FxRoutingEditor::closeInvalidTarget() {
	// Do not refocus SoundEditor after its Clip has gone: it retains the old
	// parameter-manager pointer. Return to Song view once a Song exists again.
	if (currentSong && !sdRoutineLock && isUIOpen(this)) changeRootUI(&sessionView);
}

void FxRoutingEditor::focusRegained() {
	// The routing grid redraws every pad but the playback cursor lives outside the pad image.
	PadLEDs::clearTickSquares(false);
	refresh();
}

void FxRoutingEditor::invalidateClip(const Clip* clip) {
	if (clip_ != clip) return;
	// The Clip destructor can run during storage work. Invalidate pointers only;
	// UI stack changes must wait until the current event returns.
	clip_ = nullptr;
	track_ = nullptr;
	output_ = nullptr;
	audioOwner_ = nullptr;
	sound_ = nullptr;
	soundOwner_ = nullptr;
	song_ = nullptr;
	activeGainGesture_ = 0;
}

void FxRoutingEditor::routingChangedByUndo() {
	if (!targetStillValid()) { closeInvalidTarget(); return; }
	hasSelectedEndpoint_ = endpointLatched_ = false;
	activeGainGesture_ = 0;
	if (sound_) state_.open(currentPatch(), RoutingState::Domain::Sound);
	else {
		Patch patch{};
		if (!snapshotAudioPatch(patch)) { closeInvalidTarget(); return; }
		state_.open(patch, RoutingState::Domain::Audio);
	}
	mode_ = Mode::Grid;
	refresh();
}

void FxRoutingEditor::disconnectSelected() {
	state_.cancelGesture();
	padSelection_.clear();
	hasSelectedEndpoint_ = parameterSelected_ = endpointLatched_ = false;
	apply(state_.disconnect());
}

int FxRoutingEditor::browsedCable() const {
	if (mode_ != Mode::Connections && !(mode_ == Mode::Grid && hasSelectedEndpoint_
	    && !state_.gestureActive() && !connectionPending() && state_.selectedCable() < 0)) return -1;
	if (choice_ < 0 || choice_ >= connectionCount_) return -1;
	const int index = connectionIndices_[choice_];
	return index < state_.draft().cableCount ? index : -1;
}

ActionResult FxRoutingEditor::timerCallback() {
	if (endpointLatched_ && hasSelectedEndpoint_) {
		latchDim_ = !latchDim_;
		uiNeedsRendering(this);
		uiTimerManager.setTimer(TimerName::UI_SPECIFIC, 300);
	}
	return ActionResult::DEALT_WITH;
}

void FxRoutingEditor::refresh() {
	uiNeedsRendering(this);
	if (!targetStillValid()) return;
	if (display->have7SEG()) {
		if (mode_ == Mode::ParameterDetail && soundEditor.getCurrentMenuItem())
			soundEditor.getCurrentMenuItem()->readValueAgain();
		else if (mode_ == Mode::ConfirmRemove) display->setScrollingText(choice_ ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_REMOVE) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CANCEL));
		else if (mode_ == Mode::Placing) display->setScrollingText(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CHOOSE_PAD));
		else if (mode_ == Mode::BrowseCategories) display->setScrollingText(categoryName(availableCategory(choice_)));
		else if (mode_ == Mode::BrowseModules) display->setScrollingText(processorName(availableModule(choice_)));
		else if (mode_ == Mode::ModuleActions) display->setScrollingText(choice_ == 0 ? "EDIT" : choice_ == 1 ? "REPLACE" : choice_ == 2 ? "DELETE" : "COLOR");
		else if (mode_ == Mode::ColorChoice) display->setScrollingText(colorName(choice_));
		else if (mode_ == Mode::RootActions) display->setScrollingText(rootActionLabel(choice_));
		else if (mode_ == Mode::CableActions) {
			const char* names[] = {deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_DISCONNECT), deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_MUTE_TOGGLE), deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INSERT_EQ), deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INSERT_DELAY), deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BYPASS), deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CANCEL)};
			display->setScrollingText(names[choice_]);
		}
		else if (connectionPending()) display->setScrollingText(endpointName(selectedEndpoint_));
		else if (const int index = browsedCable(); index >= 0) {
			const auto& cable = state_.draft().cables[index];
			char label[64];
			snprintf(label, sizeof(label), "%u/%u %s > %s", unsigned(choice_ + 1), unsigned(connectionCount_),
			         endpointName(cable.from), endpointName(cable.to));
			display->setScrollingText(label);
		}
		else if (parameterSelected_ && parameterLabel_) display->setScrollingText(parameterLabel_);
		else if (state_.gestureActive() && state_.selectedCable() < 0) display->setScrollingText(endpointName(state_.heldEndpoint()));
		else if (state_.selectedCable() >= 0) {
			const auto& cable = state_.draft().cables[state_.selectedCable()];
			char label[48];
			snprintf(label, sizeof(label), "%s > %s", endpointName(cable.from), endpointName(cable.to));
			display->setScrollingText(label);
		}
		else display->setText(deluge::l10n::get(deluge::l10n::String::STRING_FOR_FX_ROUTING));
	}
	renderUIsForOled();
}

void FxRoutingEditor::resetGraph(bool blank) {
	if (!targetStillValid()) return;
	const auto domain = sound_ ? Domain::Sound : Domain::Audio;
	apply(state_.replacePatch(blank ? RoutingState::blankPatch() : RoutingState::defaultPatch(domain)));
}

bool FxRoutingEditor::loadPreset(const Patch& patch) {
	if (!targetStillValid()) return false;
	auto result = state_.replacePatch(patch);
	if (result != State::Result::Changed) return false;
	hasSelectedEndpoint_ = endpointLatched_ = false;
	mode_ = Mode::Grid;
	return apply(result);
}

bool FxRoutingEditor::apply(State::Result result, bool gainEdit) {
	if (hasSelectedEndpoint_ && !state_.hasModule(selectedEndpoint_.module)) {
		hasSelectedEndpoint_ = endpointLatched_ = false;
	}
	if (result == State::Result::Changed) return sound_ ? applySound(gainEdit) : applyAudio(gainEdit);
	if (result == State::Result::Rejected) showRoutingError(state_.lastError());
	refresh();
	return result != State::Result::Rejected;
}
ConsequenceFxRouting* FxRoutingEditor::gainTargetLocked(uint32_t gesture) const {
	if (!gesture || activeGainGesture_ != gesture) return nullptr;
	// Allocation can clear history and reuse both addresses. Read the live head,
	// never a pointer saved across preparation or an earlier encoder turn.
	auto* head = actionLogger.firstAction[BEFORE];
	auto* entry = head ? head->firstConsequence : nullptr;
	if (!entry || entry->type != Consequence::FX_ROUTING_CHANGE || entry->next) return nullptr;
	auto* route = static_cast<ConsequenceFxRouting*>(entry);
	return route->gainGesture == gesture ? route : nullptr;
}

uint32_t FxRoutingEditor::matchingGainLocked(int selected) const {
	if (selected < 0 || !gainTargetLocked(activeGainGesture_)) return 0;
	const auto& cable = state_.draft().cables[selected];
	return cable.from == gainSource_ && cable.to == gainDestination_ ? activeGainGesture_ : 0;
}

void FxRoutingEditor::commitEdit(Action* action, ConsequenceFxRouting* consequence, int gainCable) {
	activeGainGesture_ = 0;
	// Never recycle a gesture ID. At exhaustion, keep separate Undo steps.
	if (gainCable >= 0 && lastGainGesture_ != UINT32_MAX) {
		activeGainGesture_ = ++lastGainGesture_;
		consequence->gainGesture = activeGainGesture_;
		gainSource_ = state_.draft().cables[gainCable].from;
		gainDestination_ = state_.draft().cables[gainCable].to;
	}
	if (pendingPreset) {
		consequence->preset = pendingPreset;
		pendingPreset = nullptr;
		consequence->publishPresetValues(AFTER);
	}
	actionLogger.commitRoutingAction(action);
}

bool FxRoutingEditor::applyAudio(bool gainEdit) {
	const RoutingBus bus{kitBus_};
	AudioRoutingOwner* owner = nullptr;
	Song* const song = song_;
	ENTER_CRITICAL_SECTION();
	if (audioSelectionValidLocked()) {
		owner = kitBus_ ? kitTarget_.pinSelectedRoutingOwnerLocked()
		                : AudioOutput::pinSelectedRoutingOwnerLocked(song_, clip_, output_, outputIdentity_);
		if (owner && owner != audioOwner_) {
			bus.registry().unpinLocked(*owner);
			owner = nullptr;
		}
	}
	EXIT_CRITICAL_SECTION();
	if (!owner) { closeInvalidTarget(); return false; }

	// Keep the target owner pinned across every allocation and cleanup. These
	// copies belong to this event, not to an Output which may disappear.
	struct Snapshot { Patch before{}, after{}; };
	void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(Snapshot));
	auto* snapshot = memory ? new (memory) Snapshot : nullptr;
	bool same = false, captured = false;
	if (snapshot) {
		ENTER_CRITICAL_SECTION();
		captured = song_ == song && audioSelectionValidLocked() && bus.targetLocked(*owner, song) == track_;
		if (captured) {
			snapshot->before = owner->state().patch();
			snapshot->after = state_.lastValidPatch();
			same = !pendingPreset && State::samePatch(snapshot->before, snapshot->after);
		}
		EXIT_CRITICAL_SECTION();
	}
	const int selected = state_.selectedCable();
	ENTER_CRITICAL_SECTION();
	const uint32_t coalesce = captured && !same && gainEdit ? matchingGainLocked(selected) : 0;
	EXIT_CRITICAL_SECTION();
	ConsequenceFxRouting* consequence = nullptr;
	Action* action = nullptr;
	if (captured && !same && !coalesce) {
		void* actionMemory = GeneralMemoryAllocator::get().allocExternal(sizeof(ConsequenceFxRouting));
		if (actionMemory) consequence = new (actionMemory) ConsequenceFxRouting(song, owner, snapshot->before, snapshot->after, bus.kit);
		if (consequence && !consequence->valid()) {
			consequence->~ConsequenceFxRouting();
			delugeDealloc(consequence);
			consequence = nullptr;
		}
		if (consequence) action = actionLogger.prepareRoutingAction(consequence);
	}
	AudioRoutingOwner::Allocator allocator{
	    [](size_t size) { return GeneralMemoryAllocator::get().allocExternal(size); },
	    [](void* pointer) { delugeDealloc(pointer); }};
	auto* prepared = captured && !same && (coalesce || action) ? AudioRoutingOwner::PreparedEdit::create(allocator) : nullptr;
	bool applied = false;
	if (prepared) {
		ENTER_CRITICAL_SECTION();
		const bool valid = song_ == song && audioSelectionValidLocked() && bus.targetLocked(*owner, song) == track_ && !AudioEngine::audioRoutineLocked
		                   && State::samePatch(snapshot->before, owner->state().patch())
		                   && State::samePatch(snapshot->after, state_.lastValidPatch());
		const uint32_t rate = valid ? bus.rateLocked(track_, song) : 0;
		const bool ready = valid && prepared->snapshotLocked(bus.registry(), *owner, song,
		                                                      snapshot->after, true, rate);
		EXIT_CRITICAL_SECTION();
		applied = ready && prepared->prepare() == deluge::fx_routing::Error::None;
		ENTER_CRITICAL_SECTION();
		auto* gain = gainTargetLocked(coalesce);
		const bool stillValid = song_ == song && audioSelectionValidLocked() && bus.targetLocked(*owner, song) == track_ && !AudioEngine::audioRoutineLocked
		                        && State::samePatch(snapshot->before, owner->state().patch())
		                        && State::samePatch(snapshot->after, state_.lastValidPatch())
		                        && (!coalesce || gain);
		const uint32_t rateNow = stillValid ? bus.rateLocked(track_, song) : 0;
		applied = applied && stillValid && (!pendingPreset || pendingPreset->currentLocked())
		          && prepared->commitLocked(song, true, rateNow) == deluge::fx_routing::Error::None;
		if (applied && gain) gain->setAfter(snapshot->after);
		EXIT_CRITICAL_SECTION();
	}
	if (applied) {
		if (coalesce) actionLogger.updateAction(actionLogger.firstAction[BEFORE]);
		else commitEdit(action, consequence, gainEdit ? selected : -1);
	}
	if (prepared) prepared->discard();
	if (!applied && action) {
		action->prepareForDestruction(BEFORE, nullptr);
		action->~Action();
		delugeDealloc(action);
	}
	else if (!applied && consequence) { consequence->~ConsequenceFxRouting(); delugeDealloc(consequence); }
	if (snapshot) { snapshot->~Snapshot(); delugeDealloc(snapshot); }
	ENTER_CRITICAL_SECTION();
	bus.registry().unpinLocked(*owner);
	EXIT_CRITICAL_SECTION();
	if (same && captured) { refresh(); return true; }
	if (applied) {
		if (!targetStillValid()) { closeInvalidTarget(); return false; }
		refresh();
		return true;
	}
	if (!targetStillValid()) { closeInvalidTarget(); return false; }
	if (!state_.rollbackLastEdit()) {
		Patch current{};
		if (!snapshotAudioPatch(current)) { closeInvalidTarget(); return false; }
		state_.open(current, RoutingState::Domain::Audio);
	}
	display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BUSY));
	refresh();
	return false;
}

bool FxRoutingEditor::applySound(bool gainEdit) {
	if (!targetStillValid()) { closeInvalidTarget(); return false; }
	if (!pendingPreset && State::samePatch(currentPatch(), state_.lastValidPatch())) { refresh(); return true; }
	const Patch before = currentPatch();
	const Patch after = state_.lastValidPatch();
	auto stillCurrent = [&] {
		return targetStillValid() && State::samePatch(before, currentPatch())
		       && State::samePatch(after, state_.lastValidPatch());
	};
	const int selected = state_.selectedCable();
	ENTER_CRITICAL_SECTION();
	const uint32_t coalesce = gainEdit ? matchingGainLocked(selected) : 0;
	EXIT_CRITICAL_SECTION();
	ConsequenceFxRouting* consequence = nullptr;
	Action* action = nullptr;
	if (!coalesce) {
		void* memory = GeneralMemoryAllocator::get().allocExternal(sizeof(ConsequenceFxRouting));
		if (memory && stillCurrent())
			consequence = new (memory) ConsequenceFxRouting(song_, track_, sound_, soundOwner_, before, after);
		else if (memory) delugeDealloc(memory);
		if (consequence && !consequence->valid()) {
			consequence->~ConsequenceFxRouting();
			delugeDealloc(consequence);
			consequence = nullptr;
		}
		if (consequence) action = actionLogger.prepareRoutingAction(consequence);
	}
	void* memory = (coalesce || action) && stillCurrent()
	                   ? GeneralMemoryAllocator::get().allocExternal(sizeof(SoundRoutingOwner::PreparedEdit)) : nullptr;
	auto* prepared = memory ? new (memory) SoundRoutingOwner::PreparedEdit : nullptr;
	SoundRoutingOwner* owner = nullptr;
	uint32_t rate = 0;
	bool applied = false;
	if (prepared && stillCurrent()) {
		ENTER_CRITICAL_SECTION();
		if (soundSelectionValidLocked() && sound_->routingOwner() == soundOwner_
		    && soundOwner_->identity() == soundOwnerIdentity_) {
			owner = soundOwner_;
			rate = sound_->routingDelayRateSnapshot();
		}
		EXIT_CRITICAL_SECTION();
		if (owner) applied = owner->preparePatch(after, true, *prepared, rate) == deluge::fx_routing::Error::None;
	}
	if (applied) applied = stillCurrent();
	ENTER_CRITICAL_SECTION();
	auto* gain = gainTargetLocked(coalesce);
	if (applied) applied = (!pendingPreset || pendingPreset->currentLocked()) && (!coalesce || gain) && soundSelectionValidLocked() && sound_->routingOwner() == owner
	                       && owner->identity() == soundOwnerIdentity_ && sound_->routingDelayRateSnapshot() == rate
	                       && !AudioEngine::audioRoutineLocked
	                       && prepared->canCommit() && prepared->commit() == deluge::fx_routing::Error::None;
	if (applied && gain) gain->setAfter(after);
	EXIT_CRITICAL_SECTION();
	if (applied) {
		if (coalesce) actionLogger.updateAction(actionLogger.firstAction[BEFORE]);
		else commitEdit(action, consequence, gainEdit ? selected : -1);
	}
	if (prepared) { prepared->~PreparedEdit(); delugeDealloc(prepared); }
	if (applied) {
		if (!targetStillValid()) { closeInvalidTarget(); return false; }
		refresh();
		return true;
	}
	if (action) {
		action->prepareForDestruction(BEFORE, nullptr);
		action->~Action();
		delugeDealloc(action);
	}
	else if (consequence) { consequence->~ConsequenceFxRouting(); delugeDealloc(consequence); }
	if (!targetStillValid()) { closeInvalidTarget(); return false; }
	if (!state_.rollbackLastEdit()) state_.open(currentPatch(), RoutingState::Domain::Sound);
	display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BUSY));
	refresh();
	return false;
}

Value<int32_t>* FxRoutingEditor::parameterAt(uint8_t x, uint8_t y, const char*& label, uint16_t* moduleId) const {
	for (int i = 0; i < state_.draft().moduleCount; ++i) {
		const auto& module = state_.draft().modules[i];
		if (module.page != page_ || module.row != y || x <= module.column || x >= module.column + moduleWidth(module.type)) continue;
		const auto dx = x - module.column;
		if (moduleId) *moduleId = module.id;
		if (module.type == ModuleType::Equalizer) {
			switch (dx) {
			case 2: label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BASS); return &bassMenu;
			case 3: label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BASS_FREQ); return &bassFreqMenu;
			case 4: label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_TREBLE); return &trebleMenu;
			case 5: label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_TREBLE_FREQ); return &trebleFreqMenu;
			}
		}
		else if (module.type == ModuleType::Delay) {
			if (dx == 2) { label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_DELAY_RATE); return sound_ ? static_cast<Value<int32_t>*>(&delayRateMenu) : &globalDelayRateMenu; }
			if (dx == 3) { label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_DELAY_AMOUNT); return sound_ ? static_cast<Value<int32_t>*>(&delayFeedbackMenu) : &globalDelayFeedbackMenu; }
		}
		else if (module.type == ModuleType::Stutter && dx == 2) {
			label = deluge::l10n::get(deluge::l10n::String::STRING_FOR_STUTTER_RATE);
			return &stutterRateMenu;
		}
		else if (module.type == ModuleType::ModFX) {
			switch (dx) {
			case 2: label = "DEPTH"; return sound_ ? static_cast<Value<int32_t>*>(&modFXDepthMenu) : &globalModFXDepthMenu;
			case 3: label = "RATE"; return sound_ ? static_cast<Value<int32_t>*>(&modFXRateMenu) : &globalModFXRateMenu;
			case 4: label = "FEEDBACK"; return &modFXFeedbackMenu;
			case 5: label = "OFFSET"; return &modFXOffsetMenu;
			}
		}
		else if (module.type == ModuleType::ReverbSend && dx == 2) {
			label = "AMOUNT";
			return sound_ ? static_cast<Value<int32_t>*>(&reverbAmountMenu) : &globalReverbSendAmountMenu;
		}
		else if (module.type == ModuleType::BitReduction) {
			if (dx == 2) { label = "BITCRUSH"; return &bitcrushMenu; }
			if (dx == 3) { label = "DECIMATION"; return &srrMenu; }
		}
		else if (module.type == ModuleType::LevelPan) {
			if (dx == 2) { label = "VOLUME"; return sound_ ? static_cast<Value<int32_t>*>(&volumeMenu) : &globalLevelMenu; }
			if (dx == 3) { label = "PAN"; return sound_ ? static_cast<Value<int32_t>*>(&panMenu) : &globalPanMenu; }
		}
		else if (module.type == ModuleType::Compressor && dx == 2) {
			label = "THRESHOLD"; return &threshold;
		}
		else if (module.type == ModuleType::Filters) {
			switch (dx) {
			case 2: label = "LPF FREQUENCY"; return &globalLPFFreqMenu;
			case 3: label = "LPF RESONANCE"; return &globalLPFResMenu;
			case 4: label = "LPF MORPH"; return &globalLPFMorphMenu;
			case 5: label = "HPF FREQUENCY"; return &globalHPFFreqMenu;
			case 6: label = "HPF RESONANCE"; return &globalHPFResMenu;
			case 7: label = "HPF MORPH"; return &globalHPFMorphMenu;
			}
		}
	}
	return nullptr;
}

bool FxRoutingEditor::openModuleMenu(uint16_t moduleId, Value<int32_t>* parameter) {
	const auto* module = state_.findModule(moduleId);
	if (!module) return false;
	actionModule_ = moduleId;
	HorizontalMenu* menu = module->type == ModuleType::Lfo ? &routingLfoMenu
	                       : module->type == ModuleType::Value ? &routingValueMenu
	                       : moduleId == kEqualizerId ? static_cast<HorizontalMenu*>(&eqMenu)
	                       : moduleId == kDelayId ? (sound_ ? &delayMenu : &globalDelayMenu) : moduleId == kStutterId ? &stutterMenu
	                       : moduleId == kModFxId ? (sound_ ? static_cast<HorizontalMenu*>(&modFXMenu) : static_cast<HorizontalMenu*>(&globalModFXMenu))
	                       : moduleId == kSaturationId ? &routingSaturationMenu
	                       : moduleId == kFiltersId ? &routingFiltersMenu
	                       : moduleId == kBitReductionId ? &routingReductionMenu
	                       : moduleId == kLevelPanId ? (sound_ ? &routingSoundLevelMenu : &routingGlobalLevelMenu)
	                       : moduleId == kCompressorId ? &audioCompMenu
	                       : moduleId == kReverbSendId || moduleId == kReverbBusId ? (sound_ ? &reverbMenu : &globalReverbMenu) : nullptr;
	if (!menu || soundEditor.navigationDepth >= 15) return false;
	if (menu->checkPermissionToBeginSession(soundEditor.currentModControllable, soundEditor.currentSourceIndex,
	                                        &soundEditor.currentMultiRange) != MenuPermission::YES) return false;
	parameterReturnMode_ = mode_ == Mode::ModuleActions ? Mode::ModuleActions : Mode::Grid;
	parameterParentDepth_ = soundEditor.navigationDepth;
	soundEditor.enterSubmenu(menu);
	if (parameter) menu->focusChild(parameter);
	parameterSelected_ = false;
	hasSelectedEndpoint_ = endpointLatched_ = false;
	state_.clearSelection();
	mode_ = Mode::ParameterDetail;
	refresh();
	return true;
}

ActionResult FxRoutingEditor::padAction(int32_t x, int32_t y, int32_t velocity) {
	if (!targetStillValid()) { closeInvalidTarget(); return ActionResult::DEALT_WITH; }
	if (velocity) activeGainGesture_ = 0;
	if (x < 0 || y < 0 || y >= kDisplayHeight) return ActionResult::DEALT_WITH;
	// Layout uses rows counted from the top; hardware matrix y counts from the bottom.
	const uint8_t row = kDisplayHeight - 1 - y;
	if (x >= kDisplayWidth) {
		if (x == kDisplayWidth + 1 && velocity && (mode_ == Mode::Grid || mode_ == Mode::Placing)
		    && !padSelection_.held() && !state_.gestureActive()) {
			return verticalEncoderAction(row - (page_ % kDisplayHeight), sdRoutineLock);
		}
		return ActionResult::DEALT_WITH;
	}
	if (!velocity) padSelection_.release(page_, x, row);
	if (velocity && sdRoutineLock) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
	if (mode_ == Mode::Placing) {
		if (velocity) {
			auto result = addingModule_ ? state_.addModule(movingModule_, x, row, page_) : state_.moveModule(movingModule_, x, row, page_);
			if (result != State::Result::Rejected) mode_ = Mode::Grid;
			apply(result);
		}
		return ActionResult::DEALT_WITH;
	}
	if (mode_ != Mode::Grid) return ActionResult::DEALT_WITH;
	if (velocity) {
		Endpoint point{};
		const bool endpoint = state_.endpointAt(x, row, point, page_);
		const char* label = nullptr;
		uint16_t parameterModule = 0;
		auto* parameter = endpoint ? nullptr : parameterAt(x, row, label, &parameterModule);
		if (connectionPending() && endpoint) {
			const auto result = state_.connectPending(selectedEndpoint_, point, endpointLatched_);
			if (result != State::Result::Rejected) { endpointLatched_ = false; hasSelectedEndpoint_ = false; }
			padSelection_.clear(); parameterSelected_ = false;
			apply(result);
		}
		else if (connectionPending() && (parameter || endpointLatched_)) {
			showRoutingError(deluge::fx_routing::Error::InvalidPort);
		}
		else if (!state_.gestureActive() && !endpoint) {
			if (parameter) {
				const auto press = padSelection_.press(page_, x, row, parameterModule);
				if (press == deluge::gui::fx_routing::PadSelection::Press::Held) return ActionResult::DEALT_WITH;
				if (press == deluge::gui::fx_routing::PadSelection::Press::Edit
				    && openModuleMenu(parameterModule, parameter)) return ActionResult::DEALT_WITH;
				endpointLatched_ = hasSelectedEndpoint_ = false;
				parameterLabel_ = label;
				actionModule_ = parameterModule;
				parameterSelected_ = true;
				state_.clearSelection();
				mode_ = Mode::Grid;
				refresh();
			}
			else {
				padSelection_.clear(); parameterSelected_ = false; endpointLatched_ = hasSelectedEndpoint_ = false;
				state_.clearSelection();
				replacingModule_ = false;
				if (availableCategoryCount()) {
					addColumn_ = x; addRow_ = row; addPage_ = page_;
					mode_ = Mode::BrowseCategories; choice_ = 0;
				}
				else display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_ALREADY_PLACED));
				refresh();
			}
		}
		else {
			mode_ = Mode::Grid;
			const bool latch = endpoint && !state_.gestureActive() && Buttons::isShiftButtonPressed();
			if (endpoint && !state_.gestureActive() && !latch) {
				const auto press = padSelection_.press(page_, x, row, point.module);
				if (press == deluge::gui::fx_routing::PadSelection::Press::Held) return ActionResult::DEALT_WITH;
				if (press == deluge::gui::fx_routing::PadSelection::Press::Edit
				    && openModuleMenu(point.module, isControlInput(point.port) ? parameterAt(x, row, label, nullptr) : nullptr))
					return ActionResult::DEALT_WITH;
			}
			parameterSelected_ = false;
			const auto result = state_.press(x, row, page_);
			if (result == State::Result::EndpointSelected) {
				actionModule_ = point.module;
				selectedEndpoint_ = point; selectedEndpointPage_ = page_; hasSelectedEndpoint_ = true;
				endpointLatched_ = latch;
				if (latch) {
					latchDim_ = false;
					uiTimerManager.setTimer(TimerName::UI_SPECIFIC, 300);
					state_.cancelGesture();
					padSelection_.clear();
				}
				connectionCount_ = 0; choice_ = 0;
				for (int i = 0; i < state_.draft().cableCount; ++i) {
					const auto& cable = state_.draft().cables[i];
					if (cable.from == point || cable.to == point) connectionIndices_[connectionCount_++] = i;
				}
			}
			else if (result != State::Result::None) { hasSelectedEndpoint_ = false; padSelection_.clear(); }
			apply(result);
		}
	}
	else { state_.release(x, row, page_); refresh(); }
	return ActionResult::DEALT_WITH;
}

ActionResult FxRoutingEditor::buttonAction(deluge::hid::Button button, bool on, bool inCardRoutine) {
	using namespace deluge::hid::button;
	if (!targetStillValid()) {
		if (on && !inCardRoutine) closeInvalidTarget();
		return inCardRoutine ? ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE : ActionResult::DEALT_WITH;
	}
	if (mode_ == Mode::ParameterDetail && button != BACK && button != SELECT_ENC && soundEditor.getCurrentMenuItem()) {
		const auto result = soundEditor.getCurrentMenuItem()->buttonAction(button, on, inCardRoutine);
		refresh();
		return result;
	}
	if (mode_ == Mode::ModuleActions && (button == SYNTH || button == KIT || button == MIDI || button == CV)) {
		if (inCardRoutine) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
		if (!on) return ActionResult::DEALT_WITH;
		const int selected = button == SYNTH ? 0 : button == KIT ? 1 : button == MIDI ? 2 : 3;
		if (choice_ != selected) { choice_ = selected; refresh(); return ActionResult::DEALT_WITH; }
		button = SELECT_ENC; // Like a horizontal menu, pressing the selected slot enters it.
	}
	if (button == SAVE && (mode_ == Mode::Grid || mode_ == Mode::CableActions)) {
		// SAVE/DELETE acts only on an explicitly paired cable, never a browsed peer.
		if (on && state_.selectedCable() >= 0) {
			if (inCardRoutine) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
			activeGainGesture_ = 0;
			mode_ = Mode::Grid;
			disconnectSelected();
		}
		return ActionResult::DEALT_WITH;
	}
	if (button != BACK && button != SELECT_ENC) return ActionResult::NOT_DEALT_WITH;
	if (mode_ == Mode::ParameterDetail && button == SELECT_ENC) {
		if (inCardRoutine) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
		if (!on) {
			MenuItem* next = soundEditor.getCurrentMenuItem()->selectButtonPress();
			if (!next) {
				soundEditor.goUpOneLevel();
				if (soundEditor.navigationDepth == parameterParentDepth_) mode_ = parameterReturnMode_;
			}
			else if (next != NO_NAVIGATION) {
				if (next->shouldEnterSubmenu()) {
					if (soundEditor.navigationDepth < 15
					    && next->checkPermissionToBeginSession(soundEditor.currentModControllable,
					                                            soundEditor.currentSourceIndex,
					                                            &soundEditor.currentMultiRange) == MenuPermission::YES)
						soundEditor.enterSubmenu(next);
				}
				else next->selectButtonPress();
			}
			refresh();
		}
		return ActionResult::DEALT_WITH;
	}
	if (!on) return ActionResult::DEALT_WITH;
	activeGainGesture_ = 0;
	if (inCardRoutine) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
	if (!targetStillValid()) { closeInvalidTarget(); return ActionResult::DEALT_WITH; }
	if (button == SELECT_ENC && connectionPending()) return ActionResult::DEALT_WITH;
	if (button == BACK) {
		const bool clearPad = mode_ == Mode::Grid && (parameterSelected_ || hasSelectedEndpoint_);
		padSelection_.clear(); parameterSelected_ = false;
		if (connectionPending()) { endpointLatched_ = hasSelectedEndpoint_ = false; refresh(); return ActionResult::DEALT_WITH; }
		const bool cancelledGesture = state_.gestureActive();
		state_.cancelGesture();
		if (cancelledGesture) { refresh(); return ActionResult::DEALT_WITH; }
		if (mode_ == Mode::ParameterDetail) {
			soundEditor.goUpOneLevel();
			if (soundEditor.navigationDepth == parameterParentDepth_) mode_ = parameterReturnMode_;
		}
		else if (mode_ == Mode::ColorChoice && colorFromModuleActions_) {
			mode_ = Mode::ModuleActions;
			choice_ = 3;
		}
		else if (mode_ == Mode::BrowseModules) {
			mode_ = Mode::BrowseCategories;
			choice_ = 0;
			for (int i = 0; i < availableCategoryCount(); ++i) {
				if (availableCategory(i) == category_) { choice_ = i; break; }
			}
		}
		else if (mode_ != Mode::Grid) mode_ = Mode::Grid;
		else if (state_.selectedCable() >= 0 || clearPad) { state_.clearSelection(); hasSelectedEndpoint_ = false; }
		else close();
	}
	else if (mode_ == Mode::CableActions) {
		mode_ = Mode::Grid;
		if (choice_ == 0) disconnectSelected();
		else if (choice_ == 1) apply(state_.toggleMute());
		else if (choice_ == 2) apply(state_.insertSelected(kEqualizerId));
		else if (choice_ == 3) apply(state_.insertSelected(kDelayId));
		else if (choice_ == 4) apply(state_.bypassSelected());
	}
	else if (mode_ == Mode::ConfirmRemove) {
		mode_ = Mode::Grid;
		if (choice_ == 1) apply(state_.removeModule(movingModule_));
	}
	else if (mode_ == Mode::Connections) {
		if (choice_ < connectionCount_) state_.selectCable(connectionIndices_[choice_]);
		mode_ = Mode::Grid;
	}
	else if (mode_ == Mode::BrowseCategories) { category_ = availableCategory(choice_); mode_ = Mode::BrowseModules; choice_ = 0; }
	else if (mode_ == Mode::BrowseModules) {
		const auto selected = availableModule(choice_);
		State::Result result;
		if (selected >= kValueTemplate) {
			const auto identity = reserveControlIdentity();
			result = replacingModule_ ? state_.replaceControlLfo(actionModule_, identity, selected == kValueTemplate)
			                          : state_.addControlLfo(nextLfoId(), identity, addColumn_, addRow_, addPage_, selected == kValueTemplate);
		}
		else result = replacingModule_ ? state_.replaceModule(actionModule_, selected)
		                              : state_.addModule(selected, addColumn_, addRow_, addPage_);
		if (result != State::Result::Rejected) { mode_ = Mode::Grid; replacingModule_ = false; }
		apply(result);
	}
	else if (mode_ == Mode::ModuleActions) {
		if (choice_ == 0) { openModuleMenu(actionModule_, nullptr); }
		else if (choice_ == 1) {
			const auto* module = state_.findModule(actionModule_);
			if (module) {
				addColumn_ = module->column; addRow_ = module->row; addPage_ = module->page;
				replacingModule_ = true; mode_ = Mode::BrowseCategories; choice_ = 0;
			}
			else mode_ = Mode::Grid;
		}
		else if (choice_ == 2) { movingModule_ = actionModule_; mode_ = Mode::ConfirmRemove; choice_ = 0; }
		else { const auto* module = state_.findModule(actionModule_); colorFromModuleActions_ = true; mode_ = Mode::ColorChoice; choice_ = module ? module->color : 0; }
	}
	else if (mode_ == Mode::ColorChoice) { mode_ = Mode::Grid; apply(state_.setModuleColor(actionModule_, choice_)); }
	else if (mode_ == Mode::RootActions) {
		presetDomain = sound_ ? Domain::Sound : Domain::Audio;
		const auto action = rootLabels[choice_];
		if (action == Text::STRING_FOR_NL_FX_LOAD) { mode_ = Mode::Grid; openRoutingPresetLoad(presetDomain, validateValue, validateSnapshot, acceptPreset); }
		else if (action == Text::STRING_FOR_NL_FX_SAVE_AS) {
			mode_ = Mode::Grid;
			saveSnapshot(state_.lastValidPatch());
		}
		else if (action == Text::STRING_FOR_NL_FX_MOVE_EQ || action == Text::STRING_FOR_NL_FX_MOVE_DELAY
		         || action == Text::STRING_FOR_NL_FX_ADD_EQ || action == Text::STRING_FOR_NL_FX_ADD_DELAY) {
			movingModule_ = (action == Text::STRING_FOR_NL_FX_MOVE_EQ || action == Text::STRING_FOR_NL_FX_ADD_EQ) ? kEqualizerId : kDelayId;
			addingModule_ = action == Text::STRING_FOR_NL_FX_ADD_EQ || action == Text::STRING_FOR_NL_FX_ADD_DELAY;
			if (addingModule_ == state_.hasModule(movingModule_)) {
				mode_ = Mode::Grid;
				display->displayPopup(addingModule_ ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_ALREADY_PLACED) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_NOT_PLACED));
			}
			else mode_ = Mode::Placing;
		}
		else if (action == Text::STRING_FOR_NL_FX_REMOVE_EQ || action == Text::STRING_FOR_NL_FX_REMOVE_DELAY) {
			movingModule_ = action == Text::STRING_FOR_NL_FX_REMOVE_EQ ? kEqualizerId : kDelayId;
			if (state_.hasModule(movingModule_)) { mode_ = Mode::ConfirmRemove; choice_ = 0; }
			else { mode_ = Mode::Grid; display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_NOT_PLACED)); }
		}
		else if (action == Text::STRING_FOR_NL_FX_UNDO || action == Text::STRING_FOR_NL_FX_REDO) {
			const bool redo = action == Text::STRING_FOR_NL_FX_REDO;
			mode_ = Mode::Grid;
			if (canRevert()) {
				if (redo) actionLogger.redo();
				else actionLogger.undo();
			}
		}
		else mode_ = Mode::Grid;
	}
	else if (mode_ == Mode::Grid && state_.gestureActive() && state_.selectedCable() < 0) {
		connectionOrigin_ = state_.heldEndpoint();
		connectionCount_ = 0;
		for (int i = 0; i < state_.draft().cableCount; ++i) {
			const auto& cable = state_.draft().cables[i];
			if (cable.from == connectionOrigin_ || cable.to == connectionOrigin_) connectionIndices_[connectionCount_++] = i;
		}
		state_.cancelGesture();
		if (connectionCount_) { mode_ = Mode::Connections; choice_ = 0; }
		else display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_NO_CONNECTIONS));
	}
	else if (mode_ == Mode::Grid && state_.selectedCable() >= 0) { mode_ = Mode::CableActions; choice_ = 0; }
	else if (mode_ == Mode::Grid && (hasSelectedEndpoint_ || parameterSelected_)
	         && (isProcessorId(actionModule_) || actionModule_ >= 256)) { mode_ = Mode::ModuleActions; choice_ = 0; }
	else if (mode_ == Mode::Grid && hasSelectedEndpoint_ && (actionModule_ == kInputId || actionModule_ == kOutputId)) {
		const auto* module = state_.findModule(actionModule_); colorFromModuleActions_ = false; mode_ = Mode::ColorChoice; choice_ = module ? module->color : 0;
	}
	else if (mode_ == Mode::Grid) { mode_ = Mode::RootActions; choice_ = 0; }
	refresh();
	return ActionResult::DEALT_WITH;
}

void FxRoutingEditor::selectEncoderAction(int8_t offset) {
	if (!targetStillValid()) { closeInvalidTarget(); return; }
	if (!offset) return;
	if (mode_ == Mode::ParameterDetail) {
		soundEditor.selectEncoderAction(offset);
		refresh();
	}
	else if (mode_ == Mode::CableActions || mode_ == Mode::RootActions || mode_ == Mode::ConfirmRemove
	         || mode_ == Mode::BrowseCategories || mode_ == Mode::BrowseModules || mode_ == Mode::ModuleActions || mode_ == Mode::ColorChoice
	         || mode_ == Mode::Connections) {
		const int last = mode_ == Mode::ConfirmRemove ? 1 : mode_ == Mode::RootActions ? int(std::size(rootLabels)) - 1
		                 : mode_ == Mode::BrowseCategories ? availableCategoryCount() - 1 : mode_ == Mode::BrowseModules ? availableModuleCount() - 1
		                 : mode_ == Mode::ModuleActions ? 3 : mode_ == Mode::ColorChoice ? 8
		                 : mode_ == Mode::Connections ? connectionCount_ - 1
		                 : state_.selectedCable() >= 0
		                       && state_.draft().cables[state_.selectedCable()].from.port == Port::ControlOutput ? 1 : 5;
		choice_ = std::clamp(choice_ + static_cast<int>(offset), 0, last);
		refresh();
	}
	else if (mode_ == Mode::Grid && hasSelectedEndpoint_ && state_.selectedCable() < 0 && !state_.gestureActive()) {
		choice_ = std::clamp(choice_ + static_cast<int>(offset), 0, std::max(0, static_cast<int>(connectionCount_) - 1));
		refresh();
	}
	else apply(state_.adjustGain(offset), true);
}

void FxRoutingEditor::moveHeldModule(int32_t dx, int32_t dy) {
	for (const auto& module : state_.draft().modules) {
		if (module.id != padSelection_.heldModule()) continue;
		const int column = static_cast<int>(module.column) + dx;
		const int row = static_cast<int>(module.row) + dy;
		if (column >= 0 && column < 16 && row >= 0 && row < 8
		    && apply(state_.moveModule(module.id, column, row, page_))) {
			padSelection_.moved(dx, dy);
		}
		break;
	}
}

ActionResult FxRoutingEditor::horizontalEncoderAction(int32_t offset) {
	if (!targetStillValid()) { closeInvalidTarget(); return ActionResult::DEALT_WITH; }
	if (mode_ == Mode::ParameterDetail) return soundEditor.horizontalEncoderAction(offset);
	if (mode_ != Mode::Grid || !padSelection_.held() || !offset) return ActionResult::DEALT_WITH;
	if (sdRoutineLock) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
	moveHeldModule(offset, 0);
	return ActionResult::DEALT_WITH;
}

ActionResult FxRoutingEditor::verticalEncoderAction(int32_t offset, bool inCardRoutine) {
	if (!targetStillValid()) { closeInvalidTarget(); return ActionResult::DEALT_WITH; }
	if (mode_ == Mode::ParameterDetail) return soundEditor.verticalEncoderAction(offset, inCardRoutine);
	if (!offset || (mode_ != Mode::Grid && mode_ != Mode::Placing)) return ActionResult::DEALT_WITH;
	if (mode_ == Mode::Grid && padSelection_.held()) {
		if (inCardRoutine) return ActionResult::REMIND_ME_OUTSIDE_CARD_ROUTINE;
		moveHeldModule(0, -offset);
		return ActionResult::DEALT_WITH;
	}
	// A paired connection consumes both physical releases before page navigation resumes.
	if (state_.gestureActive()) return ActionResult::DEALT_WITH;
	padSelection_.clear(); parameterSelected_ = false;
	page_ = std::clamp(static_cast<int>(page_) + static_cast<int>(offset), 0, 255);
	refresh();
	return ActionResult::DEALT_WITH;
}

void FxRoutingEditor::modEncoderAction(int32_t which, int32_t offset) {
	if (!targetStillValid()) { closeInvalidTarget(); return; }
	UI::modEncoderAction(which, offset);
}

void FxRoutingEditor::modButtonAction(uint8_t which, bool on) {
	if (!targetStillValid()) { closeInvalidTarget(); return; }
	UI::modButtonAction(which, on);
}

void FxRoutingEditor::modEncoderButtonAction(uint8_t which, bool on) {
	if (!targetStillValid()) { closeInvalidTarget(); return; }
	UI::modEncoderButtonAction(which, on);
}

bool FxRoutingEditor::renderMainPads(uint32_t rows, RGB image[][kDisplayWidth + kSideBarWidth],
                                     uint8_t occupancy[][kDisplayWidth + kSideBarWidth], bool) {
	if (!image) return true;
	for (int y = 0; y < kDisplayHeight; ++y) {
		if (!(rows & (1u << y))) continue;
		for (int x = 0; x < kDisplayWidth; ++x) {
			Endpoint point{};
			const auto row = kDisplayHeight - 1 - y;
			const auto* colorModule = mode_ == Mode::ColorChoice ? state_.findModule(actionModule_) : nullptr;
			if (colorModule && colorModule->page == page_ && colorModule->row == row && x >= colorModule->column
			    && x < colorModule->column + moduleWidth(colorModule->type)) {
				image[y][x] = moduleColor(colorModule->type, choice_, true);
				if (occupancy) occupancy[y][x] = 64;
				continue;
			}
			if ((mode_ == Mode::BrowseCategories || mode_ == Mode::BrowseModules) && page_ == addPage_
			    && row == addRow_) {
				const uint16_t preview = mode_ == Mode::BrowseModules ? availableModule(choice_) : 0;
				const auto previewType = preview == kValueTemplate ? ModuleType::Value : preview == kLfoTemplate ? ModuleType::Lfo : processorType(preview);
				const bool inPreview = preview && x >= addColumn_ && x < addColumn_ + moduleWidth(previewType);
				if (inPreview || x == addColumn_) {
					const bool fits = !preview || (preview >= kValueTemplate
					    ? replacingModule_ || state_.canAddControlLfo(nextLfoId(), addColumn_, addRow_, addPage_)
					    : replacingModule_ ? state_.canReplaceModule(actionModule_, preview)
					                       : state_.canAddModule(preview, addColumn_, addRow_, addPage_));
					image[y][x] = !fits ? RGB{255, 0, 0} : x == addColumn_ ? RGB{255, 255, 255}
					              : moduleColor(previewType, 0, true);
					if (occupancy) occupancy[y][x] = 64;
					continue;
				}
			}
			bool endpoint = state_.endpointAt(x, row, point, page_);
			const char* label = nullptr;
			uint16_t parameterModule = 0;
			bool parameter = parameterAt(x, row, label, &parameterModule) != nullptr;
			if (endpoint) {
				const auto* module = state_.findModule(point.module);
				RGB colour = module ? moduleColor(module->type, module->color, false) : RGB{};
				if (state_.gestureActive() && state_.selectedCable() < 0) {
					const auto held = state_.heldEndpoint();
					if (point == held || state_.isPeerOfHeld(point))
						colour = module ? moduleColor(module->type, module->color, true) : RGB{};
					else if (inputPort(point.port) == inputPort(held.port) || point.module == held.module
					         || controlPort(point.port) != controlPort(held.port))
						colour = RGB{2, 2, 2};
				}
				else if (state_.selectedCable() >= 0) {
					const auto& cable = state_.draft().cables[state_.selectedCable()];
					if (point == cable.from || point == cable.to)
						colour = module ? moduleColor(module->type, module->color, true) : RGB{};
				}
				else if (hasSelectedEndpoint_ && (point == selectedEndpoint_ || state_.isPeer(selectedEndpoint_, point))) {
					colour = module ? moduleColor(module->type, module->color, true) : RGB{};
				}
				image[y][x] = endpointLatched_ && latchDim_ && point == selectedEndpoint_ ? RGB{} : colour;
			}
			else {
				const auto* module = parameter ? state_.findModule(parameterModule) : nullptr;
				image[y][x] = module ? moduleColor(module->type, module->color, padSelection_.selected(page_, x, row)) : RGB{};
			}
			if (occupancy) occupancy[y][x] = (endpoint || parameter) ? 64 : 0;
		}
	}
	return true;
}

bool FxRoutingEditor::renderSidebar(uint32_t rows, RGB image[][kDisplayWidth + kSideBarWidth],
                                    uint8_t occupancy[][kDisplayWidth + kSideBarWidth]) {
	const bool valid = targetStillValid();
	if (image) {
		for (int y = 0; y < kDisplayHeight; ++y) {
			if (!(rows & (1u << y))) continue;
			for (int x = kDisplayWidth; x < kDisplayWidth + kSideBarWidth; ++x) {
				const int page = (page_ / 8) * 8 + (kDisplayHeight - 1 - y);
				bool contains = false;
				if (valid && x == kDisplayWidth + 1) {
					for (int i = 0; i < state_.draft().moduleCount; ++i) contains |= state_.draft().modules[i].page == page;
				}
				const bool selected = valid && x == kDisplayWidth + 1 && page == page_;
				image[y][x] = (selected || contains) ? routingPadColor({106, 234, 255}, selected) : RGB{};
				if (occupancy) occupancy[y][x] = (selected || contains) ? 64 : 0;
			}
		}
	}
	return true;
}

void FxRoutingEditor::renderOLED(deluge::hid::display::oled_canvas::Canvas& canvas) {
	if (!targetStillValid()) {
		canvas.drawString(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_TRACK_UNAVAILABLE), 0, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::ParameterDetail) { soundEditor.renderOLED(canvas); return; }
	if (mode_ == Mode::ModuleActions) {
		canvas.drawString(processorName(actionModule_),
		                  0, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
		constexpr int width = OLED_MAIN_WIDTH_PIXELS / 4;
		const char* labels[] = {"EDIT", "REPL", "DEL", "COLR"};
		for (int i = 0; i < 4; ++i)
			canvas.drawStringCentered(labels[i], i * width, 21, kTextSpacingX, kTextSpacingY, width - 1);
		if (FlashStorage::accessibilityMenuHighlighting == MenuHighlighting::FULL_INVERSION)
			canvas.invertAreaRounded(choice_ * width + 1, width - 3, 14, 37);
		else canvas.drawHorizontalLine(39, choice_ * width, (choice_ + 1) * width - 2);
		return;
	}
	if (mode_ == Mode::ColorChoice) {
		canvas.drawString("COLOR", 0, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
		canvas.drawStringCentered(colorName(choice_), 0, 22, kTextSpacingX, kTextSpacingY, OLED_MAIN_WIDTH_PIXELS);
		return;
	}
	const bool inspectPad = mode_ == Mode::Grid && hasSelectedEndpoint_ && !state_.gestureActive()
	                        && !connectionPending() && state_.selectedCable() < 0;
	const int index = browsedCable();
	const bool browse = index >= 0;
	if (browse || (mode_ == Mode::Grid && state_.selectedCable() >= 0 && !connectionPending())) {
		const auto& cable = state_.draft().cables[browse ? index : state_.selectedCable()];
		constexpr int sideWidth = 54, rightStart = OLED_MAIN_WIDTH_PIXELS - sideWidth;
		const int top = browse ? 17 : 5;
		canvas.drawStringCentered(endpointModuleName(cable.from), 0, top, kTextSpacingX, kTextSpacingY, sideWidth);
		canvas.drawStringCentered(endpointPortName(cable.from), 0, top + 9, kTextSpacingX, kTextSpacingY, sideWidth);
		canvas.drawStringCentered(endpointModuleName(cable.to), rightStart, top, kTextSpacingX, kTextSpacingY, sideWidth);
		canvas.drawStringCentered(endpointPortName(cable.to), rightStart, top + 9, kTextSpacingX, kTextSpacingY, sideWidth);
		canvas.drawString(">", 61, top, kTextSpacingX, kTextSpacingY);
		canvas.drawHorizontalLine(browse ? 13 : 24, 0, OLED_MAIN_WIDTH_PIXELS - 1);
		char value[24];
		const bool control = cable.from.port == Port::ControlOutput;
		if (cable.muted) snprintf(value, sizeof(value), "%s", deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_MUTED));
		else if (control) deluge::gui::fx_routing::formatControlDepth(value, sizeof(value), cable.gainMilliDb);
		else deluge::gui::fx_routing::formatConnectionGain(value, sizeof(value), cable.gainMilliDb);
		if (browse) {
			char counter[16];
			snprintf(counter, sizeof(counter), "C[%u/%u]", unsigned(choice_ + 1), unsigned(connectionCount_));
			canvas.drawString(counter, OLED_MAIN_WIDTH_PIXELS - int(std::strlen(counter)) * kTextSpacingX, OLED_MAIN_TOPMOST_PIXEL,
			                  kTextSpacingX, kTextSpacingY);
			canvas.drawString(value, 0, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
			return;
		}
		canvas.drawStringCentered(value, 0, 26, kTextSpacingX, kTextSpacingY, OLED_MAIN_WIDTH_PIXELS);
		constexpr int first = 6, last = OLED_MAIN_WIDTH_PIXELS - 7, lineY = 43;
		canvas.drawHorizontalLine(lineY, first, last);
		for (int tick = 0; tick <= 6; ++tick) {
			const int x = first + tick * (last - first) / 6;
			canvas.drawVerticalLine(x, lineY - 1, lineY + 1);
		}
		const auto position = control ? deluge::gui::fx_routing::controlDepthPosition
		                              : deluge::gui::fx_routing::connectionGainPosition;
		const int marker = position(cable.gainMilliDb, first, last);
		canvas.drawVerticalLine(position(0, first, last), lineY - 3, lineY + 2);
		for (int x = std::max(first, marker - 2); x <= std::min(last, marker + 2); ++x)
			canvas.drawVerticalLine(x, lineY - 2, lineY + 2);
		return;
	}
	canvas.drawString(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_TRACK), 0, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
	if (inspectPad || (mode_ == Mode::Grid && parameterSelected_))
		canvas.drawString("C[0]", 96, OLED_MAIN_TOPMOST_PIXEL, kTextSpacingX, kTextSpacingY);
	if (connectionPending()) {
		canvas.drawString(endpointName(selectedEndpoint_), 0, 18, kTextSpacingX, kTextSpacingY);
		canvas.drawString(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CONNECTED_TO), 0, 32, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::Grid && parameterSelected_ && parameterLabel_) {
		const auto name = processorName(padSelection_.heldModule());
		canvas.drawString(name, 0, 18, kTextSpacingX, kTextSpacingY);
		canvas.drawString(parameterLabel_, 0, 32, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (inspectPad) {
		canvas.drawString(endpointName(selectedEndpoint_), 0, 18, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::CableActions) {
		canvas.drawString(choice_ == 0 ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_DISCONNECT) : choice_ == 1 ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_MUTE_TOGGLE)
		                                : choice_ == 2 ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INSERT_EQ) : choice_ == 3 ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_INSERT_DELAY)
		                                : choice_ == 4 ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_BYPASS) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CANCEL),
		                  0, 20, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::RootActions) {
		canvas.drawString(rootActionLabel(choice_), 0, 20, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::Placing) {
		canvas.drawString(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CHOOSE_PAD), 0, 20, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::BrowseCategories) {
		canvas.drawString(categoryName(availableCategory(choice_)), 0, 20, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::BrowseModules) {
		canvas.drawString(processorName(availableModule(choice_)),
		    0, 20, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (mode_ == Mode::ConfirmRemove) {
		char label[32];
		int cables = 0;
		for (int i = 0; i < state_.draft().cableCount; ++i)
			cables += state_.draft().cables[i].from.module == movingModule_ || state_.draft().cables[i].to.module == movingModule_;
		snprintf(label, sizeof(label), "%s: %d", processorName(movingModule_), cables);
		canvas.drawString(label, 0, 18, kTextSpacingX, kTextSpacingY);
		canvas.drawString(choice_ ? deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_REMOVE) : deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_CANCEL), 0, 32, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (state_.gestureActive()) {
		const auto endpoint = state_.heldEndpoint();
		canvas.drawString(endpointName(endpoint), 0, 18, kTextSpacingX, kTextSpacingY);
		canvas.drawString(deluge::l10n::get(inputPort(endpoint.port) ? deluge::l10n::String::STRING_FOR_INPUT
		                  : deluge::l10n::String::STRING_FOR_OUTPUT), 0, 32, kTextSpacingX, kTextSpacingY);
		return;
	}
	if (state_.selectedCable() >= 0) {
		const auto& cable = state_.draft().cables[state_.selectedCable()];
		char label[48];
		snprintf(label, sizeof(label), "%s > %s", endpointName(cable.from), endpointName(cable.to));
		canvas.drawString(label, 0, 18, kTextSpacingX, kTextSpacingY);
		if (cable.muted) snprintf(label, sizeof(label), "%s", deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_MUTED));
		else if (cable.from.port == Port::ControlOutput)
			deluge::gui::fx_routing::formatControlDepth(label, sizeof(label), cable.gainMilliDb);
		else deluge::gui::fx_routing::formatConnectionGain(label, sizeof(label), cable.gainMilliDb);
		canvas.drawString(label, 0, 32, kTextSpacingX, kTextSpacingY);
	}
	else canvas.drawString(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_HOLD_PORTS), 0, 18, kTextSpacingX, kTextSpacingY);
}
