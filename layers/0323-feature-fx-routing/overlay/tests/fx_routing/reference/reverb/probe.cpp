#include "dsp/reverb/reverb.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <memory>

using deluge::dsp::Reverb;
constexpr size_t block = 64;
constexpr int32_t level = 1 << 24;

static bool any(const std::array<StereoSample, block>& samples) {
	for (auto s : samples) if (s.l || s.r) return true;
	return false;
}

int main() {
	std::printf("Host sizes: Reverb=%zu Freeverb=%zu Mutable=%zu Digital=%zu\n", sizeof(Reverb),
	            sizeof(deluge::dsp::reverb::Freeverb), sizeof(deluge::dsp::reverb::Mutable),
	            sizeof(deluge::dsp::reverb::Digital));
	for (auto model : {Reverb::Model::FREEVERB, Reverb::Model::MUTABLE, Reverb::Model::DIGITAL}) {
		auto a = std::make_unique<Reverb>();
		auto b = std::make_unique<Reverb>();
		auto c = std::make_unique<Reverb>();
		a->setModel(model); b->setModel(model); c->setModel(model);
		a->setLPF(1.0f); b->setLPF(1.0f); c->setLPF(1.0f);
		a->setPanLevels(INT32_MAX, INT32_MAX); b->setPanLevels(INT32_MAX, INT32_MAX);
		c->setPanLevels(INT32_MAX, INT32_MAX);
		bool wet = false, tail = false, silentPeer = true, inputMutated = false;
		for (int n = 0; n < 512; ++n) {
			std::array<int32_t, block> input{}, inputB{}, inputC{};
			std::array<StereoSample, block> output{}, outputB{}, outputC{};
			if (n == 0) input[0] = inputC[0] = level;
			for (auto& sample : outputC) sample = {1024, -1024};
			const auto before = input;
			a->process(input, output);
			b->process(inputB, outputB);
			c->process(inputC, outputC);
			for (size_t i = 0; i < block; ++i) {
				assert(static_cast<int64_t>(output[i].l) + 1024 == outputC[i].l);
				assert(static_cast<int64_t>(output[i].r) - 1024 == outputC[i].r);
			}
			inputMutated |= before != input;
			wet |= any(output);
			tail |= n > 64 && any(output);
			silentPeer &= !any(outputB);
		}
		std::printf("Model %d observations: wet=%d tail=%d silent-peer=%d\n", static_cast<int>(model), wet, tail, silentPeer);
		assert(wet && tail && silentPeer);
		assert(inputMutated == (model == Reverb::Model::FREEVERB));
		a->clear();
		bool silenceAfterClear = true;
		for (int n = 0; n < 128; ++n) {
			std::array<int32_t, block> input{};
			std::array<StereoSample, block> output{};
			if (n == 0) input[0] = level;
			a->process(input, output);
			silenceAfterClear &= !any(output);
		}
		assert(silenceAfterClear); // clear reconstructs the model; its output gains return to zero.
		a->clear();
		a->setPanLevels(INT32_MAX, INT32_MAX);
		std::array<int32_t, block> zero{};
		std::array<StereoSample, block> cleared{};
		a->process(zero, cleared);
		assert(!any(cleared));
		std::printf("Model %d: independent tail, input mutation=%d and clear/pan reset passed\n", static_cast<int>(model), inputMutated);
	}
}
