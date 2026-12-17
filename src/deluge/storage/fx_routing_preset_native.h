// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "storage/fx_routing_preset_codec.h"
#include "model/model_stack.h"
#include "modulation/params/param.h"
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"

namespace deluge::fx_routing {
namespace p = deluge::modulation::params;

// Stable file-field IDs, separate from the firmware's ParamSet indices.
enum class NativeField : uint8_t {
	Bass = 1, BassFrequency, Treble, TrebleFrequency, Rate, Amount, Depth, Feedback, Offset,
	Bitcrush, Decimation, Level, Pan, Threshold, LpfFrequency, LpfResonance, LpfMorph,
	HpfFrequency, HpfResonance, HpfMorph
};
enum class NativeCollection : uint8_t { Unpatched, Patched };
struct NativeBinding {
	uint16_t module;
	NativeField field;
	NativeCollection collection;
	p::ParamType id;
};

template <typename Visit>
inline void visitNativeBindings(RoutingState::Domain domain, Visit visit) {
	using enum NativeField;
	using enum NativeCollection;
	const auto bind = [&](uint16_t module, NativeField field, NativeCollection set, p::ParamType id) {
		visit(NativeBinding{module, field, set, id});
	};
	bind(kEqualizerId, Bass, Unpatched, p::UNPATCHED_BASS);
	bind(kEqualizerId, BassFrequency, Unpatched, p::UNPATCHED_BASS_FREQ);
	bind(kEqualizerId, Treble, Unpatched, p::UNPATCHED_TREBLE);
	bind(kEqualizerId, TrebleFrequency, Unpatched, p::UNPATCHED_TREBLE_FREQ);
	bind(kStutterId, Rate, Unpatched, p::UNPATCHED_STUTTER_RATE);
	bind(kModFxId, Feedback, Unpatched, p::UNPATCHED_MOD_FX_FEEDBACK);
	bind(kModFxId, Offset, Unpatched, p::UNPATCHED_MOD_FX_OFFSET);
	bind(kBitReductionId, Bitcrush, Unpatched, p::UNPATCHED_BITCRUSHING);
	bind(kBitReductionId, Decimation, Unpatched, p::UNPATCHED_SAMPLE_RATE_REDUCTION);
	bind(kCompressorId, Threshold, Unpatched, p::UNPATCHED_COMPRESSOR_THRESHOLD);
	if (domain == RoutingState::Domain::Sound) {
		bind(kDelayId, Rate, Patched, p::GLOBAL_DELAY_RATE);
		bind(kDelayId, Amount, Patched, p::GLOBAL_DELAY_FEEDBACK);
		bind(kModFxId, Rate, Patched, p::GLOBAL_MOD_FX_RATE);
		bind(kModFxId, Depth, Patched, p::GLOBAL_MOD_FX_DEPTH);
		bind(kReverbSendId, Amount, Patched, p::GLOBAL_REVERB_AMOUNT);
		bind(kLevelPanId, Level, Patched, p::GLOBAL_VOLUME_POST_FX);
		bind(kLevelPanId, Pan, Unpatched, p::UNPATCHED_GRAPH_POST_PAN);
	}
	else {
		bind(kDelayId, Rate, Unpatched, p::UNPATCHED_DELAY_RATE);
		bind(kDelayId, Amount, Unpatched, p::UNPATCHED_DELAY_AMOUNT);
		bind(kModFxId, Rate, Unpatched, p::UNPATCHED_MOD_FX_RATE);
		bind(kModFxId, Depth, Unpatched, p::UNPATCHED_MOD_FX_DEPTH);
		bind(kReverbSendId, Amount, Unpatched, p::UNPATCHED_REVERB_SEND_AMOUNT);
		bind(kLevelPanId, Level, Unpatched, p::UNPATCHED_VOLUME);
		bind(kLevelPanId, Pan, Unpatched, p::UNPATCHED_PAN);
		bind(kFiltersId, LpfFrequency, Unpatched, p::UNPATCHED_LPF_FREQ);
		bind(kFiltersId, LpfResonance, Unpatched, p::UNPATCHED_LPF_RES);
		bind(kFiltersId, LpfMorph, Unpatched, p::UNPATCHED_LPF_MORPH);
		bind(kFiltersId, HpfFrequency, Unpatched, p::UNPATCHED_HPF_FREQ);
		bind(kFiltersId, HpfResonance, Unpatched, p::UNPATCHED_HPF_RES);
		bind(kFiltersId, HpfMorph, Unpatched, p::UNPATCHED_HPF_MORPH);
	}
}

inline bool hasPresetModule(const Patch& graph, uint16_t id) {
	for (unsigned i = 0; i < graph.moduleCount; ++i) if (graph.modules[i].id == id) return true;
	return false;
}

// Capture only from collections actually owned by the destination domain. A
// missing/wrong setup is a normal failure, never a call to a freezing getter.
inline bool captureNativeValues(const Patch& graph, RoutingState::Domain domain, ParamManager& manager,
                                GraphPreset& destination) {
	if (graph.moduleCount > kMaxModules || manager.getExpressionParamSetOffset() != (domain == RoutingState::Domain::Sound ? 3 : 1)) return false;
	GraphPreset candidate{};
	candidate.graph = graph;
	bool okay = true;
	visitNativeBindings(domain, [&](const NativeBinding& binding) {
		if (!hasPresetModule(graph, binding.module)) return;
		if (candidate.valueCount == kMaxPresetValues) { okay = false; return; }
		ParamSet* set = binding.collection == NativeCollection::Patched
		                    ? static_cast<ParamSet*>(manager.getPatchedParamSet())
		                    : static_cast<ParamSet*>(manager.getUnpatchedParamSet());
		if (binding.id >= set->getNumParams()) { okay = false; return; }
		candidate.values[candidate.valueCount++] = {binding.module, static_cast<uint8_t>(binding.field),
		                                             set->getValue(binding.id)};
	});
	if (!okay) return false;
	destination = candidate;
	return true;
}

// This partial prototype applies native AutoParams only. Static processor
// configuration and graph publication are deliberately not handled here.
inline bool validateNativeValues(const GraphPreset& preset, RoutingState::Domain domain, ParamManager& manager,
                                 bool allowProcessorSettings = false) {
	if (preset.graph.moduleCount > kMaxModules || preset.valueCount > kMaxPresetValues
	    || manager.getExpressionParamSetOffset() != (domain == RoutingState::Domain::Sound ? 3 : 1)) return false;
	bool valid = true;
	unsigned found = 0;
	visitNativeBindings(domain, [&](const NativeBinding& binding) {
		if (!hasPresetModule(preset.graph, binding.module)) return;
		bool matched = false;
		for (unsigned i = 0; i < preset.valueCount; ++i) {
			const auto& value = preset.values[i];
			if (value.module == binding.module && value.field == static_cast<uint8_t>(binding.field)) {
				if (matched) valid = false;
				matched = true; ++found;
			}
		}
		if (!matched) valid = false;
	});
	unsigned settings = 0;
	if (allowProcessorSettings)
		for (unsigned i = 0; i < preset.valueCount; ++i) settings += preset.values[i].field >= 64;
	return valid && found + settings == preset.valueCount;
}

inline bool applyNativeValues(const GraphPreset& preset, RoutingState::Domain domain,
                              ModelStackWithThreeMainThings* stack, ParamManager& manager,
                              bool allowProcessorSettings = false) {
	if (!stack || !validateNativeValues(preset, domain, manager, allowProcessorSettings)) return false;
	visitNativeBindings(domain, [&](const NativeBinding& binding) {
		if (!hasPresetModule(preset.graph, binding.module)) return;
		for (unsigned i = 0; i < preset.valueCount; ++i) {
			const auto& value = preset.values[i];
			if (value.module != binding.module || value.field != static_cast<uint8_t>(binding.field)) continue;
			auto* summary = binding.collection == NativeCollection::Patched ? manager.getPatchedParamSetSummary()
			                                                                : manager.getUnpatchedParamSetSummary();
			auto* paramId = stack->addParamCollectionAndId(summary->paramCollection, summary, binding.id);
			auto* param = paramId->paramCollection->getAutoParamFromId(paramId, false);
			param->autoParam->setCurrentValueWithNoReversionOrRecording(param, value.value);
		}
	});
	return true;
}
} // namespace deluge::fx_routing
