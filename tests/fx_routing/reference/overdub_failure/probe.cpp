// Exercise the real Clip recording entrypoint when a routing reservation fails.
#define main playbackReferenceMain
#include "../clip_playback/render.cpp"
#undef main
#include "gui/ui/fx_routing_editor.h"
#include "playback/playback_handler.h"

int main() {
	using namespace deluge::fx_routing;
	runtimeFeatureSettings.set(RuntimeFeatureSettingType::NLFXRouting, RuntimeFeatureStateToggle::On);
	auto* song = new Song;
	auto* output = new AudioOutput;
	auto* clip = new AudioClip;
	song->addOutput(output, false);
	clip->output = output;
	if (song->sessionClips.insertClipAtIndex(clip, 0) != ::Error::NONE) return 1;
	song->setCurrentClip(clip);
	currentSong = song;
	if (!fxRoutingEditor.opened()) return 2;
	ENTER_CRITICAL_SECTION();
	auto* owner = output->routingOwnerLocked();
	auto patch = owner->state().patch();
	EXIT_CRITICAL_SECTION();
	patch.cables[0].gainMilliDb = -6000;
	if (!fxRoutingEditor.loadPreset(patch)) return 3;
	clip->isPendingOverdub = true;
	clip->armedForRecording = true;
	clip->overdubsShouldCloneOutput = true;
	output->inputChannel = AudioInputChannel::LEFT;
	playbackHandler.recording = RecordingMode::NORMAL;
	AudioEngine::audioRoutineLocked = true;
	char stackMemory[MODEL_STACK_MAX_SIZE];
	auto* stack = setupModelStackWithSong(stackMemory, song)->addTimelineCounter(clip);
	bool created = true;
	const bool begun = clip->opportunityToBeginSessionLinearRecording(stack, &created, 0);
	AudioEngine::audioRoutineLocked = false;
	if (begun || created || !clip->routingOverdubRefused || clip->output != output) return 4;
	std::puts("Owner-backed failed overdub clone did not record into the source");
	return 0;
}
