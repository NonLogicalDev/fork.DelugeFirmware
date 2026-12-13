#pragma once
#include "model/song/project_compatibility.h"

namespace deluge::project_compatibility {
[[nodiscard]] constexpr LocalSaveSchema requiredSchemaForExternalStep(bool active) {
	return active ? LocalSaveSchema::EXTERNAL_STEP : LocalSaveSchema::NONE;
}
}
