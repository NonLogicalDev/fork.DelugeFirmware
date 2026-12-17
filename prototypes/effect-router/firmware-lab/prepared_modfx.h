// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "definitions_cxx.hpp"
#include "dsp/stereo_sample.h"
#include <cstring>

class GranularProcessor;

namespace deluge::fx_routing {
// Never reuse a generation while an old plan or resource could still be read.
// Exhaustion is a failure, not a wrap to the legacy generation zero.
inline bool nextProcessorGeneration(uint32_t current, uint32_t& next) {
	if (current == UINT32_MAX) return false;
	next = current + 1;
	return true;
}
// Grain construction must include a checked GrainBuffer allocation; the
// current upstream GranularProcessor API does not provide that check.
struct ModFXResourceFactory {
	void* context{};
	void* (*allocate)(void*, size_t){};
	void (*release)(void*, void*){};
	GranularProcessor* (*createGrain)(void*){};
	bool (*grainReady)(void*, const GranularProcessor*){};
	void (*destroyGrain)(void*, GranularProcessor*){};
};
struct DetachedModFX {
	ModFXType type{ModFXType::NONE};
	StereoSample* buffer{};
	GranularProcessor* grain{};
};

class PreparedModFX {
public:
	explicit PreparedModFX(ModFXResourceFactory factory) : factory_(factory) {}
	PreparedModFX(const PreparedModFX&) = delete;
	PreparedModFX& operator=(const PreparedModFX&) = delete;
	~PreparedModFX() { reset(); }

	// This does not change the playing processor or its buffers. The caller
	// must perform it outside the audio callback and before reserving publish.
	bool prepare(ModFXType type) {
		reset();
		if (!factory_.allocate || !factory_.release || static_cast<unsigned>(type) >= kNumModFXTypes) return false;
		if (needsBuffer(type)) {
			buffer_ = static_cast<StereoSample*>(factory_.allocate(factory_.context, kModFXBufferSize * sizeof(StereoSample)));
			if (!buffer_) return false;
			std::memset(buffer_, 0, kModFXBufferSize * sizeof(StereoSample));
		}
		else if (type == ModFXType::GRAIN) {
			if (!factory_.createGrain || !factory_.grainReady || !factory_.destroyGrain) return false;
			grain_ = factory_.createGrain(factory_.context);
			if (!grain_ || !factory_.grainReady(factory_.context, grain_)) { reset(); return false; }
		}
		type_ = type;
		ready_ = true;
		return true;
	}
	void reset() {
		if (buffer_) factory_.release(factory_.context, buffer_);
		if (grain_) factory_.destroyGrain(factory_.context, grain_);
		buffer_ = nullptr; grain_ = nullptr; ready_ = false;
	}
	bool ready() const { return ready_; }
	ModFXType type() const { return type_; }
	StereoSample* buffer() const { return buffer_; }
	GranularProcessor* grain() const { return grain_; }

	// Call only after a separately verified no-fail owner handoff. Existing
	// resources remain the owner's responsibility until its render lease ends.
	bool take(DetachedModFX& out) {
		if (!ready_ || out.buffer || out.grain) return false;
		out = {type_, buffer_, grain_};
		buffer_ = nullptr; grain_ = nullptr; ready_ = false;
		return true;
	}

private:
	static bool needsBuffer(ModFXType type) {
		return type == ModFXType::FLANGER || type == ModFXType::CHORUS || type == ModFXType::CHORUS_STEREO
		       || type == ModFXType::WARBLE || type == ModFXType::DIMENSION;
	}
	ModFXResourceFactory factory_{};
	StereoSample* buffer_{};
	GranularProcessor* grain_{};
	ModFXType type_{ModFXType::NONE};
	bool ready_{};
};
} // namespace deluge::fx_routing
