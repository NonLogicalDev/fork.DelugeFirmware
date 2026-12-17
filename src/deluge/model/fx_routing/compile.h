// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "patch.h"

namespace deluge::fx_routing {
// On failure, out is unchanged. This routine is not called from audio rendering.
Error compile(const Patch& patch, Plan& out, uint8_t bufferLimit = kMaxBuffers);
// The caller owns a disposable work plan. Its contents are unspecified on failure.
Error compileInto(const Patch& patch, Plan& work, uint8_t bufferLimit = kMaxBuffers);
} // namespace deluge::fx_routing
