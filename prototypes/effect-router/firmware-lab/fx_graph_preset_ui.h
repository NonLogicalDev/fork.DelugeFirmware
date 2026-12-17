// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "fx_graph_preset.h"

namespace deluge::fx_routing {
// The validator is mandatory: accepting unknown fields would produce a preset
// that appears to load while silently omitting the requested sound settings.
using ValidatePresetValue = bool (*)(const Patch&, const PresetValue&);
using ValidateCompletePreset = bool (*)(const GraphPreset&);
using AcceptPreset = bool (*)(const GraphPreset&);
bool openGraphPresetSave(const GraphPreset& snapshot, ValidateCompletePreset validate);
bool openGraphPresetLoad(RoutingState::Domain domain, ValidatePresetValue validateValue,
                         ValidateCompletePreset validateComplete, AcceptPreset accept);
}
