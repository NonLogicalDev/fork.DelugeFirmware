// Host probe for the current Kit::renderOutput branch selection. The generated
// include contains the production method body, with only the class name changed.
#include "model/global_effectable/global_effectable_for_clip.h"
#include "model/model_stack.h"
#include "model/fx_routing/routing_mode.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include <cstdlib>
#include "modulation/params/param_manager.h"
#include "modulation/params/param_set.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace params = deluge::modulation::params;
namespace fx = deluge::fx_routing;
// The host runs all parameter updates on the render thread.
static unsigned criticalDepth;
extern "C" void ENTER_CRITICAL_SECTION() { ++criticalDepth; }
extern "C" void EXIT_CRITICAL_SECTION() { assert(criticalDepth); --criticalDepth; }
struct {
	bool processStarted{};
	StemExportType currentStemExportType{};
	bool includeKitFX{};
} stemExport;

class HostKit final : public GlobalEffectableForClip {
public:
	fx::AudioRoutingOwner* draftBusOwner_{};
	fx::RoutingMode mode{fx::RoutingMode::FixedChain};
	fx::RoutingMode fxRoutingMode() const { return mode; }
	enum class RuntimeFeatureSettingType { NLFXRouting };
	struct {
		bool enabled{};
		bool isOn(RuntimeFeatureSettingType) const { return enabled; }
	} runtimeFeatureSettings;
	ParamManager* manager{};
	TimelineCounter* activeClip{};
	SampleRecorder* recorder{};
	int arpBefore{}, arpAfter{}, renderCalls{};
	int32_t actualPitch{}, actualLeftVolume{}, actualRightVolume{};
	Output* toOutput() override { return nullptr; }
	ParamManager* getParamManager(Song*) { return manager; }
	void setupAndRenderArpPreOutput(ModelStackWithTimelineCounter*, ParamManager*, std::span<StereoSample>) { ++arpBefore; }
	void renderNonAudioArpPostOutput(std::span<StereoSample>) { ++arpAfter; }
	bool renderGlobalEffectableForClip(ModelStackWithTimelineCounter*, std::span<StereoSample> block, int32_t*,
	                                   int32_t* reverb, int32_t, int32_t, bool, bool, int32_t pitch,
	                                   int32_t leftVolume, int32_t rightVolume) override {
		++renderCalls;
		actualPitch = pitch;
		actualLeftVolume = leftVolume;
		actualRightVolume = rightVolume;
		block[0] = {1 << 24, -(1 << 23)};
		reverb[0] += 37; // Stand-in for a row's direct Song reverb contribution.
		return true;
	}
	void renderOutput(ModelStack*, std::span<StereoSample>, int32_t*, int32_t, int32_t, bool, bool);
};

#include "kit-render.inc"

static std::array<StereoSample, 64> render(bool started, StemExportType type, bool includeFX,
                                           int32_t& directReverb, int32_t& pitch, int32_t& left,
                                           int32_t& right, int gain = 0, bool enabled = true,
                                           fx::RoutingMode mode = fx::RoutingMode::Graph) {
	ParamManager manager;
	assert(manager.setupUnpatched() == Error::NONE);
	GlobalEffectable::initParams(&manager);
	manager.getUnpatchedParamSet()->params[params::UNPATCHED_BASS].setCurrentValueBasicForSetup(1 << 29);
	manager.getUnpatchedParamSet()->params[params::UNPATCHED_PITCH_ADJUST].setCurrentValueBasicForSetup(1 << 28);
	HostKit kit;
	kit.manager = &manager;
	if (gain) {
		const fx::AudioRoutingOwner::Allocator allocator{std::malloc, std::free};
		auto* owner = fx::AudioRoutingOwner::create(allocator, (fx::kMaxBuffers - 1) * SSI_TX_BUFFER_NUM_SAMPLES * sizeof(StereoSample));
		auto* initial = fx::AudioRoutingOwner::InitialPreparation::create(allocator);
		auto patch = fx::RoutingState::defaultPatch();
		patch.cables[14].gainMilliDb = gain;
		patch.cables[15].gainMilliDb = gain;
		assert(owner && initial && initial->snapshotLocked(patch));
		assert(owner->prepareInitial(*initial, true) == fx::Error::None);
		assert(initial->discard());
		kit.draftBusOwner_ = owner;
		kit.mode = mode;
		kit.runtimeFeatureSettings.enabled = enabled;
	}
	stemExport.processStarted = started;
	stemExport.currentStemExportType = type;
	stemExport.includeKitFX = includeFX;
	alignas(ModelStackWithTimelineCounter) std::array<char, MODEL_STACK_MAX_SIZE> stack{};
	auto* model = reinterpret_cast<ModelStack*>(stack.data());
	model->song = nullptr;
	std::array<StereoSample, 64> audio{};
	std::array<int32_t, 64> reverb{};
	kit.renderOutput(model, audio, reverb.data(), 1 << 27, 0, false, true);
	assert(kit.arpBefore == 1 && kit.arpAfter == 1 && kit.renderCalls == 1);
	directReverb = reverb[0];
	pitch = kit.actualPitch;
	left = kit.actualLeftVolume;
	right = kit.actualRightVolume;
	if (kit.draftBusOwner_) {
		assert(kit.draftBusOwner_->discardUnattached());
		kit.draftBusOwner_ = nullptr;
	}
	return audio;
}

int main() {
	functionsInit();
	int32_t normalReverb, bypassReverb, withFXReverb, otherReverb;
	int32_t normalPitch, bypassPitch, withFXPitch, otherPitch;
	int32_t normalLeft, normalRight, bypassLeft, bypassRight, fxLeft, fxRight, otherLeft, otherRight;
	const auto normal = render(false, StemExportType::DRUM, false, normalReverb, normalPitch, normalLeft, normalRight);
	const auto bypass = render(true, StemExportType::DRUM, false, bypassReverb, bypassPitch, bypassLeft, bypassRight);
	const auto withFX = render(true, StemExportType::DRUM, true, withFXReverb, withFXPitch, fxLeft, fxRight);
	const auto other = render(true, StemExportType::CLIP, false, otherReverb, otherPitch, otherLeft, otherRight);
	assert(std::memcmp(normal.data(), withFX.data(), sizeof(normal)) == 0);
	assert(std::memcmp(normal.data(), bypass.data(), sizeof(normal)) != 0);
	assert(bypass[0].l == (1 << 24) && bypass[0].r == -(1 << 23));
	assert(bypassReverb == 37);
	assert(normalPitch == bypassPitch && withFXPitch == bypassPitch);
	assert(bypassPitch != getFinalParameterValueExp(kMaxSampleValue, 0));
	assert(bypassLeft == 134217728 && bypassRight == 134217728);
	assert(normalReverb >= 37 && withFXReverb == normalReverb);
	assert(std::memcmp(other.data(), normal.data(), sizeof(normal)) == 0);
	auto routed = [&](bool started, bool includeFX, int gain, bool enabled = true,
	                  fx::RoutingMode mode = fx::RoutingMode::Graph) {
		return render(started, StemExportType::DRUM, includeFX, otherReverb, otherPitch, otherLeft, otherRight,
		              gain, enabled, mode);
	};
	const auto attenuated = routed(false, false, -12000);
	const auto reference = routed(false, false, -1);
	assert(std::abs(attenuated[0].l) < std::abs(reference[0].l));
	assert(std::abs(attenuated[0].r) < std::abs(reference[0].r));
	assert(attenuated[0].l && attenuated[0].r);
	assert(std::memcmp(routed(true, true, -12000).data(), attenuated.data(), sizeof(normal)) == 0);
	assert(std::memcmp(routed(true, false, -12000).data(), bypass.data(), sizeof(normal)) == 0);
	assert(otherReverb == 37 && otherPitch == bypassPitch);
	assert(std::memcmp(routed(false, false, -12000, false).data(), normal.data(), sizeof(normal)) == 0);
	assert(std::memcmp(routed(false, false, -12000, true, fx::RoutingMode::FixedChain).data(), normal.data(), sizeof(normal)) == 0);
	assert(!criticalDepth);
	std::puts("Kit entry: cable attenuation, Fixed Chain, flag off, drum stem bypass, pitch and row send passed");
}
