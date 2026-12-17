// SPDX-License-Identifier: GPL-3.0-or-later
#include "gui/menu_item/audio_clip/audio_track_mode.h"
#include <cassert>
#include <string_view>

AudioClip* testAudioClip;

int main() {
	AudioOutput output;
	AudioClip clip{&output};
	testAudioClip = &clip;
	deluge::gui::menu_item::audio_clip::AudioTrackMode item;
	for (int start = 0; start < 3; ++start) {
		for (int end = 0; end < 3; ++end) {
			output.mode = static_cast<AudioOutputMode>(start);
			output.calls = 0;
			item.readCurrentValue();
			assert(item.getValue() == start);
			item.setValue(end);
			item.writeCurrentValue();
			assert(static_cast<int>(output.mode) == end);
			assert(output.calls == (start != end));
			if (start != end) assert(output.lastOffset == end - start);
		}
	}
	using OptType = deluge::gui::menu_item::Selection::OptType;
	const auto full = item.getOptions(OptType::FULL);
	const auto shortNames = item.getOptions(OptType::SHORT);
	assert(full == std::vector<std::string_view>({"Player", "Sampler", "Looper/FX"}));
	assert(shortNames == std::vector<std::string_view>({"PLAY", "SAMP", "LOOP"}));
}
