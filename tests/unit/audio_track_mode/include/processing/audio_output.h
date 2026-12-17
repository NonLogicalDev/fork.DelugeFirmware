// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
enum class AudioOutputMode : unsigned char { player, sampler, looper };
inline const char* aoModeToString(AudioOutputMode mode) {
	const char* names[] = {"Player", "Sampler", "Looper/FX"};
	return names[static_cast<int>(mode)];
}
struct AudioOutput {
	AudioOutputMode mode{AudioOutputMode::player};
	int calls{};
	int lastOffset{};
	void scrollAudioOutputMode(int offset) {
		++calls;
		lastOffset = offset;
		mode = static_cast<AudioOutputMode>((static_cast<int>(mode) + offset) % 3);
	}
};
