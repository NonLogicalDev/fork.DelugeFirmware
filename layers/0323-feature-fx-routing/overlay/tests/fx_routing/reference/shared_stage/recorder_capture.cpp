// Capture the renderer's recorder tap; this does not test recorder storage.
#include "model/sample/sample_recorder.h"
#include <cstdlib>
#include <vector>

std::vector<StereoSample> captured;
bool captureValid = true;
extern "C" FRESULT f_close(FIL*) { std::abort(); }
String::~String() { if (!isEmpty()) std::abort(); }
SampleRecorder::~SampleRecorder() = default;
void SampleRecorder::feedAudio(std::span<StereoSample> input, bool applyGain, uint8_t gain) {
	captureValid &= applyGain && gain == (recordingOwnClip ? 3 : 2);
	captured.insert(captured.end(), input.begin(), input.end());
}
