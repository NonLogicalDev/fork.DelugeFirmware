// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "storage/fx_routing_preset_codec.h"

namespace deluge::fx_routing {
// The validator is mandatory: accepting unknown fields would produce a preset
// that appears to load while silently omitting the requested sound settings.
using ValidatePresetValue = bool (*)(const Patch&, const PresetValue&);
using ValidateCompletePreset = bool (*)(const GraphPreset&);
// A rejected apply reports its own specific reason; the browser stays open.
using AcceptPreset = bool (*)(const GraphPreset&);
bool openRoutingPresetSave(const GraphPreset& snapshot, ValidateCompletePreset validate);
bool openRoutingPresetLoad(RoutingState::Domain domain, ValidatePresetValue validateValue,
                         ValidateCompletePreset validateComplete, AcceptPreset accept);
}
