// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "storage/fx_routing_codec.h"
#include <array>
#include <charconv>
#include <cstring>

namespace deluge::fx_routing {

// A preset stores values, not time-based automation. Field identifiers must be
// interpreted and validated by the owning module; they are not ParamSet IDs.
constexpr size_t kMaxPresetValues = 96;
struct PresetValue {
	uint16_t module{};
	uint8_t field{};
	int32_t value{};
};
struct GraphPreset {
	Patch graph{};
	std::array<PresetValue, kMaxPresetValues> values{};
	uint8_t valueCount{};
};

inline void presetValueName(char (&name)[7], uint8_t index, char field) {
	name[0] = 'v';
	char* out = std::to_chars(name + 1, name + 4, index).ptr;
	*out++ = '_';
	*out++ = field;
	*out = '\0';
}

// The caller writes the outer fxRoutingPreset tag and firmware metadata.
inline bool writePresetBody(Serializer& writer, const GraphPreset& preset) {
	if (preset.graph.moduleCount > kMaxModules || preset.graph.cableCount > kMaxCables
	    || preset.valueCount > kMaxPresetValues) return false;
	writeRouting(writer, preset.graph);
	writer.writeOpeningTagBeginning("fxValues");
	auto writeInt = [&](const char* key, int32_t value) {
		char number[16];
		auto result = std::to_chars(number, number + sizeof(number) - 1, value);
		*result.ptr = '\0';
		writer.writeAttribute(key, number);
	};
	writeInt("version", 1);
	writeInt("count", preset.valueCount);
	for (uint8_t i = 0; i < preset.valueCount; ++i) {
		char key[7];
		presetValueName(key, i, 'm'); writeInt(key, preset.values[i].module);
		presetValueName(key, i, 'f'); writeInt(key, preset.values[i].field);
		presetValueName(key, i, 'v'); writeInt(key, preset.values[i].value);
	}
	writer.closeTag();
	return true;
}

// Parse into a temporary value: malformed input, unsupported domain, duplicate
// fields and unknown settings never alter the caller's active graph or values.
template <typename ValidateValue>
inline ::Error readPresetValues(Deserializer& reader, GraphPreset& candidate, ValidateValue validateValue) {
	std::array<uint8_t, kMaxPresetValues> seen{};
	int32_t version = -1, count = -1;
	uint8_t headerSeen = 0;
	reader.match('{');
	const char* field;
	while (*(field = reader.readNextTagOrAttributeName())) {
		char keyStorage[16];
		if (std::strlen(field) >= sizeof(keyStorage)) return ::Error::FILE_CORRUPTED;
		std::strcpy(keyStorage, field);
		std::string_view key(keyStorage);
		const char* raw = reader.readTagOrAttributeValue();
		if (!raw) return ::Error::FILE_CORRUPTED;
		int32_t value{};
		auto end = raw + std::strlen(raw);
		auto parsed = std::from_chars(raw, end, value);
		if (parsed.ec != std::errc{} || parsed.ptr != end) return ::Error::FILE_CORRUPTED;
		if (key == "version" || key == "count") {
			uint8_t bit = key == "version" ? 1 : 2;
			if (headerSeen & bit) return ::Error::FILE_CORRUPTED;
			headerSeen |= bit;
			if (bit == 1) version = value; else count = value;
		}
		else {
			if (key.size() < 4 || key[0] != 'v') return ::Error::FILE_CORRUPTED;
			auto sep = key.find('_');
			if (sep < 2 || sep != key.size() - 2) return ::Error::FILE_CORRUPTED;
			unsigned index{};
			auto result = std::from_chars(key.data() + 1, key.data() + sep, index);
			if (result.ec != std::errc{} || result.ptr != key.data() + sep || index >= kMaxPresetValues)
				return ::Error::FILE_CORRUPTED;
			char kind = key.back();
			const char* names = "mfv";
			const char* found = std::strchr(names, kind);
			if (!found || (seen[index] & (1u << (found - names)))) return ::Error::FILE_CORRUPTED;
			seen[index] |= 1u << (found - names);
			auto& entry = candidate.values[index];
			if ((kind == 'm' && (value < 1 || value > 65535)) || (kind == 'f' && (value < 0 || value > 127)))
				return ::Error::FILE_CORRUPTED;
			if (kind == 'm') entry.module = value;
			else if (kind == 'f') entry.field = value;
			else entry.value = value;
		}
		reader.exitTag();
	}
	if (!reader.match('}')) return ::Error::FILE_CORRUPTED;
	reader.exitTag("fxValues", false);
	if (headerSeen != 3 || version != 1 || count < 0 || count > kMaxPresetValues) return ::Error::FILE_CORRUPTED;
	for (size_t i = 0; i < kMaxPresetValues; ++i) {
		if (seen[i] != (i < static_cast<size_t>(count) ? 7 : 0)) return ::Error::FILE_CORRUPTED;
		if (i >= static_cast<size_t>(count)) continue;
		for (size_t j = 0; j < i; ++j)
			if (candidate.values[i].module == candidate.values[j].module
			    && candidate.values[i].field == candidate.values[j].field) return ::Error::FILE_CORRUPTED;
		if (!validateValue(candidate.graph, candidate.values[i])) return ::Error::FILE_CORRUPTED;
	}
	candidate.valueCount = count;
	return ::Error::NONE;
}

// Entry assumes the outer tag has already been opened by openDelugeFile.
template <typename ValidateValue, typename ValidateComplete, typename ValidateInput>
inline ::Error readPresetBody(Deserializer& reader, GraphPreset& destination, RoutingState::Domain domain,
                              ValidateValue validateValue, ValidateComplete validateComplete, ValidateInput validateInput) {
	GraphPreset candidate{};
	bool graphSeen = false, valuesSeen = false;
	reader.match('{');
	const char* tag;
	while (*(tag = reader.readNextTagOrAttributeName())) {
		if (!std::strcmp(tag, "fxRouting")) {
			if (graphSeen || valuesSeen) return ::Error::FILE_CORRUPTED;
			graphSeen = true;
			if (auto error = readRouting(reader, candidate.graph, domain); error != ::Error::NONE) return error;
		}
		else if (!std::strcmp(tag, "fxValues")) {
			if (!graphSeen || valuesSeen) return ::Error::FILE_CORRUPTED;
			valuesSeen = true;
			if (auto error = readPresetValues(reader, candidate, validateValue); error != ::Error::NONE) return error;
		}
		else {
			auto error = reader.tryReadingFirmwareTagFromFile(tag);
			if (error != ::Error::NONE && error != ::Error::RESULT_TAG_UNUSED) return error;
			reader.exitTag();
		}
	}
	if (!reader.match('}') || !validateInput() || !graphSeen || !valuesSeen || !validateComplete(candidate))
		return ::Error::FILE_CORRUPTED;
	destination = candidate;
	return ::Error::NONE;
}
} // namespace deluge::fx_routing
