#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>

struct Levels { double out{}, reverb{}; };
Levels read(const char* path) {
	std::ifstream file(path, std::ios::binary);
	assert(file);
	Levels result{};
	for (int block = 0; block < 128; ++block) {
		int32_t stereo[128], reverb[64];
		file.read(reinterpret_cast<char*>(stereo), sizeof stereo);
		file.read(reinterpret_cast<char*>(reverb), sizeof reverb);
		assert(file);
		for (int i = 0; i < 64; ++i) result.out += std::abs(double(stereo[2 * i]) + stereo[2 * i + 1]);
		for (int32_t s : reverb) result.reverb += std::abs(double(s));
	}
	return result;
}
int main(int argc, char** argv) {
	assert(argc == 5);
	auto pre = read(argv[1]), preVol = read(argv[2]), post = read(argv[3]), postVol = read(argv[4]);
	assert(pre.out && pre.reverb && preVol.out && preVol.reverb && post.out && post.reverb && postVol.out && postVol.reverb);
	const double dryRatio = postVol.out / post.out;
	const double preRatio = preVol.reverb / pre.reverb;
	const double postRatio = postVol.reverb / post.reverb;
	std::printf("dry %.6f, pre-send %.6f, post-send %.6f\n", dryRatio, preRatio, postRatio);
	assert(std::abs(preRatio - 1.0) < 0.01);
	assert(std::abs(postRatio / dryRatio - 1.0) < 0.03);
}
