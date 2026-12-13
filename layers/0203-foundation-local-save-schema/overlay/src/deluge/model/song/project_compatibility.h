/*
 * Copyright © 2026 Synthstrom Audible Limited
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <cstdint>
#include <string_view>

namespace deluge::project_compatibility {
inline constexpr std::string_view kLegacySongMinimumFirmware = "4.1.0-alpha";
inline constexpr std::string_view kExternalStepMinimumFirmware = "nl-save-schema-1";
inline constexpr std::string_view kChokeGroupsMinimumFirmware = "nl-save-schema-2";
enum class LocalSaveSchema : uint8_t { NONE = 0, EXTERNAL_STEP = 1, CHOKE_GROUPS = 2 };
[[nodiscard]] constexpr LocalSaveSchema maximumRequiredSchema(LocalSaveSchema a, LocalSaveSchema b) {
	return a < b ? b : a;
}
class LocalSaveSchemaRequirement {
public:
	void include(LocalSaveSchema schema) { required_ = maximumRequiredSchema(required_, schema); }
	[[nodiscard]] LocalSaveSchema value() const { return required_; }
private:
	LocalSaveSchema required_ = LocalSaveSchema::NONE;
};
[[nodiscard]] constexpr std::string_view earliestCompatibleFirmware(LocalSaveSchema required) {
	switch (required) {
	case LocalSaveSchema::NONE: return kLegacySongMinimumFirmware;
	case LocalSaveSchema::EXTERNAL_STEP: return kExternalStepMinimumFirmware;
	case LocalSaveSchema::CHOKE_GROUPS: return kChokeGroupsMinimumFirmware;
	}
	__builtin_unreachable();
}
template <typename Writer>
inline void writeCompatibilityMarker(Writer& writer, LocalSaveSchema required) {
	writer.writeEarliestCompatibleFirmwareVersion(earliestCompatibleFirmware(required).data());
}
}
