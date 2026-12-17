// SPDX-License-Identifier: GPL-3.0-or-later
#include "compile.h"
#include "dependency_order.h"
#include <cmath>
#include <new>

namespace deluge::fx_routing {
namespace {
int indexOf(const Patch& patch, uint16_t id) {
	for (int i = 0; i < patch.moduleCount; ++i)
		if (patch.modules[i].id == id)
			return i;
	return -1;
}
bool sourcePort(ModuleType type, Port port) {
	const bool ordinary = port == Port::Output || port == Port::LeftOutput || port == Port::RightOutput;
	const bool delay = port == Port::DelayMix || port == Port::DelayWet || port == Port::DelayMixLeft
	                   || port == Port::DelayMixRight || port == Port::DelayWetLeft || port == Port::DelayWetRight;
	return ((type == ModuleType::Input || type == ModuleType::Equalizer || type == ModuleType::Stutter
	         || type == ModuleType::ModFX || type == ModuleType::Saturation || type == ModuleType::Filters
	         || type == ModuleType::BitReduction || type == ModuleType::LevelPan || type == ModuleType::Compressor) && ordinary)
	       || (type == ModuleType::Delay && delay) || (type == ModuleType::ReverbSend && port == Port::MonoOutput)
	       || (type == ModuleType::ModFX && port == Port::GrainReverb)
	       || (isControlSource(type) && port == Port::ControlOutput);
}
bool destinationPort(ModuleType type, Port port) {
	return (type == ModuleType::Equalizer && port >= Port::EqualizerBass && port <= Port::EqualizerTrebleFreq)
	       || (type == ModuleType::ReverbSend && port == Port::ReverbAmount)
	       || (type == ModuleType::ReverbBus && port == Port::MonoInput) || (port != Port::MonoInput && isInputPort(port)
	       && (type == ModuleType::Equalizer || type == ModuleType::Delay || type == ModuleType::Output
	           || type == ModuleType::Stutter || type == ModuleType::ModFX || type == ModuleType::ReverbSend
	           || type == ModuleType::Saturation || type == ModuleType::Filters || type == ModuleType::BitReduction
	           || type == ModuleType::LevelPan || type == ModuleType::Compressor || type == ModuleType::Recorder));
}
} // namespace

Error compileInto(const Patch& patch, Plan& candidate, uint8_t bufferLimit) {
	if (patch.moduleCount > kMaxModules || patch.cableCount > kMaxCables || bufferLimit > kMaxBuffers)
		return Error::Capacity;
	int input = -1, output = -1, equalizer = -1, delay = -1, stutter = -1, modfx = -1, reverbSend = -1, reverbBus = -1;
	int saturation = -1, filters = -1, bitReduction = -1, levelPan = -1, compressor = -1, recorder = -1;
	for (int i = 0; i < patch.moduleCount; ++i) {
		if (patch.modules[i].color > 8) return Error::InvalidModule;
		for (int j = 0; j < i; ++j) {
			if (patch.modules[i].id == patch.modules[j].id)
				return Error::DuplicateModule;
			if (patch.modules[i].type == patch.modules[j].type && !isControlSource(patch.modules[i].type))
				return Error::DuplicateType;
			if (patch.modules[i].type == ModuleType::Lfo && patch.modules[j].type == ModuleType::Lfo
			    && patch.modules[i].runtimeIdentity == patch.modules[j].runtimeIdentity) return Error::InvalidModule;
		}
		switch (patch.modules[i].type) {
		case ModuleType::Input:
			if (patch.modules[i].id != kInputId)
				return Error::InvalidModule;
			input = i;
			break;
		case ModuleType::Output:
			if (patch.modules[i].id != kOutputId)
				return Error::InvalidModule;
			output = i;
			break;
		case ModuleType::Equalizer:
			if (patch.modules[i].id != kEqualizerId)
				return Error::InvalidModule;
			equalizer = i;
			break;
		case ModuleType::Delay:
			if (patch.modules[i].id != kDelayId)
				return Error::InvalidModule;
			delay = i;
			break;
		case ModuleType::Stutter:
			if (patch.modules[i].id != kStutterId) return Error::InvalidModule;
			stutter = i;
			break;
		case ModuleType::ModFX:
			if (patch.modules[i].id != kModFxId) return Error::InvalidModule;
			modfx = i;
			break;
		case ModuleType::ReverbSend:
			if (patch.modules[i].id != kReverbSendId) return Error::InvalidModule;
			reverbSend = i;
			break;
		case ModuleType::ReverbBus:
			if (patch.modules[i].id != kReverbBusId) return Error::InvalidModule;
			reverbBus = i;
			break;
		case ModuleType::Saturation:
			if (patch.modules[i].id != kSaturationId) return Error::InvalidModule;
			saturation = i;
			break;
		case ModuleType::Filters:
			if (patch.modules[i].id != kFiltersId) return Error::InvalidModule;
			filters = i;
			break;
		case ModuleType::BitReduction:
			if (patch.modules[i].id != kBitReductionId) return Error::InvalidModule;
			bitReduction = i;
			break;
		case ModuleType::LevelPan:
			if (patch.modules[i].id != kLevelPanId) return Error::InvalidModule;
			levelPan = i; break;
		case ModuleType::Compressor:
			if (patch.modules[i].id != kCompressorId) return Error::InvalidModule;
			compressor = i; break;
		case ModuleType::Recorder:
			if (patch.modules[i].id != kRecorderId) return Error::InvalidModule;
			recorder = i; break;
		case ModuleType::Value:
			if (patch.modules[i].id < 256 || patch.modules[i].valuePercent < -100
			    || patch.modules[i].valuePercent > 100) return Error::InvalidModule;
			break;
		case ModuleType::Lfo:
			if (patch.modules[i].id < 256 || !patch.modules[i].runtimeIdentity || patch.modules[i].lfoRate > INT32_MAX
			    || patch.modules[i].lfoShape > 3) return Error::InvalidModule;
			break;
		default:
			return Error::InvalidModule;
		}
	}
	if (input < 0 || output < 0)
		return Error::MissingEndpoint;
	std::array<uint8_t, kMaxCables> from{}, to{};
	std::array<uint16_t, kMaxModules> ids{};
	for (int i = 0; i < patch.moduleCount; ++i) ids[i] = patch.modules[i].id;
	for (int i = 0; i < patch.cableCount; ++i) {
		const auto& edge = patch.cables[i];
		const int a = indexOf(patch, edge.from.module), b = indexOf(patch, edge.to.module);
		if (a < 0 || b < 0)
			return Error::MissingEndpoint;
		if (!sourcePort(patch.modules[a].type, edge.from.port) || !destinationPort(patch.modules[b].type, edge.to.port))
			return Error::InvalidPort;
		const bool control = edge.from.port == Port::ControlOutput;
		if (control != isControlInput(edge.to.port)) return Error::InvalidPort;
		if (!control && isMonoPort(edge.from.port) != isMonoPort(edge.to.port))
			return Error::InvalidPort;
		if (control ? (edge.gainMilliDb < -100 || edge.gainMilliDb > 100)
		            : (edge.gainMilliDb < -120000 || edge.gainMilliDb > 24000))
			return Error::InvalidGain;
		if (a == b)
			return Error::SelfLoop;
		for (int j = 0; j < i; ++j)
			if (edge.from == patch.cables[j].from && edge.to == patch.cables[j].to)
				return Error::DuplicateCable;
		from[i] = a;
		to[i] = b;
	}
	// Check every component, including detached and muted cycles. Sort ties by stable module ID.
	std::array<uint8_t, kMaxModules> order{};
	if (!orderDependencies({ids.data(), patch.moduleCount}, {from.data(), patch.cableCount},
	                       {to.data(), patch.cableCount}, output, {order.data(), patch.moduleCount}))
		return Error::Cycle;
	std::array<bool, kMaxModules> forward{}, backward{};
	forward[input] = true;
	backward[output] = true;
	if (reverbBus >= 0) backward[reverbBus] = true;
	if (recorder >= 0) backward[recorder] = true;
	for (int n = 0; n < patch.moduleCount; ++n)
		for (int e = 0; e < patch.cableCount; ++e)
			if (patch.cables[e].from.port != Port::ControlOutput && from[e] == order[n] && forward[from[e]])
				forward[to[e]] = true;
	// Record the live input paths before treating stored audio as another source.
	const auto fed = forward;
	for (int n = 0; n < patch.moduleCount; ++n) {
		const auto node = order[n];
		if (node == delay || node == modfx || node == stutter) forward[node] = true;
		if (!forward[node]) continue;
		for (int e = 0; e < patch.cableCount; ++e)
			if (from[e] == node && patch.cables[e].from.port != Port::ControlOutput) forward[to[e]] = true;
	}
	for (int i = 0; i < patch.moduleCount; ++i)
		if (isControlSource(patch.modules[i].type)) forward[i] = true;
	for (int n = patch.moduleCount - 1; n >= 0; --n)
		for (int e = 0; e < patch.cableCount; ++e)
			if (to[e] == order[n] && backward[to[e]])
				backward[from[e]] = true;

	candidate.~Plan();
	new (&candidate) Plan{};
	auto route = [&](int node) {
		if (node < 0) return TailRoute::Absent;
		if (!backward[node]) return TailRoute::Hidden;
		return fed[node] ? TailRoute::Fed : TailRoute::Draining;
	};
	candidate.delayRoute = route(delay);
	candidate.modRoute = route(modfx);
	candidate.stutterRoute = route(stutter);
	int audioCableCount = 0;
	for (int e = 0; e < patch.cableCount; ++e)
		if (patch.cables[e].from.port != Port::ControlOutput) ++audioCableCount;
	candidate.explicitReverb = reverbBus >= 0;
	candidate.explicitPreFX = saturation >= 0 || filters >= 0 || bitReduction >= 0;
	candidate.explicitLevelPan = levelPan >= 0;
	candidate.explicitCompressor = compressor >= 0;
	candidate.explicitRecorder = recorder >= 0;
	std::array<std::array<uint8_t, 2>, kMaxModules> buffers{};
	std::array<std::array<uint8_t, 2>, kMaxModules> remainingReaders{};
	for (auto& pair : buffers)
		pair = {kNoBuffer, kNoBuffer};
	for (int e = 0; e < patch.cableCount; ++e) {
		if (patch.cables[e].from.port == Port::ControlOutput) continue;
		if (!forward[from[e]] || !backward[from[e]] || !backward[to[e]]) continue;
		const int port = isWetPort(patch.cables[e].from.port) ? 1 : 0;
		++remainingReaders[from[e]][port];
	}
	if (bufferLimit == 0)
		return Error::BufferCapacity;
	candidate.buffers = 1;
	buffers[input][0] = 0;
	std::array<bool, kMaxBuffers> inUse{};
	inUse[0] = true; // The source audio is immutable until Finish.
	auto allocate = [&]() -> uint8_t {
		for (uint8_t slot = 1; slot < candidate.buffers; ++slot) {
			if (!inUse[slot]) { inUse[slot] = true; return slot; }
		}
		if (candidate.buffers >= bufferLimit) return kNoBuffer;
		const uint8_t slot = candidate.buffers++;
		inUse[slot] = true;
		return slot;
	};
	auto release = [&](uint8_t slot) { if (slot != 0 && slot != kNoBuffer) inUse[slot] = false; };
	auto emit = [&](Instruction instruction) -> bool {
		if (candidate.count == kMaxInstructions)
			return false;
		candidate.instructions[candidate.count++] = instruction;
		return true;
	};
	for (int n = 0; n < patch.moduleCount; ++n) {
		const int node = order[n];
		// OUT and Recorder must consume a cleared sum even without a path from IN.
		// Skipping OUT would leave the original track audio in the render buffer.
		if ((!forward[node] && node != recorder && node != output) || !backward[node] || node == input)
			continue;
		if (patch.modules[node].type == ModuleType::Value) {
			candidate.hasControl = true;
			const int32_t level = (int64_t{INT32_MAX} * patch.modules[node].valuePercent) / 100;
			if (!emit({.op = Op::Constant, .input = static_cast<uint8_t>(node), .gainQ27 = level}))
				return Error::InstructionCapacity;
			continue;
		}
		if (patch.modules[node].type == ModuleType::Lfo) {
			candidate.hasControl = true;
			candidate.lfoRates[node] = patch.modules[node].lfoRate;
			candidate.lfoShapes[node] = patch.modules[node].lfoShape;
			if (!emit({.op = Op::Lfo, .input = static_cast<uint8_t>(node), .moduleId = patch.modules[node].id,
			           .gainQ27 = static_cast<int32_t>(patch.modules[node].runtimeIdentity)}))
				return Error::InstructionCapacity;
			continue;
		}
		const uint8_t sum = allocate();
		if (sum == kNoBuffer)
			return Error::BufferCapacity;
		if (!emit({.op = Op::Clear, .output = sum}))
			return Error::InstructionCapacity;
		// Sort incoming edges by stable source ID and port, independent of user layout and insertion order.
		std::array<bool, kMaxCables> emitted{};
		for (;;) {
			int best = -1;
			for (int e = 0; e < patch.cableCount; ++e) {
				if (patch.cables[e].from.port == Port::ControlOutput || emitted[e] || to[e] != node || !forward[from[e]] || !backward[from[e]])
					continue;
				if (best < 0 || patch.cables[e].from.module < patch.cables[best].from.module
				    || (patch.cables[e].from.module == patch.cables[best].from.module
				        && (patch.cables[e].from.port < patch.cables[best].from.port
				            || (patch.cables[e].from.port == patch.cables[best].from.port
				                && patch.cables[e].to.port < patch.cables[best].to.port))))
					best = e;
			}
			if (best < 0)
				break;
			emitted[best] = true;
			const auto& edge = patch.cables[best];
			const int port = isWetPort(edge.from.port) ? 1 : 0;
			++candidate.reads[buffers[from[best]][port]];
			if (!emit({.op = Op::Add,
			           .input = buffers[from[best]][port],
			           .output = sum,
			           .source = edge.from,
			           .destination = edge.to,
			           .muted = edge.muted,
			           .gainQ27 = edge.gainMilliDb == 0 ? (1 << 27) :
			               static_cast<int32_t>(std::lround(std::pow(10.0, edge.gainMilliDb / 20000.0) * (1 << 27)))}))
				return Error::InstructionCapacity;
			// Allocation resumes only after every Add in this sum has been emitted.
			// Thus even an input read by multiple cables stays live for the complete sum.
			if (--remainingReaders[from[best]][port] == 0) release(buffers[from[best]][port]);
		}
		for (int e = 0; e < patch.cableCount; ++e) {
			if (to[e] != node || patch.cables[e].from.port != Port::ControlOutput) continue;
			const auto& edge = patch.cables[e];
			if (!emit({.op = Op::ControlAdd, .input = from[e], .destination = edge.to, .muted = edge.muted, .gainQ27 = edge.gainMilliDb}))
				return Error::InstructionCapacity;
		}
		++candidate.reads[sum];
		if (node == reverbBus || node == recorder) {
			if (!emit({.op = node == recorder ? Op::Recorder : Op::ReverbBus, .input = sum, .moduleId = patch.modules[node].id}))
				return Error::InstructionCapacity;
			release(sum);
			continue;
		}
		if (node == output) {
			if (!emit({.op = Op::Finish, .input = sum}))
				return Error::InstructionCapacity;
			release(sum);
			continue;
		}
		const uint8_t result = allocate();
		if (result == kNoBuffer)
			return Error::BufferCapacity;
		buffers[node][0] = result;
		if (node == delay) {
			const uint8_t wet = allocate();
			if (wet == kNoBuffer)
				return Error::BufferCapacity;
			buffers[node][1] = wet;
			if (!emit(
			        {.op = Op::Delay, .input = sum, .output = result, .wet = wet, .moduleId = patch.modules[node].id}))
				return Error::InstructionCapacity;
			if (!remainingReaders[node][1]) release(wet);
		}
		else if (node == modfx) {
			uint8_t wet = kNoBuffer;
			if (remainingReaders[node][1]) {
				wet = allocate();
				if (wet == kNoBuffer) return Error::BufferCapacity;
				buffers[node][1] = wet;
			}
			if (!emit({.op = Op::ModFX, .input = sum, .output = result, .wet = wet,
			           .moduleId = patch.modules[node].id})) return Error::InstructionCapacity;
		}
		else if (!emit({.op = node == levelPan ? Op::LevelPan : node == compressor ? Op::Compressor
		                                     : node == stutter ? Op::Stutter : node == saturation ? Op::Saturation
		                                     : node == filters ? Op::Filters : node == bitReduction ? Op::BitReduction
		                                     : node == reverbSend ? Op::ReverbSend : Op::Equalize,
		                .input = sum, .output = result, .moduleId = patch.modules[node].id}))
			return Error::InstructionCapacity;
		release(sum);
		if (!remainingReaders[node][0]) release(result);
	}
	// Default recognition ignores layout and cable order, but not cable gain or mute.
	if (equalizer >= 0 && delay >= 0 && stutter < 0 && modfx < 0 && reverbBus < 0 && !candidate.explicitPreFX && patch.cableCount == 3) {
		bool a = false, b = false, c = false;
		for (int e = 0; e < patch.cableCount; ++e) {
			const auto& edge = patch.cables[e];
			if (edge.muted || edge.gainMilliDb != 0)
				continue;
			a |= from[e] == input && to[e] == equalizer && edge.from.port == Port::Output;
			b |= from[e] == equalizer && to[e] == delay && edge.from.port == Port::Output;
			c |= from[e] == delay && to[e] == output && edge.from.port == Port::DelayMix;
		}
		candidate.defaultRoute = a && b && c;
	}
	else if (equalizer >= 0 && delay >= 0 && stutter < 0 && modfx < 0 && reverbBus < 0 && !candidate.explicitPreFX && patch.cableCount == 6) {
		uint8_t links = 0;
		for (int e = 0; e < patch.cableCount; ++e) {
			const auto& edge = patch.cables[e];
			const int link = canonicalMonoLink(edge.from, edge.to);
			if (link >= 0 && !edge.muted && edge.gainMilliDb == 0) links |= 1u << link;
		}
		candidate.defaultRoute = links == 0x3f;
	}
	// The fixed pipeline applies Mod FX gain after the recorder tap. Preserve
	// that behavior only for its exact serial, unity-wired audio path.
	if (modfx >= 0 && equalizer >= 0 && delay >= 0 && reverbBus < 0 && !candidate.explicitPreFX && (audioCableCount == 8 || audioCableCount == 10)) {
		uint16_t links = 0;
		for (int i = 0; i < patch.cableCount; ++i) {
			const auto& edge = patch.cables[i];
			if (edge.from.port == Port::ControlOutput) continue;
			if (edge.muted || edge.gainMilliDb != 0) continue;
			if (edge.from == Endpoint{kInputId, Port::LeftOutput} && edge.to == Endpoint{kModFxId, Port::LeftInput}) links |= 1u << 0;
			if (edge.from == Endpoint{kInputId, Port::RightOutput} && edge.to == Endpoint{kModFxId, Port::RightInput}) links |= 1u << 1;
			if (edge.from == Endpoint{kModFxId, Port::LeftOutput} && edge.to == Endpoint{kEqualizerId, Port::LeftInput}) links |= 1u << 2;
			if (edge.from == Endpoint{kModFxId, Port::RightOutput} && edge.to == Endpoint{kEqualizerId, Port::RightInput}) links |= 1u << 3;
			if (edge.from == Endpoint{kEqualizerId, Port::LeftOutput} && edge.to == Endpoint{kDelayId, Port::LeftInput}) links |= 1u << 4;
			if (edge.from == Endpoint{kEqualizerId, Port::RightOutput} && edge.to == Endpoint{kDelayId, Port::RightInput}) links |= 1u << 5;
			const uint16_t target = audioCableCount == 8 ? kOutputId : kStutterId;
			if (edge.from == Endpoint{kDelayId, Port::DelayMixLeft} && edge.to == Endpoint{target, Port::LeftInput}) links |= 1u << 6;
			if (edge.from == Endpoint{kDelayId, Port::DelayMixRight} && edge.to == Endpoint{target, Port::RightInput}) links |= 1u << 7;
			if (edge.from == Endpoint{kStutterId, Port::LeftOutput} && edge.to == Endpoint{kOutputId, Port::LeftInput}) links |= 1u << 8;
			if (edge.from == Endpoint{kStutterId, Port::RightOutput} && edge.to == Endpoint{kOutputId, Port::RightInput}) links |= 1u << 9;
		}
		candidate.legacyModFxAtInput = links == (audioCableCount == 8 ? 0xff : 0x3ff);
	}
	// Preserve the fixed pre-FX gain placement and nonlinear processing only
	// for its unity serial input chain. Output trim is applied inside the graph.
	const bool soundChain = saturation < 0 && filters < 0 && bitReduction >= 0 && modfx >= 0 && stutter >= 0;
	const bool audioChain = saturation >= 0 && filters >= 0 && bitReduction >= 0;
	if ((audioChain || soundChain) && equalizer >= 0 && delay >= 0
	    && (reverbBus < 0 || reverbSend >= 0)) {
		std::array<uint16_t, 11> chain{};
		int nodes = 0;
		chain[nodes++] = kInputId;
		if (audioChain) { chain[nodes++] = kSaturationId; chain[nodes++] = kFiltersId; }
		chain[nodes++] = kBitReductionId;
		if (modfx >= 0) chain[nodes++] = kModFxId;
		chain[nodes++] = kEqualizerId;
		chain[nodes++] = kDelayId;
		if (stutter >= 0) chain[nodes++] = kStutterId;
		const uint16_t reverbSource = chain[nodes - 1];
		const bool hasOutputStages = levelPan >= 0 && compressor >= 0;
		if (hasOutputStages) { chain[nodes++] = kLevelPanId; chain[nodes++] = kCompressorId; }
		chain[nodes++] = kOutputId;
		const int edges = nodes - 1;
		bool grainCable = false;
		for (int e = 0; e < patch.cableCount; ++e)
			grainCable |= patch.cables[e].from == Endpoint{kModFxId, Port::GrainReverb}
			              && patch.cables[e].to == Endpoint{kReverbBusId, Port::MonoInput};
		const int sendEdges = (reverbBus >= 0 ? 3 + grainCable : 0) + (recorder >= 0 ? 2 : 0);
		const bool stereo = audioCableCount == edges + sendEdges;
		const bool mono = audioCableCount == edges * 2 + sendEdges;
		uint32_t links = 0;
		uint8_t sendLinks = 0;
		uint8_t recorderLinks = 0;
		for (int e = 0; (stereo || mono) && e < patch.cableCount; ++e) {
			const auto& edge = patch.cables[e];
			if (edge.from.port == Port::ControlOutput) continue;
			if (recorder >= 0 && !edge.muted && edge.gainMilliDb == 0) {
				const auto sourceId = soundChain && hasOutputStages ? kCompressorId : reverbSource;
				if (edge.from == Endpoint{sourceId, sourceId == kDelayId ? Port::DelayMixLeft : Port::LeftOutput} && edge.to == Endpoint{kRecorderId, Port::LeftInput}) recorderLinks |= 1;
				if (edge.from == Endpoint{sourceId, sourceId == kDelayId ? Port::DelayMixRight : Port::RightOutput} && edge.to == Endpoint{kRecorderId, Port::RightInput}) recorderLinks |= 2;
			}
			if (reverbBus >= 0) {
				const uint16_t sourceId = reverbSource;
				const Port left = sourceId == kDelayId ? Port::DelayMixLeft : Port::LeftOutput;
				const Port right = sourceId == kDelayId ? Port::DelayMixRight : Port::RightOutput;
				if (edge.from == Endpoint{sourceId, left} && edge.to == Endpoint{kReverbSendId, Port::LeftInput}) sendLinks |= 1;
				if (edge.from == Endpoint{sourceId, right} && edge.to == Endpoint{kReverbSendId, Port::RightInput}) sendLinks |= 2;
				if (edge.from == Endpoint{kReverbSendId, Port::MonoOutput} && edge.to == Endpoint{kReverbBusId, Port::MonoInput}) sendLinks |= 4;
				if (edge.from == Endpoint{kModFxId, Port::GrainReverb} && edge.to == Endpoint{kReverbBusId, Port::MonoInput}) sendLinks |= 8;
			}
			// A fader input trim is downstream of the time-based effects. Changing it must
			// not change the gain or filter compensation of audio entering Stutter.
			const bool faderTrim = hasOutputStages && edge.to.module == kLevelPanId;
			if (!faderTrim && (edge.muted || edge.gainMilliDb != 0)) continue;
			for (int i = 0; i < edges; ++i) {
				if (edge.from.module != chain[i] || edge.to.module != chain[i + 1]) continue;
				if (stereo) {
					const Port source = chain[i] == kDelayId ? Port::DelayMix : Port::Output;
					if (edge.from.port == source && edge.to.port == Port::Input) links |= 1u << i;
				}
				else for (int channel = 0; channel < 2; ++channel) {
					const Port source = chain[i] == kDelayId ? (channel ? Port::DelayMixRight : Port::DelayMixLeft)
					                            : (channel ? Port::RightOutput : Port::LeftOutput);
					const Port destination = channel ? Port::RightInput : Port::LeftInput;
					if (edge.from.port == source && edge.to.port == destination) links |= 1u << (2 * i + channel);
				}
			}
		}
		const unsigned requiredLinks = stereo ? edges : edges * 2;
		const bool exact = (stereo || mono) && links == ((1u << requiredLinks) - 1)
		                   && (reverbBus < 0 || sendLinks == (grainCable ? 15 : 7));
		candidate.legacySoundAtInput = exact && soundChain;
		candidate.legacyOutputStages = exact && hasOutputStages && (recorder < 0 || recorderLinks == 3);
		candidate.legacyPreFXAtInput = exact && audioChain && (reverbBus < 0 || modfx < 0);
		candidate.legacyPreFXWithBusModFX = exact && audioChain && reverbBus >= 0 && modfx >= 0;
		if (candidate.legacyPreFXAtInput && modfx >= 0) candidate.legacyModFxAtInput = true;
	}
	return Error::None;
}
Error compile(const Patch& patch, Plan& out, uint8_t bufferLimit) {
	Plan candidate{};
	if (auto error = compileInto(patch, candidate, bufferLimit); error != Error::None) return error;
	out = candidate;
	return Error::None;
}
} // namespace deluge::fx_routing
