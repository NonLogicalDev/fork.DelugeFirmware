#include "dsp/delay/delay.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

struct Case { const char* name; bool analog, pingPong; SyncLevel sync; SyncType type; size_t referenceFrames; bool loop{}; bool automate{}; };
std::vector<StereoSample> render(Case test) {
	Delay delay{};
	delay.analog = test.analog;
	delay.pingPong = test.pingPong;
	delay.syncLevel = test.sync;
	delay.syncType = test.type;
	std::vector<StereoSample> result;
	constexpr size_t blockSize = 64, frames = 16384;
	for (size_t pos = 0; pos < frames; pos += blockSize) {
		std::array<StereoSample, blockSize> block{};
		// Asymmetric stereo burst followed by silence gives room for the tail.
		if (pos == 1024) {
			block[0] = {1 << 24, -(1 << 23)};
			block[7] = {-(1 << 22), 1 << 23};
		}
		if (test.loop && pos >= 1024 && pos < 4096) {
			for (size_t i = 0; i < blockSize; ++i) {
				int32_t phase = static_cast<int32_t>((pos + i) % 128) - 64;
				block[i] = {phase * 32768, -phase * 16384};
			}
		}
		Delay::State state{.doDelay = false, .userDelayRate = 536870912,
		                   .delayFeedbackAmount = 500000000, .analog_saturation = 5};
		if (test.automate) {
			state.userDelayRate += static_cast<int32_t>((pos / blockSize) % 64) * 1048576;
			state.delayFeedbackAmount += static_cast<int32_t>((pos / blockSize) % 32) * 2097152;
		}
		delay.setupWorkingState(state, 1u << 24, pos <= 1024 || (test.loop && pos < 4096));
		if (!state.doDelay) break;
		delay.process(block, state);
		result.insert(result.end(), block.begin(), block.end());
	}
	return result;
}
int main(int argc, char** argv) {
	if (argc != 2 && argc != 3) return 2;
	std::ifstream expected;
	if (argc == 3) {
		expected.open(argv[2], std::ios::binary);
		if (!expected) return 7;
	}
	const Case cases[] = {{"normal", false, false, SYNC_LEVEL_NONE, SYNC_TYPE_EVEN, 5312},
	                      {"pingpong", false, true, SYNC_LEVEL_NONE, SYNC_TYPE_EVEN, 5312},
	                      {"analog", true, false, SYNC_LEVEL_NONE, SYNC_TYPE_EVEN, 5312},
	                      {"synced", false, false, SYNC_LEVEL_8TH, SYNC_TYPE_EVEN, 3328},
	                      {"triplet", false, true, SYNC_LEVEL_8TH, SYNC_TYPE_TRIPLET, 2688},
	                      {"dotted", false, true, SYNC_LEVEL_8TH, SYNC_TYPE_DOTTED, 4480},
	                      {"loop", false, false, SYNC_LEVEL_NONE, SYNC_TYPE_EVEN, 8512, true},
	                      {"automated", false, false, SYNC_LEVEL_NONE, SYNC_TYPE_EVEN, 16384, true, true}};
	std::ofstream out(argv[1], std::ios::binary);
	for (auto test : cases) {
		auto first = render(test), second = render(test);
		if (first.size() != second.size()) return 3;
		if (expected.is_open() && first.size() != test.referenceFrames) {
			std::fprintf(stderr, "%s has %zu frames; reference has %zu\n", test.name, first.size(), test.referenceFrames);
			return 11;
		}
		size_t tailSamples = 0;
		for (size_t i = 0; i < first.size(); ++i) {
			if (first[i].l != second[i].l || first[i].r != second[i].r) {
				std::fprintf(stderr, "%s differs at frame %zu\n", test.name, i);
				return 4;
			}
			if (i >= (test.loop ? 4096u : 1088u) && (first[i].l != 0 || first[i].r != 0)) ++tailSamples;
			if (expected.is_open()) {
				StereoSample reference;
				if (!expected.read(reinterpret_cast<char*>(&reference), sizeof(reference))) {
					std::fprintf(stderr, "%s reference ends at frame %zu\n", test.name, i);
					return 8;
				}
				if (first[i].l != reference.l || first[i].r != reference.r) {
					std::fprintf(stderr, "%s differs from reference at frame %zu, channel %s\n", test.name, i,
					             first[i].l != reference.l ? "left" : "right");
					return 9;
				}
			}
		}
		if (!tailSamples) { std::fprintf(stderr, "%s produced no tail\n", test.name); return 6; }
		std::printf("%s: %zu frames, %zu nonzero tail frames\n", test.name, first.size(), tailSamples);
		out.write(reinterpret_cast<const char*>(first.data()), first.size() * sizeof(StereoSample));
	}
	if (expected.is_open() && expected.peek() != std::char_traits<char>::eof()) {
		std::fprintf(stderr, "reference has trailing samples\n");
		return 10;
	}
	return out ? 0 : 5;
}
