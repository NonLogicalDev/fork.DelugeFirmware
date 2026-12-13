#pragma once
#include "model/song/project_compatibility.h"

namespace deluge::project_compatibility {
[[nodiscard]] constexpr LocalSaveSchema requiredSchemaForChokeGroup(uint8_t group) {
	return group >= 2 && group <= 16 ? LocalSaveSchema::CHOKE_GROUPS : LocalSaveSchema::NONE;
}
}
