#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

// shared_stage emits 128 blocks of 64 stereo samples followed by 64 mono
// reverb samples, then the complete 8192-frame recorder capture.
constexpr size_t frames = 8192, block = 64, blocks = frames / block;
constexpr size_t stereoBytes = block * 2 * sizeof(int32_t), monoBytes = block * sizeof(int32_t);
constexpr size_t captureOffset = blocks * (stereoBytes + monoBytes);
constexpr size_t captureBytes = frames * 2 * sizeof(int32_t);

struct Render {
	std::vector<char> output, reverb, capture;
};

Render load(const char* name) {
	std::ifstream file(name, std::ios::binary);
	if (!file) { std::fprintf(stderr, "Cannot open %s\n", name); std::exit(1); }
	std::vector<char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	if (bytes.size() != captureOffset + captureBytes) {
		std::fprintf(stderr, "Unexpected render size: %s (%zu bytes)\n", name, bytes.size());
		std::exit(1);
	}
	Render result;
	for (size_t i = 0; i < blocks; ++i) {
		auto start = bytes.begin() + i * (stereoBytes + monoBytes);
		result.output.insert(result.output.end(), start, start + stereoBytes);
		result.reverb.insert(result.reverb.end(), start + stereoBytes, start + stereoBytes + monoBytes);
	}
	result.capture.assign(bytes.begin() + captureOffset, bytes.end());
	return result;
}

int main(int argc, char** argv) {
	if (argc != 4) return 2;
	auto base = load(argv[1]), pan = load(argv[2]), volume = load(argv[3]);
	if (base.output == pan.output || base.output == volume.output || base.reverb != pan.reverb
	    || base.reverb == volume.reverb || base.capture != pan.capture || base.capture != volume.capture) {
		std::fprintf(stderr, "Level/pan ordering mismatch\n");
		return 1;
	}
	std::puts("Pan and volume change output; pan preserves the reverb send and both preserve the recorder tap.");
}
