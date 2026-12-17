// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

namespace deluge::fx_routing {

constexpr uint8_t kMaxModules = 16;
constexpr uint8_t kMaxCables = 32;
constexpr uint8_t kMaxBuffers = 8; // Includes the immutable input buffer.
constexpr uint8_t kMaxInstructions = 64;
constexpr uint8_t kNoBuffer = 255;
constexpr uint16_t kInputId = 1, kEqualizerId = 2, kDelayId = 3, kOutputId = 4, kStutterId = 5, kModFxId = 6;
constexpr uint16_t kReverbSendId = 7, kReverbBusId = 8;
constexpr uint16_t kSaturationId = 9, kFiltersId = 10, kBitReductionId = 11;
constexpr uint16_t kLevelPanId = 12, kCompressorId = 13, kRecorderId = 14;

enum class ModuleType : uint8_t { Input, Equalizer, Delay, Output, Stutter, ModFX, ReverbSend, ReverbBus,
	Saturation, Filters, BitReduction, LevelPan, Compressor, Recorder, Lfo, Value };
constexpr bool isControlSource(ModuleType type) {
	return type == ModuleType::Lfo || type == ModuleType::Value;
}
constexpr bool isProcessorId(uint16_t id) {
	return id == kEqualizerId || id == kDelayId || id == kStutterId || id == kModFxId
	       || id == kReverbSendId || id == kReverbBusId || id == kSaturationId || id == kFiltersId
	       || id == kBitReductionId || id == kLevelPanId || id == kCompressorId || id == kRecorderId;
}
constexpr ModuleType processorType(uint16_t id) {
	return id == kEqualizerId ? ModuleType::Equalizer : id == kDelayId ? ModuleType::Delay
	       : id == kStutterId ? ModuleType::Stutter : id == kModFxId ? ModuleType::ModFX
	       : id == kReverbSendId ? ModuleType::ReverbSend : id == kReverbBusId ? ModuleType::ReverbBus
	       : id == kSaturationId ? ModuleType::Saturation : id == kFiltersId ? ModuleType::Filters
	       : id == kLevelPanId ? ModuleType::LevelPan : id == kCompressorId ? ModuleType::Compressor
	       : id == kRecorderId ? ModuleType::Recorder
	       : ModuleType::BitReduction;
}
enum class Port : uint8_t {
	Input, Output, DelayMix, DelayWet,
	LeftInput, RightInput, LeftOutput, RightOutput,
	DelayMixLeft, DelayMixRight, DelayWetLeft, DelayWetRight, MonoInput, MonoOutput, GrainReverb,
	ControlOutput, EqualizerBass, EqualizerBassFreq, EqualizerTreble, EqualizerTrebleFreq, ReverbAmount
};

constexpr bool isControlInput(Port port) {
	return port >= Port::EqualizerBass && port <= Port::ReverbAmount;
}

constexpr bool isInputPort(Port port) {
	return port == Port::Input || port == Port::LeftInput || port == Port::RightInput || port == Port::MonoInput;
}
constexpr bool isMonoPort(Port port) { return port >= Port::LeftInput && port <= Port::GrainReverb; }
constexpr bool isRightPort(Port port) {
	return port == Port::RightInput || port == Port::RightOutput || port == Port::DelayMixRight
	       || port == Port::DelayWetRight;
}
constexpr bool isWetPort(Port port) {
	return port == Port::DelayWet || port == Port::DelayWetLeft || port == Port::DelayWetRight || port == Port::GrainReverb;
}

constexpr uint8_t moduleWidth(ModuleType type) {
	return isControlSource(type) ? 1 : type == ModuleType::Filters ? 10 : type == ModuleType::ModFX ? 9
	       : type == ModuleType::LevelPan ? 6 : type == ModuleType::Compressor ? 5
	       : type == ModuleType::Equalizer || type == ModuleType::Delay ? 8 : type == ModuleType::BitReduction ? 6
	       : type == ModuleType::Stutter ? 5 : type == ModuleType::ReverbSend || type == ModuleType::Saturation ? 4
	       : type == ModuleType::ReverbBus ? 1 : 2;
}

struct Module {
	uint16_t id{};
	ModuleType type{};
	uint8_t page{}, column{}, row{}; // Layout does not change audio execution.
	uint8_t color{}; // Zero selects the module type's default; 1–8 select a palette color.
	uint32_t runtimeIdentity{}; // Scratch only; never serialized, assigned on instance creation.
	uint32_t lfoRate{0x00100000};
	int8_t valuePercent{};
	uint8_t lfoShape{1}; // Sine, triangle, square, or saw.
};

struct Endpoint {
	uint16_t module{};
	Port port{};
	bool operator==(const Endpoint&) const = default;
};

struct Cable {
	Endpoint from{}, to{};
	int32_t gainMilliDb{};
	bool muted{};
};

// Canonical mono links preserve the same left/right fixed path as the legacy stereo links.
constexpr int canonicalMonoLink(Endpoint from, Endpoint to) {
	if (from == Endpoint{kInputId, Port::LeftOutput} && to == Endpoint{kEqualizerId, Port::LeftInput}) return 0;
	if (from == Endpoint{kInputId, Port::RightOutput} && to == Endpoint{kEqualizerId, Port::RightInput}) return 1;
	if (from == Endpoint{kEqualizerId, Port::LeftOutput} && to == Endpoint{kDelayId, Port::LeftInput}) return 2;
	if (from == Endpoint{kEqualizerId, Port::RightOutput} && to == Endpoint{kDelayId, Port::RightInput}) return 3;
	if (from == Endpoint{kDelayId, Port::DelayMixLeft} && to == Endpoint{kOutputId, Port::LeftInput}) return 4;
	if (from == Endpoint{kDelayId, Port::DelayMixRight} && to == Endpoint{kOutputId, Port::RightInput}) return 5;
	return -1;
}

struct Patch {
	std::array<Module, kMaxModules> modules{};
	std::array<Cable, kMaxCables> cables{};
	uint8_t moduleCount{}, cableCount{};
};

inline bool routingLayoutValid(const Patch& patch) {
	if (patch.moduleCount > kMaxModules) return false;
	for (unsigned i = 0; i < patch.moduleCount; ++i) {
		const auto& module = patch.modules[i];
		unsigned width = moduleWidth(module.type);
		if (module.row >= 8 || module.column >= 16 || width > 16 - module.column) return false;
		for (unsigned j = 0; j < i; ++j) {
			const auto& other = patch.modules[j];
			unsigned otherWidth = moduleWidth(other.type);
			if (other.page == module.page && other.row == module.row && module.column < other.column + otherWidth
			    && other.column < module.column + width) return false;
		}
	}
	return true;
}

enum class Op : uint8_t { Clear, Add, Equalize, Delay, Finish, Stutter, ModFX, ReverbSend, ReverbBus,
	Saturation, Filters, BitReduction, LevelPan, Compressor, Recorder, Lfo, ControlAdd, Constant };
struct Instruction {
	Op op{};
	uint8_t input{kNoBuffer}, output{kNoBuffer}, wet{kNoBuffer};
	uint16_t moduleId{};
	Endpoint source{}, destination{};
	bool muted{};
	int32_t gainQ27{1 << 27}; // Prepared outside audio rendering.
};

// Reachability describes wiring, not whether a processor still has samples to emit.
enum class TailRoute : uint8_t { Absent, Hidden, Draining, Fed };

struct Plan {
	TailRoute delayRoute{}, modRoute{}, stutterRoute{};
	std::array<Instruction, kMaxInstructions> instructions{};
	std::array<uint8_t, kMaxBuffers> reads{};
	std::array<uint32_t, kMaxModules> lfoRates{};
	std::array<uint8_t, kMaxModules> lfoShapes{};
	uint8_t count{}, buffers{};
	bool defaultRoute{};
	bool legacyModFxAtInput{};
	bool explicitReverb{}; // Bus presence replaces the implicit track send.
	bool explicitPreFX{}; // Pre-FX modules replace the implicit three-stage sequence.
	bool explicitLevelPan{};
	bool explicitCompressor{};
	bool explicitRecorder{};
	bool legacyOutputStages{};
	bool legacyPreFXAtInput{}; // Exact legacy serial order retains original gain and recorder placement.
	bool legacyPreFXWithBusModFX{}; // Grain still routes its extra wet output through the graph.
	bool legacySoundAtInput{}; // Exact Sound post-mix chain; voice processing remains outside the graph.
	bool hasControl{};
};

enum class Error : uint8_t {
	None,
	Capacity,
	DuplicateModule,
	DuplicateType,
	InvalidModule,
	MissingEndpoint,
	InvalidPort,
	InvalidGain,
	DuplicateCable,
	SelfLoop,
	Cycle,
	Incomplete,
	BufferCapacity,
	InstructionCapacity,
	Busy,
	NoMemory
};

} // namespace deluge::fx_routing
