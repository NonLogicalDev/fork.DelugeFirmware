// Exercise the production snapshot with an active Clip that has no main collections.
#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main

int main() {
	auto* song = new Song;
	auto* output = new AudioOutput;
	auto* clip = new AudioClip;
	currentSong = song;
	static_cast<Output*>(output)->*static_cast<Clip* Output::*>(&OutputAccess::activeClip) = clip;
	if (clip->paramManager.containsAnyMainParamCollections()) return 1;
	ENTER_CRITICAL_SECTION();
	const auto rate = output->routingDelayRateSnapshot();
	EXIT_CRITICAL_SECTION();
	if (rate != 0) return 2;
	std::puts("Empty active Clip manager returns no rate without freezing");
	return 0;
}
