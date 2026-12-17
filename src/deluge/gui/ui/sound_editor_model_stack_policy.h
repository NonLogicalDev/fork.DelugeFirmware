// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// An Audio Clip has an Audio Output, not an Instrument. Its parameter context
// must be resolved before any Instrument or Kit access.
constexpr bool soundEditorUsesAudioClipModelStack(bool hasClip, bool isAudioClip) {
	return hasClip && isAudioClip;
}
