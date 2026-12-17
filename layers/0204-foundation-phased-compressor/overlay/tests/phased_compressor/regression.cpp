#include "dsp/compressor/rms_feedback.h"
#include "util/functions.h"
#include <array>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>

using Block = std::array<StereoSample, SSI_TX_BUFFER_NUM_SAMPLES>;
int main() {
	functionsInit();
	uint64_t hash = 1469598103934665603ull;
	for (auto wet : {ONE_Q31, ONE_Q31 / 2}) for (auto length : {size_t{1}, size_t{13}, size_t{63}, size_t{64}, size_t{87}, size_t{128}}) {
		RMSFeedbackCompressor whole;
		whole.setThreshold(0x70000000);
		whole.setBlend(wet);
#ifdef PHASED
		RMSFeedbackCompressor split;
		split.setThreshold(0x70000000);
		split.setBlend(wet);
		RMSFeedbackCompressor::RenderWindow invalid{};
		assert(!split.beginWindow(invalid, 0, 1 << 27, 1 << 27, 1 << 27));
		assert(!split.beginWindow(invalid, SSI_TX_BUFFER_NUM_SAMPLES + 1, 1 << 27, 1 << 27, 1 << 27));
		assert(!split.finishWindow(invalid));
#endif
		for (unsigned block = 0; block < 25; ++block) {
			Block a{};
			for (size_t i = 0; i < length; ++i) {
				const int32_t x = ((i + block) % 31 < 15 ? 1 : -1) * (1 << 21);
				a[i] = {x, x / 2};
			}
#ifdef PHASED
			Block b = a;
#endif
			whole.renderVolNeutral({a.data(), length}, 1 << 30);
#ifdef PHASED
			RMSFeedbackCompressor::RenderWindow window{};
			assert(split.beginWindow(window, length, 1 << 27, 1 << 27, 1 << 27));
			assert(!split.beginWindow(window, length, 1 << 27, 1 << 27, 1 << 27));
			assert(!split.renderSegment(window, {}));
			if (length < SSI_TX_BUFFER_NUM_SAMPLES)
				assert(!split.renderSegment(window, {b.data(), length + 1}));
			assert(!split.finishWindow(window));
			for (size_t offset = 0; offset < length;) {
				const size_t count = std::min(length - offset, size_t{1 + (block % 17)});
				assert(split.renderSegment(window, {b.data() + offset, count}));
				offset += count;
			}
			assert(split.finishWindow(window));
			assert(!split.finishWindow(window));
			assert(std::memcmp(a.data(), b.data(), length * sizeof(StereoSample)) == 0);
			assert(whole.gainReduction == split.gainReduction);
#endif
			for (size_t i = 0; i < length; ++i) {
				hash = (hash ^ static_cast<uint32_t>(a[i].l)) * 1099511628211ull;
				hash = (hash ^ static_cast<uint32_t>(a[i].r)) * 1099511628211ull;
			}
			hash = (hash ^ whole.gainReduction) * 1099511628211ull;
		}
	}
	// The compressor may be active for different portions of consecutive
	// transition blocks. Its state must carry across the changing intervals.
	RMSFeedbackCompressor changing;
	changing.setThreshold(0x60000000);
#ifdef PHASED
	RMSFeedbackCompressor changingSplit;
	changingSplit.setThreshold(0x60000000);
#endif
	for (size_t length : {size_t{13}, size_t{87}, size_t{1}, size_t{128}, size_t{63}, size_t{64}}) {
		Block a{};
		for (size_t i = 0; i < length; ++i) a[i] = {1 << 21, -(1 << 20)};
#ifdef PHASED
		Block b = a;
#endif
		changing.renderVolNeutral({a.data(), length}, 1 << 30);
#ifdef PHASED
		RMSFeedbackCompressor::RenderWindow window{};
		assert(changingSplit.beginWindow(window, length, 1 << 27, 1 << 27, 1 << 27));
		const size_t first = std::min(length, size_t{7});
		assert(changingSplit.renderSegment(window, {b.data(), first}));
		if (first < length) assert(changingSplit.renderSegment(window, {b.data() + first, length - first}));
		assert(changingSplit.finishWindow(window));
		assert(std::memcmp(a.data(), b.data(), length * sizeof(StereoSample)) == 0);
		assert(changing.gainReduction == changingSplit.gainReduction);
#endif
		for (size_t i = 0; i < length; ++i) hash = (hash ^ static_cast<uint32_t>(a[i].l)) * 1099511628211ull;
	}
	assert(hash == 13288386645625852880ull); // Original whole-block compressor, same signals and parameters.
	std::printf("%llu\n", static_cast<unsigned long long>(hash));
}
