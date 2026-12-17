#include "model/sample/sample_recorder.h"
#include <vector>
#include <cstdlib>
extern "C" FRESULT f_close(FIL*) { std::abort(); }
std::vector<StereoSample> captured;
bool captureValid = true;
SampleRecorder::~SampleRecorder() = default;
void SampleRecorder::feedAudio(std::span<StereoSample> input, bool applyGain, uint8_t gain) {
	captureValid &= applyGain && gain == (recordingOwnClip ? 3 : 2);
	captured.insert(captured.end(), input.begin(), input.end());
}
