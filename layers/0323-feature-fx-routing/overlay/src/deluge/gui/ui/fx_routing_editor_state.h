// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>

#include "model/fx_routing/routing_state.h"
#include "model/fx_routing/control_identity.h"

namespace deluge::gui::fx_routing {

// Edits stay local until the track accepts them. Keep one snapshot for failed publication.
class EditorState {
public:
	using Patch = deluge::fx_routing::Patch;
	using Plan = deluge::fx_routing::Plan;
	using Endpoint = deluge::fx_routing::Endpoint;
	using Error = deluge::fx_routing::Error;
	using RoutingState = deluge::fx_routing::RoutingState;
	using Domain = RoutingState::Domain;

	enum class Result { None, EndpointSelected, CableSelected, Changed, Rejected };

	bool open(const Patch& patch, Domain domain = Domain::Audio) {
		if (!RoutingState::supportsPatch(domain, patch)) return false;
		if (deluge::fx_routing::compileInto(patch, workPlan_) != Error::None) return false;
		// Combined stereo cables have no single pad in this editor. Never display them as mono.
		for (uint8_t i = 0; i < patch.cableCount; ++i)
			if (!deluge::fx_routing::isMonoPort(patch.cables[i].from.port)
			    && patch.cables[i].from.port != deluge::fx_routing::Port::ControlOutput) return false;
		draft_ = patch;
		domain_ = domain;
		validPlan_ = workPlan_;
		canRollback_ = false;
		cancelGesture();
		selectedCable_ = -1;
		return true;
	}

	const Patch& draft() const { return draft_; }
	const Patch& lastValidPatch() const { return draft_; }
	const Plan& lastValidPlan() const { return validPlan_; }
	int selectedCable() const { return selectedCable_; }
	Error lastError() const { return error_; }
	static bool samePatch(const Patch& a, const Patch& b) {
		if (a.moduleCount != b.moduleCount || a.cableCount != b.cableCount) return false;
		for (int i = 0; i < a.moduleCount; ++i) {
			const auto& x = a.modules[i]; const auto& y = b.modules[i];
			if (x.id != y.id || x.type != y.type || x.page != y.page || x.column != y.column || x.row != y.row
			    || x.color != y.color || x.runtimeIdentity != y.runtimeIdentity
			    || x.valuePercent != y.valuePercent || x.lfoRate != y.lfoRate || x.lfoShape != y.lfoShape)
				return false;
		}
		for (int i = 0; i < a.cableCount; ++i) {
			const auto& x = a.cables[i]; const auto& y = b.cables[i];
			if (!(x.from == y.from) || !(x.to == y.to) || x.gainMilliDb != y.gainMilliDb || x.muted != y.muted)
				return false;
		}
		return true;
	}
	bool gestureActive() const { return held_ || paired_; }
	Endpoint heldEndpoint() const { return heldEndpoint_; }
	bool isPeer(Endpoint origin, Endpoint point) const {
		for (int i = 0; i < draft_.cableCount; ++i) {
			const auto& cable = draft_.cables[i];
			if ((cable.from == origin && cable.to == point) || (cable.to == origin && cable.from == point))
				return true;
		}
		return false;
	}
	bool isPeerOfHeld(Endpoint point) const { return isPeer(heldEndpoint_, point); }
	void clearSelection() { selectedCable_ = -1; }
	bool selectCable(int index) {
		if (index < 0 || index >= draft_.cableCount) return false;
		selectedCable_ = index;
		return true;
	}
	bool rollbackLastEdit() {
		if (!canRollback_) return false;
		draft_ = rollbackDraft_;
		validPlan_ = rollbackPlan_;
		selectedCable_ = rollbackSelected_;
		canRollback_ = false;
		return true;
	}
	Result replacePatch(Patch patch) {
		// Presets have no live oscillator identities. Assign them before validating the draft.
		if (!deluge::fx_routing::assignControlIdentities(patch)) {
			error_ = Error::Capacity;
			return Result::Rejected;
		}
		auto result = accept(patch);
		if (result == Result::Changed) { selectedCable_ = -1; cancelGesture(); }
		return result;
	}
	bool hasModule(uint16_t id) const {
		for (int i = 0; i < draft_.moduleCount; ++i) if (draft_.modules[i].id == id) return true;
		return false;
	}
	const deluge::fx_routing::Module* findModule(uint16_t id) const {
		for (int i = 0; i < draft_.moduleCount; ++i) if (draft_.modules[i].id == id) return &draft_.modules[i];
		return nullptr;
	}
	Result setModuleColor(uint16_t id, uint8_t color) {
		if (color > 8 || !findModule(id)) { error_ = Error::InvalidModule; return Result::Rejected; }
		Patch next = draft_;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == id) {
			if (next.modules[i].color == color) return Result::None;
			next.modules[i].color = color;
		}
		return accept(next);
	}
	// The caller provides a unique transient identity. A new
	// instance is distinct from the persistent graph ID even when that ID is reused.
	bool canAddControlLfo(uint16_t id, uint8_t x, uint8_t y, uint8_t page) const {
		using namespace deluge::fx_routing;
		if (id < 256 || hasModule(id) || draft_.moduleCount == kMaxModules || y >= 8 || x + 1 > 16
		    || !RoutingState::supportsModule(domain_, ModuleType::Lfo)) return false;
		for (int i = 0; i < draft_.moduleCount; ++i) {
			const auto& other = draft_.modules[i];
			if (other.page == page && other.row == y && x < other.column + moduleWidth(other.type) && other.column < x + 1) return false;
		}
		return true;
	}
	Result addControlLfo(uint16_t id, uint32_t identity, uint8_t x, uint8_t y, uint8_t page,
	                     bool constant = false) {
		using namespace deluge::fx_routing;
		if (!identity || !canAddControlLfo(id, x, y, page)) { error_ = Error::InvalidModule; return Result::Rejected; }
		Patch next = draft_;
		next.modules[next.moduleCount++] = {.id = id, .type = constant ? ModuleType::Value : ModuleType::Lfo, .page = page, .column = x,
		                                    .row = y, .runtimeIdentity = identity};
		return accept(next);
	}
	Result configureControlLfo(uint16_t id, uint32_t rate, uint8_t shape) {
		using namespace deluge::fx_routing;
		Patch next = draft_;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == id && next.modules[i].type == ModuleType::Lfo) {
			if (rate > INT32_MAX || shape > 3) { error_ = Error::InvalidModule; return Result::Rejected; }
			if (next.modules[i].lfoRate == rate && next.modules[i].lfoShape == shape) return Result::None;
			next.modules[i].lfoRate = rate; next.modules[i].lfoShape = shape; return accept(next);
		}
		error_ = Error::MissingEndpoint; return Result::Rejected;
	}
	Result configureValue(uint16_t id, int value) {
		using namespace deluge::fx_routing;
		Patch next = draft_;
		for (auto& module : next.modules) {
			if (module.id != id || module.type != ModuleType::Value) continue;
			value = std::clamp(value, -100, 100);
			if (module.valuePercent == value) return Result::None;
			module.valuePercent = value;
			return accept(next);
		}
		error_ = Error::MissingEndpoint;
		return Result::Rejected;
	}
	Result replaceControlLfo(uint16_t id, uint32_t newIdentity, bool constant = false) {
		using namespace deluge::fx_routing;
		if (!newIdentity) { error_ = Error::InvalidModule; return Result::Rejected; }
		Patch next = draft_;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == id && isControlSource(next.modules[i].type)) {
			if (next.modules[i].runtimeIdentity == newIdentity) { error_ = Error::InvalidModule; return Result::Rejected; }
			next.modules[i].runtimeIdentity = newIdentity;
			next.modules[i].type = constant ? ModuleType::Value : ModuleType::Lfo;
			next.modules[i].valuePercent = 0;
			next.modules[i].lfoRate = 0x00100000; next.modules[i].lfoShape = 1;
			return accept(next);
		}
		error_ = Error::MissingEndpoint; return Result::Rejected;
	}
	bool canReplaceModule(uint16_t oldId, uint16_t newId) const {
		using namespace deluge::fx_routing;
		const auto* old = findModule(oldId);
		if (!old || !isProcessorId(oldId) || !isProcessorId(newId) || (newId != oldId && hasModule(newId))) return false;
		const auto type = processorType(newId);
		if (!RoutingState::supportsModule(domain_, type)) return false;
		const int width = moduleWidth(type);
		if (old->column + width > 16) return false;
		for (int i = 0; i < draft_.moduleCount; ++i) {
			const auto& other = draft_.modules[i];
			if (other.id != oldId && other.page == old->page && other.row == old->row
			    && old->column < other.column + moduleWidth(other.type) && other.column < old->column + width) return false;
		}
		for (int i = 0; i < draft_.cableCount; ++i) {
			const auto& cable = draft_.cables[i];
			if (newId == oldId) continue;
			const bool connected = cable.from.module == oldId || cable.to.module == oldId;
			if (connected && (oldId == kReverbSendId || oldId == kReverbBusId
			                  || oldId == kRecorderId || newId == kReverbSendId || newId == kReverbBusId
			                  || newId == kRecorderId)) return false;
			if (cable.from.module == oldId && (cable.from.port == Port::GrainReverb
			    || (newId != kDelayId && isWetPort(cable.from.port)))) return false;
		}
		return true;
	}
	Result replaceModule(uint16_t oldId, uint16_t newId) {
		using namespace deluge::fx_routing;
		if (!canReplaceModule(oldId, newId)) { error_ = Error::InvalidPort; return Result::Rejected; }
		if (oldId == newId) return Result::None;
		Patch next = draft_;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == oldId) {
			next.modules[i].id = newId;
			next.modules[i].type = processorType(newId);
		}
		for (int i = 0; i < next.cableCount; ++i) {
			auto& cable = next.cables[i];
			if (cable.from.module == oldId) {
				cable.from.module = newId;
				const bool right = isRightPort(cable.from.port);
				cable.from.port = newId == kDelayId ? (right ? Port::DelayMixRight : Port::DelayMixLeft)
				                                      : (right ? Port::RightOutput : Port::LeftOutput);
			}
			if (cable.to.module == oldId) cable.to.module = newId;
		}
		const auto result = accept(next);
		if (result != Result::Rejected) { selectedCable_ = -1; cancelGesture(); }
		return result;
	}
	bool canAddModule(uint16_t id, uint8_t x, uint8_t y, uint8_t page = 0) const {
		using namespace deluge::fx_routing;
		if (hasModule(id) || !isProcessorId(id) || draft_.moduleCount == kMaxModules) return false;
		const auto type = processorType(id);
		if (!RoutingState::supportsModule(domain_, type)) return false;
		const int width = moduleWidth(type);
		if (y >= 8 || x + width > 16) return false;
		for (int i = 0; i < draft_.moduleCount; ++i) {
			const auto& other = draft_.modules[i];
			if (other.page == page && other.row == y && x < other.column + moduleWidth(other.type)
			    && other.column < x + width) return false;
		}
		return true;
	}

	// Footprints include automatable parameter pads, which are not audio endpoints.
	bool endpointAt(uint8_t x, uint8_t y, Endpoint& out, uint8_t page = 0) const {
		using namespace deluge::fx_routing;
		for (int i = 0; i < draft_.moduleCount; ++i) {
			const auto& module = draft_.modules[i];
			if (module.page != page || module.row != y || x < module.column) continue;
			const auto dx = x - module.column;
			switch (module.type) {
			case ModuleType::Input:
				if (dx < 2) { out = {module.id, dx == 0 ? Port::LeftOutput : Port::RightOutput}; return true; }
				break;
			case ModuleType::Output:
			case ModuleType::Recorder:
				if (dx < 2) { out = {module.id, dx == 0 ? Port::LeftInput : Port::RightInput}; return true; }
				break;
			case ModuleType::Equalizer:
				if (dx >= 2 && dx <= 5) {
					constexpr Port targets[] = {Port::EqualizerBass, Port::EqualizerBassFreq,
					                            Port::EqualizerTreble, Port::EqualizerTrebleFreq};
					out = {module.id, targets[dx - 2]};
					return true;
				}
				if (dx < 2 || dx == 6 || dx == 7) {
					out = {module.id, dx == 0 ? Port::LeftInput : dx == 1 ? Port::RightInput
					                        : dx == 6 ? Port::LeftOutput : Port::RightOutput}; return true;
				}
				break;
			case ModuleType::ModFX:
				if (dx < 2 || dx == 6 || dx == 7 || dx == 8) {
					out = {module.id, dx == 0 ? Port::LeftInput : dx == 1 ? Port::RightInput
					                        : dx == 6 ? Port::LeftOutput : dx == 7 ? Port::RightOutput : Port::GrainReverb};
					return true;
				}
				break;
			case ModuleType::Delay:
				if (dx < 2 || (dx >= 4 && dx < 8)) {
					const Port ports[] = {Port::LeftInput, Port::RightInput, Port::DelayMixLeft,
					                      Port::DelayMixRight, Port::DelayWetLeft, Port::DelayWetRight};
					out = {module.id, ports[dx < 2 ? dx : dx - 2]};
					return true;
				}
				break;
			case ModuleType::Stutter:
				if (dx < 2 || dx == 3 || dx == 4) {
					out = {module.id, dx == 0 ? Port::LeftInput : dx == 1 ? Port::RightInput
					                        : dx == 3 ? Port::LeftOutput : Port::RightOutput};
					return true;
				}
				break;
			case ModuleType::ReverbSend:
				if (dx == 2) { out = {module.id, Port::ReverbAmount}; return true; }
				if (dx < 2 || dx == 3) {
					out = {module.id, dx == 0 ? Port::LeftInput : dx == 1 ? Port::RightInput : Port::MonoOutput};
					return true;
				}
				break;
			case ModuleType::ReverbBus:
				if (dx == 0) { out = {module.id, Port::MonoInput}; return true; }
				break;
			case ModuleType::Value:
			case ModuleType::Lfo:
				if (dx == 0) { out = {module.id, Port::ControlOutput}; return true; }
				break;
			case ModuleType::LevelPan:
			case ModuleType::Compressor:
			case ModuleType::Saturation:
			case ModuleType::Filters:
			case ModuleType::BitReduction: {
				const auto width = moduleWidth(module.type);
				if (dx < 2 || dx == width - 2 || dx == width - 1) {
					out = {module.id, dx == 0 ? Port::LeftInput : dx == 1 ? Port::RightInput
					                        : dx == width - 2 ? Port::LeftOutput : Port::RightOutput};
					return true;
				}
				break;
			}
			}
		}
		return false;
	}

	Result press(uint8_t x, uint8_t y, uint8_t page = 0) {
		Endpoint endpoint{};
		if (!endpointAt(x, y, endpoint, page)) return Result::None;
		if (paired_) return Result::None;
		if (!held_) {
			selectedCable_ = -1;
			held_ = true; heldX_ = x; heldY_ = y; heldPage_ = page; heldEndpoint_ = endpoint;
			return Result::EndpointSelected;
		}
		if (heldX_ == x && heldY_ == y && heldPage_ == page) return Result::None;
		paired_ = true; pairX_ = x; pairY_ = y; pairPage_ = page;
		return connect(heldEndpoint_, endpoint);
	}

	void release(uint8_t x, uint8_t y, uint8_t page = 0) {
		if (held_ && heldX_ == x && heldY_ == y && heldPage_ == page) held_ = false;
		if (paired_ && pairX_ == x && pairY_ == y && pairPage_ == page) pairReleased_ = true;
		// Consume both releases. A new gesture may begin only after both pads lift.
		if (paired_ && !held_ && pairReleased_) cancelGesture();
	}

	void cancelGesture() { held_ = paired_ = pairReleased_ = false; }

	// A page change separates the two presses, so it cannot use the held-pad gesture.
	// Resolve both endpoints against the current draft before accepting the connection.
	Result connectAcrossPages(Endpoint from, Endpoint to) {
		return connectPending(from, to, false);
	}
	Result connectPending(Endpoint from, Endpoint to, bool allowSamePage) {
		int fromPage = -1, toPage = -1;
		bool fromExists = false, toExists = false;
		for (int i = 0; i < draft_.moduleCount; ++i) {
			const auto& module = draft_.modules[i];
			if (module.id != from.module && module.id != to.module) continue;
			for (uint8_t x = 0; x < 16; ++x) {
				Endpoint candidate{};
				if (!endpointAt(x, module.row, candidate, module.page)) continue;
				if (candidate == from) { fromExists = true; fromPage = module.page; }
				if (candidate == to) { toExists = true; toPage = module.page; }
			}
		}
		if (!fromExists || !toExists || (!allowSamePage && fromPage == toPage)) {
			error_ = deluge::fx_routing::Error::InvalidPort;
			return Result::Rejected;
		}
		return connect(from, to);
	}

	Result disconnect() {
		if (selectedCable_ < 0 || selectedCable_ >= draft_.cableCount) return Result::None;
		Patch next = draft_;
		for (int i = selectedCable_; i + 1 < next.cableCount; ++i) next.cables[i] = next.cables[i + 1];
		--next.cableCount;
		auto result = accept(next);
		if (result != Result::Rejected) selectedCable_ = -1;
		return result;
	}

	Result adjustGain(int steps) {
		if (selectedCable_ < 0 || selectedCable_ >= draft_.cableCount || steps == 0) return Result::None;
		Patch next = draft_;
		auto& cable = next.cables[selectedCable_];
		const bool control = cable.from.port == deluge::fx_routing::Port::ControlOutput;
		int64_t gain = static_cast<int64_t>(cable.gainMilliDb) + static_cast<int64_t>(steps) * (control ? 1 : 1000);
		if (gain < (control ? -100 : -120000)) gain = control ? -100 : -120000;
		if (gain > (control ? 100 : 24000)) gain = control ? 100 : 24000;
		if (gain == cable.gainMilliDb) return Result::None;
		cable.gainMilliDb = static_cast<int32_t>(gain);
		return accept(next);
	}

	Result toggleMute() {
		if (selectedCable_ < 0 || selectedCable_ >= draft_.cableCount) return Result::None;
		Patch next = draft_;
		next.cables[selectedCable_].muted = !next.cables[selectedCable_].muted;
		return accept(next);
	}

	Result insertSelected(uint16_t moduleId) {
		using namespace deluge::fx_routing;
		if (selectedCable_ < 0 || selectedCable_ >= draft_.cableCount) return Result::None;
		if (!isProcessorId(moduleId)) { error_ = Error::InvalidModule; return Result::Rejected; }
		if (draft_.cableCount == kMaxCables) { error_ = Error::Capacity; return Result::Rejected; }
		bool present = false;
		for (int i = 0; i < draft_.moduleCount; ++i) present |= draft_.modules[i].id == moduleId;
		if (!present) { error_ = Error::MissingEndpoint; return Result::Rejected; }
		for (int i = 0; i < draft_.cableCount; ++i) {
			if (draft_.cables[i].from.module == moduleId || draft_.cables[i].to.module == moduleId) {
				error_ = Error::DuplicateModule;
				return Result::Rejected;
			}
		}
		Patch next = draft_;
		const auto original = next.cables[selectedCable_];
		const bool mono = isMonoPort(original.from.port), right = isRightPort(original.from.port);
		const Port inputPort = !mono ? Port::Input : right ? Port::RightInput : Port::LeftInput;
		const Port outputPort = moduleId == kDelayId ? (!mono ? Port::DelayMix : right ? Port::DelayMixRight : Port::DelayMixLeft)
		                                             : (!mono ? Port::Output : right ? Port::RightOutput : Port::LeftOutput);
		next.cables[selectedCable_] = {original.from, {moduleId, inputPort}, 0, false};
		next.cables[next.cableCount++] = {{moduleId, outputPort},
		                                  original.to, original.gainMilliDb, original.muted};
		auto result = accept(next);
		if (result != Result::Rejected) selectedCable_ = next.cableCount - 1;
		return result;
	}

	Result bypassSelected() {
		using namespace deluge::fx_routing;
		if (selectedCable_ < 0 || selectedCable_ >= draft_.cableCount) return Result::None;
		const uint16_t module = draft_.cables[selectedCable_].from.module;
		if (!isProcessorId(module)) { error_ = Error::InvalidModule; return Result::Rejected; }
		int incoming = -1, outgoing = -1;
		for (int i = 0; i < draft_.cableCount; ++i) {
			if (draft_.cables[i].to.module == module) {
				if (incoming >= 0) { error_ = Error::DuplicateCable; return Result::Rejected; }
				incoming = i;
			}
			if (draft_.cables[i].from.module == module) {
				if (outgoing >= 0) { error_ = Error::DuplicateCable; return Result::Rejected; }
				outgoing = i;
			}
		}
		if (incoming < 0 || outgoing < 0) { error_ = Error::Incomplete; return Result::Rejected; }
		const auto in = draft_.cables[incoming], out = draft_.cables[outgoing];
		// Bypassing WET is not equivalent to bypassing the entire Delay.
		if (isWetPort(out.from.port)) { error_ = Error::InvalidPort; return Result::Rejected; }
		Patch next = draft_;
		next.cableCount = 0;
		for (int i = 0; i < draft_.cableCount; ++i)
			if (i != incoming && i != outgoing) next.cables[next.cableCount++] = draft_.cables[i];
		const int32_t gain = in.gainMilliDb + out.gainMilliDb;
		if (gain < -120000 || gain > 24000) { error_ = Error::InvalidGain; return Result::Rejected; }
		next.cables[next.cableCount++] = {in.from, out.to, gain, in.muted || out.muted};
		auto result = accept(next);
		if (result != Result::Rejected) selectedCable_ = next.cableCount - 1;
		return result;
	}

	Result moveModule(uint16_t id, uint8_t x, uint8_t y, uint8_t page = 0) {
		using namespace deluge::fx_routing;
		Patch next = draft_;
		int selected = -1;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == id) selected = i;
		if (selected < 0) { error_ = Error::MissingEndpoint; return Result::Rejected; }
		const int end = x + moduleWidth(next.modules[selected].type);
		if (y >= 8 || end > 16) { error_ = Error::Capacity; return Result::Rejected; }
		for (int i = 0; i < next.moduleCount; ++i) {
			const auto& other = next.modules[i];
			if (i != selected && other.page == page && other.row == y && x < other.column + moduleWidth(other.type)
			    && other.column < end) {
				error_ = Error::Capacity;
				return Result::Rejected;
			}
		}
		next.modules[selected].page = page;
		next.modules[selected].column = x;
		next.modules[selected].row = y;
		return accept(next);
	}

	Result addModule(uint16_t id, uint8_t x, uint8_t y, uint8_t page = 0) {
		using namespace deluge::fx_routing;
		if (hasModule(id)) { error_ = Error::DuplicateModule; return Result::Rejected; }
		if (!isProcessorId(id) || draft_.moduleCount == kMaxModules) {
			error_ = Error::Capacity; return Result::Rejected;
		}
		Patch next = draft_;
		const ModuleType type = processorType(id);
		if (!canAddModule(id, x, y, page)) { error_ = Error::Capacity; return Result::Rejected; }
		next.modules[next.moduleCount++] = {id, type, page, x, y};
		return accept(next);
	}

	Result removeModule(uint16_t id) {
		using namespace deluge::fx_routing;
		const auto* selectedModule = findModule(id);
		if (!isProcessorId(id) && (!selectedModule || !isControlSource(selectedModule->type))) {
			error_ = Error::InvalidModule; return Result::Rejected;
		}
		Patch next = draft_;
		int selected = -1;
		for (int i = 0; i < next.moduleCount; ++i) if (next.modules[i].id == id) selected = i;
		if (selected < 0) { error_ = Error::MissingEndpoint; return Result::Rejected; }
		for (int i = selected; i + 1 < next.moduleCount; ++i) next.modules[i] = next.modules[i + 1];
		--next.moduleCount;
		int count = 0;
		for (int i = 0; i < next.cableCount; ++i)
			if (next.cables[i].from.module != id && next.cables[i].to.module != id) next.cables[count++] = next.cables[i];
		next.cableCount = count;
		auto result = accept(next);
		if (result != Result::Rejected) selectedCable_ = -1;
		return result;
	}


private:
	Result connect(Endpoint a, Endpoint b) {
		using namespace deluge::fx_routing;
		const bool aInput = isInputPort(a.port) || isControlInput(a.port);
		const bool bInput = isInputPort(b.port) || isControlInput(b.port);
		if (aInput == bInput) { error_ = Error::InvalidPort; return Result::Rejected; }
		if (aInput) { auto tmp = a; a = b; b = tmp; }
		for (int i = 0; i < draft_.cableCount; ++i) {
			if (draft_.cables[i].from == a && draft_.cables[i].to == b) {
				selectedCable_ = i; return Result::CableSelected;
			}
		}
		if (draft_.cableCount >= kMaxCables) { error_ = Error::Capacity; return Result::Rejected; }
		Patch next = draft_;
		int existing = 0;
		for (int i = 0; i < next.cableCount; ++i) existing += next.cables[i].to == b;
		next.cables[next.cableCount++] = {a, b, a.port == Port::ControlOutput ? 100 : existing ? -12000 : 0, false};
		auto result = accept(next);
		if (result != Result::Rejected) selectedCable_ = next.cableCount - 1;
		return result;
	}

	Result accept(const Patch& next) {
		if (!RoutingState::supportsPatch(domain_, next)) { error_ = Error::InvalidModule; return Result::Rejected; }
		error_ = deluge::fx_routing::compileInto(next, workPlan_);
		if (error_ != Error::None) return Result::Rejected;
		rollbackDraft_ = draft_;
		rollbackPlan_ = validPlan_;
		rollbackSelected_ = selectedCable_;
		canRollback_ = true;
		draft_ = next;
		validPlan_ = workPlan_;
		return Result::Changed;
	}

	Domain domain_{Domain::Audio};
	Patch draft_{};
	Patch rollbackDraft_{};
	Plan validPlan_{}, workPlan_{};
	Plan rollbackPlan_{};
	Endpoint heldEndpoint_{};
	Error error_{Error::None};
	int selectedCable_ = -1;
	int rollbackSelected_ = -1;
	uint8_t heldX_{}, heldY_{}, heldPage_{}, pairX_{}, pairY_{}, pairPage_{};
	bool held_{}, paired_{}, pairReleased_{};
	bool canRollback_{};
};
} // namespace deluge::gui::fx_routing
