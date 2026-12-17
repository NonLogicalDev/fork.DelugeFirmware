#include "storage/cluster/cluster.h"
#include "playback/playback_handler.h"
#include "playback/mode/playback_mode.h"
#include <cstdint>
#include <cstdlib>

bool Cluster::mayBeStolen(void*) { std::abort(); }
void Cluster::steal(char const*) { std::abort(); }
StealableQueue Cluster::getAppropriateQueue() { std::abort(); }
std::size_t Cluster::size = 131072;
namespace AudioEngine { std::uint32_t numHopsEndedThisRoutineCall = 0; }
uint64_t PlaybackHandler::getTimePerInternalTickBig() { return uint64_t{8192} << 32; }
PlaybackMode::PlaybackMode() = default;
PlaybackMode::~PlaybackMode() = default;
class StoppedPlayback final : public PlaybackMode {
public:
	void setupPlayback() override { std::abort(); }
	bool endPlayback() override { std::abort(); }
	void doTickForward(int32_t) override { std::abort(); }
	void resetPlayPos(int32_t, bool, int32_t) override { std::abort(); }
	void resyncToSongTicks(Song*) override { std::abort(); }
	void reversionDone() override { std::abort(); }
	bool isOutputAvailable(Output*) override { std::abort(); }
	void stopOutputRecordingAtLoopEnd() override { std::abort(); }
	int32_t getPosAtWhichClipWillCut(ModelStackWithTimelineCounter const*) override { std::abort(); }
	bool willClipContinuePlayingAtEnd(ModelStackWithTimelineCounter const*) override { return false; }
	bool willClipLoopAtSomePoint(ModelStackWithTimelineCounter const*) override { std::abort(); }
	void reSyncClip(ModelStackWithTimelineCounter*, bool, bool) override { std::abort(); }
};
static StoppedPlayback stoppedPlayback;
PlaybackMode* currentPlaybackMode = &stoppedPlayback;
