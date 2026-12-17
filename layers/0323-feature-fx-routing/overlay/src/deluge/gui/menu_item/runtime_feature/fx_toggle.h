// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
class Output;
namespace deluge::gui::menu_item::runtime_feature {
bool setTrackFXRoutingSafely(Output* output, bool graph);
// Prepare live Audio outputs and Sound routes before changing the global setting.
bool setNLFXRoutingSafely(bool enabled);
}
