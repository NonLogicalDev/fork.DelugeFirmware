// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "model/fx_routing/compile.h"
#include "model/fx_routing/routing_state.h"
#include "storage/storage_manager.h"
#include <array>
#include <charconv>
#include <cstring>
#include <string_view>
#include <utility>

namespace deluge::fx_routing {

// Both counts are uint8_t; reserve three decimal digits plus the type and field.
inline void routingFieldName(char (&name)[7], char type, uint8_t index, char field) {
	name[0] = type;
	char* out = std::to_chars(name + 1, name + 4, index).ptr;
	*out++ = '_';
	*out++ = field;
	*out = '\0';
}

// This versioned block is shared by embedded Song data and routing presets.
inline void writeRouting(Serializer& writer, const Patch& patch) {
	writer.writeOpeningTagBeginning("fxRouting");
	// Store integers as strings so both XML and JSON readers can reject malformed
	// numbers instead of silently interpreting them as zero.
	auto writeInteger = [&](const char* name, int32_t value) {
		char number[16];
		auto result = std::to_chars(number, number + sizeof(number) - 1, value);
		*result.ptr = '\0';
		writer.writeAttribute(name, number);
	};
	bool hasControl = false, hasValue = false;
	for (uint8_t i = 0; i < patch.moduleCount; ++i) hasValue |= patch.modules[i].type == ModuleType::Value;
	for (uint8_t i = 0; i < patch.moduleCount; ++i) hasControl |= patch.modules[i].type == ModuleType::Lfo;
	writeInteger("version", hasValue ? 4 : hasControl ? 3 : 2);
	writeInteger("modules", patch.moduleCount);
	writeInteger("cables", patch.cableCount);
	std::array<uint8_t, kMaxModules> moduleOrder{};
	std::array<uint8_t, kMaxCables> cableOrder{};
	for (uint8_t i = 0; i < patch.moduleCount; ++i) {
		moduleOrder[i] = i;
		for (uint8_t j = i; j > 0 && patch.modules[moduleOrder[j]].id < patch.modules[moduleOrder[j - 1]].id; --j)
			std::swap(moduleOrder[j], moduleOrder[j - 1]);
	}
	auto cableLess = [&](uint8_t left, uint8_t right) {
		const auto& a = patch.cables[left];
		const auto& b = patch.cables[right];
		if (a.from.module != b.from.module) return a.from.module < b.from.module;
		if (a.from.port != b.from.port) return a.from.port < b.from.port;
		if (a.to.module != b.to.module) return a.to.module < b.to.module;
		return a.to.port < b.to.port;
	};
	for (uint8_t i = 0; i < patch.cableCount; ++i) {
		cableOrder[i] = i;
		for (uint8_t j = i; j > 0 && cableLess(cableOrder[j], cableOrder[j - 1]); --j)
			std::swap(cableOrder[j], cableOrder[j - 1]);
	}
	char name[7];
	for (unsigned i = 0; i < patch.moduleCount; ++i) {
		const auto& m = patch.modules[moduleOrder[i]];
		const int32_t values[] = {m.id, static_cast<int32_t>(m.type), m.page, m.column, m.row, m.color};
		constexpr char fields[] = {'i', 't', 'p', 'x', 'y', 'c'};
		for (unsigned f = 0; f < 6; ++f) {
			routingFieldName(name, 'm', i, fields[f]);
			writeInteger(name, values[f]);
		}
		if (hasValue) { routingFieldName(name, 'm', i, 'v'); writeInteger(name, m.valuePercent); }
		if (hasControl || hasValue) {
			routingFieldName(name, 'm', i, 'r'); writeInteger(name, static_cast<int32_t>(m.lfoRate));
			routingFieldName(name, 'm', i, 'w'); writeInteger(name, m.lfoShape);
		}
	}
	for (unsigned i = 0; i < patch.cableCount; ++i) {
		const auto& c = patch.cables[cableOrder[i]];
		const int32_t values[] = {c.from.module, static_cast<int32_t>(c.from.port), c.to.module,
		                          static_cast<int32_t>(c.to.port), c.gainMilliDb, c.muted};
		constexpr char fields[] = {'s', 'o', 'd', 'i', 'g', 'm'};
		for (unsigned f = 0; f < 6; ++f) {
			routingFieldName(name, 'c', i, fields[f]);
			writeInteger(name, values[f]);
		}
	}
	writer.closeTag();
}

inline ::Error readRouting(Deserializer& reader, Patch& destination,
                           RoutingState::Domain domain = RoutingState::Domain::Audio) {
	Patch candidate{};
	std::array<uint16_t, kMaxModules> modulesSeen{};
	std::array<uint8_t, kMaxCables> cablesSeen{};
	uint8_t headerSeen = 0;
	int32_t version = -1, moduleCount = -1, cableCount = -1;
	reader.match('{');
	char const* field;
	while (*(field = reader.readNextTagOrAttributeName())) {
		char keyStorage[16];
		if (std::strlen(field) >= sizeof(keyStorage)) return ::Error::FILE_CORRUPTED;
		std::strcpy(keyStorage, field);
		const std::string_view key(keyStorage);
		const char* raw = reader.readTagOrAttributeValue();
		if (!raw) return ::Error::FILE_CORRUPTED;
		int32_t value{};
		auto end = raw + std::strlen(raw);
		auto parsed = std::from_chars(raw, end, value);
		if (parsed.ec != std::errc{} || parsed.ptr != end) return ::Error::FILE_CORRUPTED;
		if (key == "version" || key == "modules" || key == "cables") {
			uint8_t bit = key == "version" ? 1 : key == "modules" ? 2 : 4;
			if (headerSeen & bit) return ::Error::FILE_CORRUPTED;
			headerSeen |= bit;
			if (bit == 1) version = value;
			else if (bit == 2) moduleCount = value;
			else cableCount = value;
		}
		else {
			if (key.size() < 4 || (key[0] != 'm' && key[0] != 'c')) return ::Error::FILE_CORRUPTED;
			const auto separator = key.find('_');
			if (separator < 2 || separator != key.size() - 2) return ::Error::FILE_CORRUPTED;
			unsigned index{};
			auto result = std::from_chars(key.data() + 1, key.data() + separator, index);
			if (result.ec != std::errc{} || result.ptr != key.data() + separator) return ::Error::FILE_CORRUPTED;
			const char kind = key.back();
			if (key[0] == 'm') {
				if (index >= kMaxModules) return ::Error::FILE_CORRUPTED;
				const char* names = "itpxycrwv";
				const char* which = std::strchr(names, kind);
				if (!which || (modulesSeen[index] & (1u << (which - names)))) return ::Error::FILE_CORRUPTED;
				modulesSeen[index] |= 1u << (which - names);
				auto& m = candidate.modules[index];
				if ((kind == 'i' && (value < 0 || value > 65535))
				    || (kind == 't' && (value < 0 || value > static_cast<int32_t>(ModuleType::Value)))
				    || ((kind == 'p' || kind == 'x' || kind == 'y') && (value < 0 || value > 255))
				    || (kind == 'c' && (value < 0 || value > 8)) || (kind == 'r' && value < 0)
				    || (kind == 'v' && (value < -100 || value > 100))
				    || (kind == 'w' && (value < 0 || value > 3)))
					return ::Error::FILE_CORRUPTED;
				switch (kind) { case 'i': m.id = value; break; case 't': m.type = static_cast<ModuleType>(value); break;
				case 'p': m.page = value; break; case 'x': m.column = value; break; case 'y': m.row = value; break;
				case 'v': m.valuePercent = value; break;
				case 'c': m.color = value; break; case 'r': m.lfoRate = value; break; case 'w': m.lfoShape = value; break; }
			}
			else {
				if (index >= kMaxCables) return ::Error::FILE_CORRUPTED;
				const char* names = "sodigm";
				const char* which = std::strchr(names, kind);
				if (!which || (cablesSeen[index] & (1u << (which - names)))) return ::Error::FILE_CORRUPTED;
				cablesSeen[index] |= 1u << (which - names);
				auto& c = candidate.cables[index];
				if (((kind == 's' || kind == 'd') && (value < 0 || value > 65535))
				    || ((kind == 'o' || kind == 'i') && (value < 0 || value > static_cast<int32_t>(Port::ReverbAmount)))
				    || (kind == 'm' && value != 0 && value != 1)) return ::Error::FILE_CORRUPTED;
				switch (kind) { case 's': c.from.module = value; break; case 'o': c.from.port = static_cast<Port>(value); break;
				case 'd': c.to.module = value; break; case 'i': c.to.port = static_cast<Port>(value); break;
				case 'g': c.gainMilliDb = value; break; case 'm': c.muted = value; break; }
			}
		}
		reader.exitTag();
	}
	reader.match('}');
	reader.exitTag("fxRouting", true);
	if (headerSeen != 7 || (version < 2 || version > 4) || moduleCount < 0 || moduleCount > kMaxModules || cableCount < 0
	    || cableCount > kMaxCables) return ::Error::FILE_CORRUPTED;
	for (int i = 0; i < kMaxModules; ++i)
		if (modulesSeen[i] != (i < moduleCount ? (version == 4 ? 511 : version == 3 ? 255 : 63) : 0)) return ::Error::FILE_CORRUPTED;
	for (int i = 0; i < kMaxCables; ++i)
		if (cablesSeen[i] != (i < cableCount ? 63 : 0)) return ::Error::FILE_CORRUPTED;
	candidate.moduleCount = moduleCount;
	candidate.cableCount = cableCount;
	uint32_t temporaryIdentity = 1;
	for (int i = 0; i < moduleCount; ++i) {
		if (candidate.modules[i].type == ModuleType::Value && version < 4) return ::Error::FILE_CORRUPTED;
		if (candidate.modules[i].type != ModuleType::Lfo) continue;
		if (version < 3) return ::Error::FILE_CORRUPTED;
		candidate.modules[i].runtimeIdentity = temporaryIdentity++;
	}
	Plan plan{};
	if (!routingLayoutValid(candidate) || !RoutingState::supportsPatch(domain, candidate)
	    || compileInto(candidate, plan) != Error::None) return ::Error::FILE_CORRUPTED;
	// Persistent IDs identify graph nodes. Each owner assigns fresh transient
	// instance identities after loading; they are never serialized.
	for (int i = 0; i < moduleCount; ++i) candidate.modules[i].runtimeIdentity = 0;
	destination = candidate;
	return ::Error::NONE;
}

} // namespace deluge::fx_routing
