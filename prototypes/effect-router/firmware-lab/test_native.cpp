#define main sound_reference_main
#include "real_sound/probe.cpp"
#undef main
#include "preset_processor_settings.h"
#include "prepared_modfx.h"
#include "prepared_modfx_firmware.h"

bool fx_fail_stealable = false;

// Display notification is outside this fixture; count it so this mock does
// not conceal whether the real AutoParam path notified its view.
static int notifications = 0;
class CheckedXMLMemoryReader : public XMLMemoryReader {
public:
	bool reachedEnd() const { return reachedBufferEnd; }
};
extern "C" void notifyAutomation(void*, ParamManager*, bool) __asm__("__ZN4View29notifyParamAutomationOccurredEP12ParamManagerb");
extern "C" void notifyAutomation(void*, ParamManager*, bool) { ++notifications; }
static void* allocateDetached(void*, size_t size) { return std::malloc(size); }
static void releaseDetached(void*, void* memory) { std::free(memory); }

int main() {
	functionsInit();
	FixtureSound sound;
	assert(sound.setModFXType(ModFXType::PHASER));
	{
		deluge::fx_routing::ModFXResourceFactory factory{nullptr, allocateDetached, releaseDetached};
		deluge::fx_routing::PreparedModFX prepared(factory);
		auto* oldBuffer = sound.modfx.modFXBuffer;
		assert(prepared.prepare(ModFXType::CHORUS));
		assert(sound.getModFXType() == ModFXType::PHASER && sound.modfx.modFXBuffer == oldBuffer);
	}
	{
		deluge::fx_routing::PreparedModFX prepared(deluge::fx_routing::firmwareModFXFactory());
		fx_fail_stealable = true;
		assert(!prepared.prepare(ModFXType::GRAIN));
		assert(sound.getModFXType() == ModFXType::PHASER && sound.grainFX == nullptr);
		fx_fail_stealable = false;
		assert(prepared.prepare(ModFXType::GRAIN) && prepared.grain()->hasGrainBuffer());
		assert(sound.getModFXType() == ModFXType::PHASER && sound.grainFX == nullptr);
	}
	ParamManagerForTimeline manager;
	assert(manager.setupWithPatching() == ::Error::NONE);
	Sound::initParams(&manager);
	auto* unpatched = manager.getUnpatchedParamSet();
	auto* patched = manager.getPatchedParamSet();
	using namespace deluge::modulation::params;
	auto graph = deluge::fx_routing::RoutingState::defaultPatch(deluge::fx_routing::RoutingState::Domain::Sound);
	deluge::fx_routing::visitNativeBindings(deluge::fx_routing::RoutingState::Domain::Sound, [&](const auto& binding) {
		if (!deluge::fx_routing::hasPresetModule(graph, binding.module)) return;
		ParamSet* set = binding.collection == deluge::fx_routing::NativeCollection::Patched
		                    ? static_cast<ParamSet*>(patched) : static_cast<ParamSet*>(unpatched);
		set->params[binding.id].setCurrentValueBasicForSetup(1000 + binding.module * 100 + static_cast<int>(binding.field));
	});
	unpatched->params[UNPATCHED_BASS].setCurrentValueBasicForSetup(123456);
	patched->params[GLOBAL_DELAY_RATE].setCurrentValueBasicForSetup(789012);
	sound.delay.pingPong = false;
	sound.delay.analog = true;
	sound.delay.syncType = SYNC_TYPE_TRIPLET;
	sound.delay.syncLevel = SYNC_LEVEL_8TH;
	sound.stutterConfig.quantized = false;
	sound.stutterConfig.reversed = true;
	sound.stutterConfig.useSongStutter = false;
	sound.stutterConfig.pingPong = true;
	assert(unpatched->params[UNPATCHED_BASS].setNodeAtPos(7, 111, false) >= 0);
	assert(unpatched->params[UNPATCHED_BASS].setNodeAtPos(14, 222, false) >= 0);
	deluge::fx_routing::GraphPreset saved{};
	assert(deluge::fx_routing::captureNativeValues(graph, deluge::fx_routing::RoutingState::Domain::Sound, manager, saved));
	assert(deluge::fx_routing::captureProcessorSettings(sound, saved));
	XMLSerializer xml;
	xml.writeOpeningTagBeginning("fxRoutingPreset"); xml.writeOpeningTagEnd();
	deluge::fx_routing::writePresetBody(xml, saved); xml.writeClosingTag("fxRoutingPreset");
	std::string bytes(xml.getBufferPtr(), xml.bytesWritten());
	CheckedXMLMemoryReader reader;
	reader.use(bytes);
	AudioEngine::fxAllowStorageLog = true;
	assert(std::strcmp(reader.readNextTagOrAttributeName(), "fxRoutingPreset") == 0);
	deluge::fx_routing::GraphPreset decoded{};
	const auto domain = deluge::fx_routing::RoutingState::Domain::Sound;
	auto validateValue = [&](const auto& candidate, const auto& value) {
		return deluge::fx_routing::recognizedPresetValue(candidate, domain, sound, value);
	};
	auto validateComplete = [&](const auto& candidate) {
		return deluge::fx_routing::validateCompletePreset(candidate, domain, manager, sound);
	};
	assert(deluge::fx_routing::readPresetBody(reader, decoded, domain, validateValue, validateComplete,
	                                          [&] { return !reader.reachedEnd(); }) == ::Error::NONE);
	AudioEngine::fxAllowStorageLog = false;
	saved = decoded;
	deluge::fx_routing::visitNativeBindings(domain, [&](const auto& binding) {
		if (!deluge::fx_routing::hasPresetModule(graph, binding.module)) return;
		ParamSet* set = binding.collection == deluge::fx_routing::NativeCollection::Patched
		                    ? static_cast<ParamSet*>(patched) : static_cast<ParamSet*>(unpatched);
		set->params[binding.id].setCurrentValueBasicForSetup(0);
	});
	unpatched->params[UNPATCHED_BASS].setCurrentValueBasicForSetup(7);
	patched->params[GLOBAL_DELAY_RATE].setCurrentValueBasicForSetup(8);
	sound.delay.pingPong = true;
	sound.delay.analog = false;
	sound.delay.syncType = SYNC_TYPE_EVEN;
	sound.delay.syncLevel = SYNC_LEVEL_16TH;
	sound.stutterConfig.quantized = true;
	sound.stutterConfig.reversed = false;
	sound.stutterConfig.useSongStutter = true;
	sound.stutterConfig.pingPong = false;
	alignas(std::max_align_t) char storage[MODEL_STACK_MAX_SIZE]{};
	auto* stack = setupModelStackWithThreeMainThingsButNoNoteRow(storage, nullptr, &sound, nullptr, &manager);
	auto malformed = saved;
	malformed.values[0].field = 127;
	assert(!deluge::fx_routing::applyNativeAndProcessorSettings(malformed, deluge::fx_routing::RoutingState::Domain::Sound, stack, manager, sound));
	assert(unpatched->getValue(UNPATCHED_BASS) == 7 && patched->getValue(GLOBAL_DELAY_RATE) == 8);
	malformed = saved;
	for (unsigned i = 0; i < malformed.valueCount; ++i)
		if (malformed.values[i].field == static_cast<uint8_t>(deluge::fx_routing::ProcessorField::ModFXType))
			malformed.values[i].value = static_cast<int>(ModFXType::GRAIN);
	assert(!deluge::fx_routing::applyNativeAndProcessorSettings(malformed, deluge::fx_routing::RoutingState::Domain::Sound, stack, manager, sound));
	assert(unpatched->getValue(UNPATCHED_BASS) == 7 && patched->getValue(GLOBAL_DELAY_RATE) == 8
	       && sound.delay.pingPong && !sound.delay.analog && sound.delay.syncType == SYNC_TYPE_EVEN);
	malformed = saved;
	for (unsigned i = 0; i < malformed.valueCount; ++i)
		if (malformed.values[i].field == static_cast<uint8_t>(deluge::fx_routing::ProcessorField::DelaySyncType))
			malformed.values[i].value = 11;
	assert(!deluge::fx_routing::applyNativeAndProcessorSettings(malformed, deluge::fx_routing::RoutingState::Domain::Sound, stack, manager, sound));
	assert(unpatched->getValue(UNPATCHED_BASS) == 7 && sound.delay.pingPong && !sound.stutterConfig.reversed);
	assert(deluge::fx_routing::applyNativeAndProcessorSettings(saved, deluge::fx_routing::RoutingState::Domain::Sound, stack, manager, sound));
	assert(unpatched->getValue(UNPATCHED_BASS) == 123456 && patched->getValue(GLOBAL_DELAY_RATE) == 789012);
	deluge::fx_routing::visitNativeBindings(domain, [&](const auto& binding) {
		if (!deluge::fx_routing::hasPresetModule(graph, binding.module)) return;
		ParamSet* set = binding.collection == deluge::fx_routing::NativeCollection::Patched
		                    ? static_cast<ParamSet*>(patched) : static_cast<ParamSet*>(unpatched);
		bool found = false;
		for (unsigned i = 0; i < saved.valueCount; ++i) {
			const auto& value = saved.values[i];
			if (value.module == binding.module && value.field == static_cast<uint8_t>(binding.field)) {
				assert(set->getValue(binding.id) == value.value); found = true;
			}
		}
		assert(found);
	});
	assert(!sound.delay.pingPong && sound.delay.analog && sound.delay.syncType == SYNC_TYPE_TRIPLET
	       && sound.delay.syncLevel == SYNC_LEVEL_8TH);
	assert(!sound.stutterConfig.useSongStutter && !sound.stutterConfig.quantized
	       && sound.stutterConfig.reversed && sound.stutterConfig.pingPong);
	assert(notifications > 0);
	auto& nodes = unpatched->params[UNPATCHED_BASS].nodes;
	assert(nodes.getNumElements() == 2 && nodes.getElement(0)->pos == 7 && nodes.getElement(0)->value == 111
	       && nodes.getElement(1)->pos == 14 && nodes.getElement(1)->value == 222);
}
