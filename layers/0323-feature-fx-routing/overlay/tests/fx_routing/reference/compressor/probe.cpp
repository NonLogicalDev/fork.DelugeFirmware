#include "dsp/compressor/rms_feedback.h"
#include "util/functions.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

constexpr size_t blockSize = SSI_TX_BUFFER_NUM_SAMPLES;
using Block = std::array<StereoSample, blockSize>;

static Block input() {
	Block block{};
	for (size_t i = 0; i < block.size(); ++i) {
		int32_t x = ((i / 16) & 1) ? (1 << 22) : -(1 << 22);
		block[i] = {x, x / 2};
	}
	return block;
}

static Block process(RMSFeedbackCompressor& compressor, int blocks) {
	Block output{};
	for (int i = 0; i < blocks; ++i) {
		output = input();
		compressor.renderVolNeutral(output, 1 << 30);
	}
	return output;
}

static bool same(const Block& a, const Block& b) {
	return std::memcmp(a.data(), b.data(), sizeof(a)) == 0;
}

int main() {
	functionsInit();
	RMSFeedbackCompressor a, b, fresh;
	a.setThreshold(0x70000000);
	b.setThreshold(0x70000000);
	fresh.setThreshold(0x70000000);
	a.setBlend(ONE_Q31 / 2);
	b.setBlend(ONE_Q31 / 2);
	fresh.setBlend(ONE_Q31 / 2);
	const auto first = process(a, 1);
	assert(same(first, process(b, 1)));
	(void)process(a, 500);
	RMSFeedbackCompressor reference;
	reference.setThreshold(0x70000000);
	reference.setBlend(ONE_Q31 / 2);
	(void)process(reference, 1);
	assert(same(process(b, 1), process(reference, 1)));
	const auto independent = process(fresh, 1);
	RMSFeedbackCompressor again;
	again.setThreshold(0x70000000);
	again.setBlend(ONE_Q31 / 2);
	assert(same(independent, process(again, 1)));
	a.reset();
	assert(same(first, process(a, 1)));

	RMSFeedbackCompressor low, high;
	low.setThreshold(0x10000000);
	high.setThreshold(0x70000000);
	const auto lowResult = process(low, 600);
	const auto highResult = process(high, 600);
	std::fprintf(stderr, "reduction low=%u high=%u; sample low=%d high=%d\n", low.gainReduction, high.gainReduction,
	             lowResult[32].l, highResult[32].l);
	assert(high.gainReduction > low.gainReduction);
	assert(!same(lowResult, highResult));

	// Graph transitions can split a hardware block. The feedback compressor
	// updates its RMS and gain after each call, so splitting is not equivalent
	// to its fixed-chain whole-block invocation. Preserve the fixed invocation
	// for the default route instead of assuming these calls are interchangeable.
	RMSFeedbackCompressor whole, split;
	whole.setThreshold(0x70000000);
	split.setThreshold(0x70000000);
	Block wholeOutput{}, splitOutput{};
	for (int i = 0; i < 10; ++i) {
		wholeOutput = input();
		splitOutput = wholeOutput;
		whole.renderVolNeutral(wholeOutput, 1 << 30);
		split.renderVolNeutral({splitOutput.data(), blockSize / 2}, 1 << 30);
		split.renderVolNeutral({splitOutput.data() + blockSize / 2, blockSize / 2}, 1 << 30);
	}
	assert(!same(wholeOutput, splitOutput));

	// Check the first and last permissible lengths without testing an empty
	// buffer: the real processor accesses buffer[0] when first activated.
	for (size_t n : {size_t{1}, blockSize}) {
		std::array<StereoSample, blockSize + 2> guarded{};
		guarded.front() = {1234567, -1234567};
		guarded[n + 1] = {7654321, -7654321};
		for (size_t i = 0; i < n; ++i) guarded[i + 1] = {1 << 20, -(1 << 20)};
		RMSFeedbackCompressor c;
		c.setThreshold(0x40000000);
		c.setBlend(ONE_Q31 / 2);
		c.renderVolNeutral({guarded.data() + 1, n}, 1 << 27);
		assert(guarded.front().l == 1234567 && guarded.front().r == -1234567);
		assert(guarded[n + 1].l == 7654321 && guarded[n + 1].r == -7654321);
	}
	std::puts("Real compressor: threshold changes output, interleaved instances, reset and bounded blocks pass.");
}
