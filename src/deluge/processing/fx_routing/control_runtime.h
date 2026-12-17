// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "model/fx_routing/control_value.h"
#include "modulation/lfo.h"

namespace deluge::fx_routing {
class ControlRuntime {
public:
	void beginSegment(const Plan& plan) {
		offsets_.fill(0); values_.fill(0); ++epoch_;
		for (auto& slot : slots_) {
			slot.active = false;
			for (unsigned i = 0; i < plan.count; ++i) {
				const auto& op = plan.instructions[i];
				if (op.op == Op::Lfo && slot.id == op.moduleId && slot.identity == static_cast<uint32_t>(op.gainQ27)) slot.active = true;
			}
		}
	}
	bool render(uint8_t index, uint16_t id, uint32_t identity, uint32_t samples, uint32_t rate, uint8_t shape) {
		Slot* slot = nullptr;
		for (auto& s : slots_) if (s.id == id && s.identity == identity) { slot = &s; break; }
		if (!slot) for (auto& s : slots_) if (!s.id) { slot = &s; break; }
		if (!slot) for (auto& s : slots_) if (!s.active && (!slot || s.lastUsed < slot->lastUsed)) slot = &s;
		if (!slot || index >= values_.size() || shape > 3 || rate > INT32_MAX) return false;
		if (slot->id != id || slot->identity != identity) { *slot = Slot{}; slot->id = id; slot->identity = identity; }
		slot->active = true; slot->lastUsed = epoch_;
		values_[index] = slot->lfo.render(samples, static_cast<LFOType>(shape), rate);
		return true;
	}
	bool setConstant(uint8_t index, int32_t level) {
		if (index >= values_.size()) return false;
		values_[index] = level;
		return true;
	}
	bool add(uint8_t index, int32_t depth, Port target) {
		if (index >= values_.size() || !isControlInput(target) || depth < -100 || depth > 100) return false;
		// Keep opposite contributions additive even when an intermediate value exceeds the parameter range.
		offsets_[targetIndex(target)] += (static_cast<int64_t>(values_[index]) * depth) / 100;
		return true;
	}
	int32_t apply(int32_t base, Port target) const {
		const auto sum = offsets_[targetIndex(target)] + base;
		return static_cast<int32_t>(std::clamp<int64_t>(sum, INT32_MIN, INT32_MAX));
	}
private:
	static constexpr size_t targetIndex(Port target) {
		return static_cast<size_t>(target) - static_cast<size_t>(Port::EqualizerBass);
	}
	struct Slot { uint16_t id{}; uint32_t identity{}; uint64_t lastUsed{}; bool active{}; LFO lfo{}; };
	std::array<Slot, kMaxModules * 2> slots_{};
	std::array<int32_t, kMaxModules> values_{};
	std::array<int64_t, size_t(Port::ReverbAmount) - size_t(Port::EqualizerBass) + 1> offsets_{};
	uint64_t epoch_{};
};
}
