// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "storage/fx_routing_preset_native.h"
#include "model/mod_controllable/mod_controllable_audio.h"

namespace deluge::fx_routing {
enum class ProcessorField : uint8_t {
	DelayPingPong = 64, DelayAnalog, DelaySyncLevel, DelaySyncType, ModFXType,
	StutterSong, StutterQuantized, StutterReverse, StutterPingPong, SaturationAmount,
	FilterLowMode, FilterHighMode, FilterRouting,
	CompressorAttack, CompressorRelease, CompressorRatio, CompressorBlend, CompressorSidechain
};

template<typename Visit>
inline void visitProcessorSettings(const Patch& graph, ModControllableAudio& owner, Visit visit) {
	using enum ProcessorField;
	const auto value = [&](uint16_t module, ProcessorField field, int32_t v) {
		if (hasPresetModule(graph, module)) visit(PresetValue{module, static_cast<uint8_t>(field), v});
	};
	value(kDelayId, DelayPingPong, owner.delay.pingPong);
	value(kDelayId, DelayAnalog, owner.delay.analog);
	value(kDelayId, DelaySyncLevel, owner.delay.syncLevel);
	value(kDelayId, DelaySyncType, owner.delay.syncType);
	value(kModFxId, ModFXType, static_cast<int32_t>(owner.modFXType_));
	value(kStutterId, StutterSong, owner.stutterConfig.useSongStutter);
	value(kStutterId, StutterQuantized, owner.stutterConfig.quantized);
	value(kStutterId, StutterReverse, owner.stutterConfig.reversed);
	value(kStutterId, StutterPingPong, owner.stutterConfig.pingPong);
	value(kSaturationId, SaturationAmount, owner.clippingAmount);
	value(kFiltersId, FilterLowMode, static_cast<int32_t>(owner.lpfMode));
	value(kFiltersId, FilterHighMode, static_cast<int32_t>(owner.hpfMode));
	value(kFiltersId, FilterRouting, static_cast<int32_t>(owner.filterRoute));
	value(kCompressorId, CompressorAttack, owner.compressor.getAttack());
	value(kCompressorId, CompressorRelease, owner.compressor.getRelease());
	value(kCompressorId, CompressorRatio, owner.compressor.getRatio());
	value(kCompressorId, CompressorBlend, owner.compressor.getBlend());
	value(kCompressorId, CompressorSidechain, owner.compressor.getSidechain());
}

inline bool captureProcessorSettings(ModControllableAudio& owner, GraphPreset& preset) {
	if (preset.graph.moduleCount > kMaxModules || preset.valueCount > kMaxPresetValues) return false;
	GraphPreset candidate = preset;
	bool okay = true;
	visitProcessorSettings(candidate.graph, owner, [&](const PresetValue& value) {
		if (candidate.valueCount == kMaxPresetValues) { okay = false; return; }
		candidate.values[candidate.valueCount++] = value;
	});
	if (!okay) return false;
	preset = candidate;
	return true;
}

inline bool validProcessorValue(const PresetValue& value) {
	using enum ProcessorField;
	auto field = static_cast<ProcessorField>(value.field);
	switch (field) {
	case DelayPingPong: case DelayAnalog: case StutterSong: case StutterQuantized: case StutterReverse: case StutterPingPong:
		return value.value == 0 || value.value == 1;
	case DelaySyncLevel: return value.value >= 0 && value.value <= MAX_SYNC_LEVEL;
	case DelaySyncType: return value.value == SYNC_TYPE_EVEN || value.value == SYNC_TYPE_TRIPLET || value.value == SYNC_TYPE_DOTTED;
	case ModFXType: return value.value >= 0 && value.value < kNumModFXTypes;
	case SaturationAmount: return value.value >= 0 && value.value <= 15;
	case FilterLowMode: return (value.value >= 0 && value.value < kNumLPFModes) || value.value == static_cast<int>(FilterMode::OFF);
	case FilterHighMode: return value.value >= kFirstHPFMode && value.value <= static_cast<int>(FilterMode::OFF);
	case FilterRouting: return value.value >= 0 && value.value < kNumFilterRoutes;
	case CompressorAttack: case CompressorRelease: case CompressorRatio: case CompressorBlend: case CompressorSidechain:
		return value.value >= 0;
	}
	return false;
}

// In-place Mod FX type changes can allocate and modify buffers. Until the real
// owner provides a prepared commit, fail before touching any state when that
// change would be needed; the caller may retry after a safe preparation path.
inline bool validateProcessorSettings(const GraphPreset& preset, ModControllableAudio& owner,
                                      bool requireCurrentModFXType) {
	if (preset.graph.moduleCount > kMaxModules || preset.valueCount > kMaxPresetValues) return false;
	bool valid = true;
	unsigned found = 0;
	visitProcessorSettings(preset.graph, owner, [&](const PresetValue& expected) {
		bool matched = false;
		for (unsigned i = 0; i < preset.valueCount; ++i) {
			const auto& value = preset.values[i];
			if (value.module != expected.module || value.field != expected.field) continue;
			if (matched || !validProcessorValue(value)) valid = false;
			if (requireCurrentModFXType && value.field == static_cast<uint8_t>(ProcessorField::ModFXType)
			    && value.value != static_cast<int32_t>(owner.getModFXType())) valid = false;
			matched = true; ++found;
		}
		if (!matched) valid = false;
	});
	unsigned supplied = 0;
	for (unsigned i = 0; i < preset.valueCount; ++i) supplied += preset.values[i].field >= 64;
	return valid && found == supplied;
}

inline bool processorSettingsReady(const GraphPreset& preset, ModControllableAudio& owner) {
	return validateProcessorSettings(preset, owner, true);
}

inline bool recognizedPresetValue(const Patch& graph, RoutingState::Domain domain,
                                  ModControllableAudio& owner, const PresetValue& value) {
	if (!hasPresetModule(graph, value.module)) return false;
	bool found = false;
	visitNativeBindings(domain, [&](const NativeBinding& binding) {
		found |= binding.module == value.module && static_cast<uint8_t>(binding.field) == value.field;
	});
	visitProcessorSettings(graph, owner, [&](const PresetValue& expected) {
		if (expected.module == value.module && expected.field == value.field) found |= validProcessorValue(value);
	});
	return found;
}

inline bool validateCompletePreset(const GraphPreset& preset, RoutingState::Domain domain,
                                   ParamManager& manager, ModControllableAudio& owner) {
	return validateNativeValues(preset, domain, manager, true) && validateProcessorSettings(preset, owner, false);
}

inline bool applyProcessorSettings(const GraphPreset& preset, ModControllableAudio& owner) {
	if (!processorSettingsReady(preset, owner)) return false;
	using enum ProcessorField;
	for (unsigned i = 0; i < preset.valueCount; ++i) {
		const auto& value = preset.values[i];
		switch (static_cast<ProcessorField>(value.field)) {
		case DelayPingPong: owner.delay.pingPong = value.value; break;
		case DelayAnalog: owner.delay.analog = value.value; break;
		case DelaySyncLevel: owner.delay.syncLevel = static_cast<SyncLevel>(value.value); break;
		case DelaySyncType: owner.delay.syncType = static_cast<SyncType>(value.value); break;
		case StutterSong: owner.stutterConfig.useSongStutter = value.value; break;
		case StutterQuantized: owner.stutterConfig.quantized = value.value; break;
		case StutterReverse: owner.stutterConfig.reversed = value.value; break;
		case StutterPingPong: owner.stutterConfig.pingPong = value.value; break;
		case SaturationAmount: owner.clippingAmount = value.value; break;
		case FilterLowMode: owner.lpfMode = static_cast<FilterMode>(value.value); break;
		case FilterHighMode: owner.hpfMode = static_cast<FilterMode>(value.value); break;
		case FilterRouting: owner.filterRoute = static_cast<FilterRoute>(value.value); break;
		case CompressorAttack: owner.compressor.setAttack(value.value); break;
		case CompressorRelease: owner.compressor.setRelease(value.value); break;
		case CompressorRatio: owner.compressor.setRatio(value.value); break;
		case CompressorBlend: owner.compressor.setBlend(value.value); break;
		case CompressorSidechain: owner.compressor.setSidechain(value.value); break;
		default: break; // ModFXType was verified unchanged above; other fields are AutoParams.
		}
	}
	return true;
}

// A staged apply for host verification only. The real editor must additionally
// prepare and commit the graph and module identities in the same transaction.
inline bool applyNativeAndProcessorSettings(const GraphPreset& preset, RoutingState::Domain domain,
                                            ModelStackWithThreeMainThings* stack, ParamManager& manager,
                                            ModControllableAudio& owner) {
	if (!stack || !validateNativeValues(preset, domain, manager, true) || !processorSettingsReady(preset, owner)) return false;
	if (!applyNativeValues(preset, domain, stack, manager, true)) return false;
	return applyProcessorSettings(preset, owner);
}
} // namespace deluge::fx_routing
