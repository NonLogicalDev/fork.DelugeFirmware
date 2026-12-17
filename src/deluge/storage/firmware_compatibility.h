/*
 * Copyright © 2026 Synthstrom Audible Limited
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or any later version.
 */
#pragma once

#include "definitions_cxx.hpp"
#include "util/firmware_version.h"
#include <charconv>
#include <cstdint>
#include <string_view>

namespace deluge::firmware_compatibility {
inline constexpr std::string_view kLocalCompatibilityNamespace = "nl-";
inline constexpr std::string_view kLocalSaveSchemaPrefix = "nl-save-schema-";
inline constexpr std::string_view kLocalSaveSchema1 = "nl-save-schema-1";
inline constexpr std::string_view kLocalSaveSchema2 = "nl-save-schema-2";
inline constexpr std::string_view kLocalSaveSchema3 = "nl-save-schema-3";
inline constexpr std::string_view kLocalSaveSchema4 = "nl-save-schema-4";
// Schema numbers are cumulative. Schema 2 is supported only when both features
// are present because it may represent a Song using both.
#if __has_include("storage/local_schema_sound_fx_routing.h") && __has_include("storage/local_schema_fx_routing.h") \
    && __has_include("storage/local_schema_choke.h") && __has_include("storage/local_schema_external_step.h")
inline constexpr uint32_t kSupportedLocalSaveSchema = 4;
#elif __has_include("storage/local_schema_fx_routing.h") && __has_include("storage/local_schema_choke.h") \
    && __has_include("storage/local_schema_external_step.h")
inline constexpr uint32_t kSupportedLocalSaveSchema = 3;
#elif __has_include("storage/local_schema_choke.h") && __has_include("storage/local_schema_external_step.h")
inline constexpr uint32_t kSupportedLocalSaveSchema = 2;
#elif __has_include("storage/local_schema_external_step.h")
inline constexpr uint32_t kSupportedLocalSaveSchema = 1;
#else
inline constexpr uint32_t kSupportedLocalSaveSchema = 0;
#endif

[[nodiscard]] inline Error evaluateEarliestCompatibleFirmware(std::string_view requirement,
                                                              FirmwareVersion currentFirmware,
                                                              bool ignoreIncorrectFirmware) {
	if (requirement.empty()) return Error::FILE_FIRMWARE_VERSION_TOO_NEW;
	bool local = requirement.starts_with(kLocalCompatibilityNamespace)
	             || kLocalCompatibilityNamespace.starts_with(requirement);
	if (local) {
		if (!requirement.starts_with(kLocalSaveSchemaPrefix)) return Error::FILE_FIRMWARE_VERSION_TOO_NEW;
		auto suffix = requirement.substr(kLocalSaveSchemaPrefix.size());
		if (suffix.empty() || (suffix.size() > 1 && suffix.front() == '0')) return Error::FILE_FIRMWARE_VERSION_TOO_NEW;
		uint32_t schema = 0;
		auto [end, result] = std::from_chars(suffix.data(), suffix.data() + suffix.size(), schema);
		if (result != std::errc{} || end != suffix.data() + suffix.size() || schema > kSupportedLocalSaveSchema)
			return Error::FILE_FIRMWARE_VERSION_TOO_NEW;
		return Error::NONE;
	}
	FirmwareVersion earliestFirmware = FirmwareVersion::parse(requirement);
	return earliestFirmware > currentFirmware && !ignoreIncorrectFirmware ? Error::FILE_FIRMWARE_VERSION_TOO_NEW
	                                                                      : Error::NONE;
}
}
