/* Copyright © 2026 Synthstrom Audible Limited
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "definitions_cxx.hpp"
#include <cstdint>

namespace deluge::gui::slicer_playhead {
enum class Source : uint8_t { BROWSER_PREVIEW, SELECTED_SOUND };
// Some callers deliberately transfer the preview sample to the selected Sound.
constexpr Source getSource(bool isRegionMode, bool useSelectedSound = false) {
	return isRegionMode && !useSelectedSound ? Source::BROWSER_PREVIEW : Source::SELECTED_SOUND;
}
constexpr bool isWaveformRow(bool isRegionMode, int32_t row) {
	return isRegionMode || row >= kDisplayHeight / 2;
}
}
