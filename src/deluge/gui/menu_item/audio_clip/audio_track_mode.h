// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gui/menu_item/selection.h"
#include "model/clip/audio_clip.h"
#include "processing/audio_output.h"

namespace deluge::gui::menu_item::audio_clip {
class AudioTrackMode final : public Selection {
public:
	using Selection::Selection;

	void readCurrentValue() override {
		setValue(static_cast<int32_t>(static_cast<AudioOutput*>(getCurrentAudioClip()->output)->mode));
	}

	void writeCurrentValue() override {
		auto* output = static_cast<AudioOutput*>(getCurrentAudioClip()->output);
		int32_t offset = getValue() - static_cast<int32_t>(output->mode);
		if (offset != 0) output->scrollAudioOutputMode(offset);
	}

	deluge::vector<std::string_view> getOptions(OptType type = OptType::FULL) override {
		if (type == OptType::SHORT) return {"PLAY", "SAMP", "LOOP"};
		return {aoModeToString(AudioOutputMode::player), aoModeToString(AudioOutputMode::sampler),
		        aoModeToString(AudioOutputMode::looper)};
	}
};
} // namespace deluge::gui::menu_item::audio_clip
