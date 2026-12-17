// SPDX-License-Identifier: GPL-3.0-or-later
// Kit, Drum, Song and parameter services are typed host stand-ins.
#include "storage/save_scratch.h"
#include "processing/fx_routing/audio_routing_owner.h"
#include "model/fx_routing/routing_mode.h"
namespace fx = deluge::fx_routing;
static fx::AudioRoutingRegistry kitRoutingRegistry;
enum class RuntimeFeatureSettingType { NLFXRouting };
struct { bool enabled = true; bool isOn(RuntimeFeatureSettingType) const { return enabled; } } runtimeFeatureSettings;
extern "C" void ENTER_CRITICAL_SECTION() {}
extern "C" void EXIT_CRITICAL_SECTION() {}

using deluge::fx_routing::Patch;
using deluge::fx_routing::RoutingState;
using deluge::fx_routing::readRouting;
using deluge::fx_routing::writeRouting;
struct GeneralMemoryAllocator {
	bool fail = false;
	int flipAt = -1;
	static GeneralMemoryAllocator& get() { static GeneralMemoryAllocator instance; return instance; }
	void* allocExternal(size_t size) {
		if (flipAt > 0 && --flipAt == 0) runtimeFeatureSettings.enabled = !runtimeFeatureSettings.enabled;
		return fail ? nullptr : std::malloc(size);
	}
};
static void delugeDealloc(void* memory) { std::free(memory); }
void DelayBuffer::discard() {}
struct Drum {};
struct HostParamManager {};
struct Clip { HostParamManager paramManager; };
struct HostKit;
struct HostParamManagerForTimeline : HostParamManager { bool containsAnyMainParamCollections() const { return false; } };
#define ParamManager HostParamManager
#define ParamManagerForTimeline HostParamManagerForTimeline
struct Song {
	void backUpParamManager(HostKit*, Clip*, ParamManagerForTimeline*, bool) { std::abort(); }
	ParamManager* getBackedUpParamManagerPreferablyWithClip(HostKit*, Clip*) { return nullptr; }
};
struct Instrument {
	fx::RoutingMode mode = fx::RoutingMode::FixedChain;
	fx::RoutingMode fxRoutingMode() const { return mode; }
	void setFxRoutingModeLocked(fx::RoutingMode value) { mode = value; }
	static bool readTagFromFile(Deserializer&, const char*) { return false; }
	static void writeDataToFile(Serializer&, Clip*, Song*) {}
};
struct GlobalEffectableForClip {
	static ::Error readTagFromFile(Deserializer&, const char*, ParamManagerForTimeline*, int32_t, void*, Song*) {
		return ::Error::RESULT_TAG_UNUSED;
	}
	static void writeAttributesToFile(Serializer&, bool) {}
	static void writeTagsToFile(Serializer&, ParamManager*, bool) {}
};
struct MidiInput {
	void readNoteFromFile(Deserializer&) { std::abort(); }
	bool containsSomething() const { return false; }
	void writeNoteToFile(Serializer&, const char*) { std::abort(); }
};
struct ScopedRoutingSnapshotMutation {};

struct HostKit : Instrument, GlobalEffectableForClip {
	fx::AudioRoutingOwner* draftBusOwner_{};
	~HostKit() {
		if (!draftBusOwner_) return;
		Delay delay;
		assert(draftBusOwner_->retireLocked(kitRoutingRegistry, delay));
		auto* retired = static_cast<fx::AudioRoutingOwner*>(kitRoutingRegistry.claimReclaimLocked());
		assert(retired == draftBusOwner_ && retired->destroyClaimed());
	}
	Song* kitRoutingSong_{};
	uint32_t kitRoutingEpoch_{};
	bool kitRoutingMembershipInvalid_{};
	bool joinKitRoutingLocked(Song*);
	bool leaveKitRoutingLocked(Song*);
	void invalidateKitRoutingMembershipLocked();
	Patch row{RoutingState::defaultPatch(RoutingState::Domain::Sound)};
	bool hasRow{};
	int defaultArpSettings{};
	Clip* activeClip{};
	MidiInput midiInput;
	Drum* selectedDrum{};
	Drum* getDrumFromIndex(int32_t) { return nullptr; }
	void compensateInstrumentVolumeForResonance(ParamManagerForTimeline*, Song*) { std::abort(); }
	::Error readDrumFromFile(Deserializer& reader, Song*, Clip*, DrumType type, int32_t) {
		if (type != DrumType::SOUND) return ::Error::FILE_CORRUPTED;
		const char* tag;
		while (*(tag = reader.readNextTagOrAttributeName())) {
			if (std::strcmp(tag, "fxRouting")) { reader.exitTag(tag); continue; }
			if (hasRow || readRouting(reader, row, RoutingState::Domain::Sound) != ::Error::NONE)
				return ::Error::FILE_CORRUPTED;
			hasRow = true;
		}
		return ::Error::NONE;
	}
	::Error readFromFile(Deserializer&, Song*, Clip*, int32_t);
	bool writeRoutingHeader(Serializer&, Clip*, Song*, deluge::storage::SaveScratch*);
};

#include "kit-read.inc"
#include "kit-membership.inc"
#include "kit-write-header.inc"

static fx::Cable& eqDelay(Patch& patch, bool right) {
	const fx::Endpoint from{fx::kEqualizerId, right ? fx::Port::RightOutput : fx::Port::LeftOutput};
	const fx::Endpoint to{fx::kDelayId, right ? fx::Port::RightInput : fx::Port::LeftInput};
	for (unsigned i = 0; i < patch.cableCount; ++i) {
		auto& cable = patch.cables[i];
		if (cable.from == from && cable.to == to) return cable;
	}
	std::abort();
}

static void writeKit(Serializer& writer, bool bus, bool row, bool duplicate = false, bool graph = false) {
	writer.writeOpeningTagBeginning("kit");
	writer.writeOpeningTagEnd();
	if (graph) writer.writeTag("fxRoutingMode", "graph");
	if (bus) {
		Patch value = RoutingState::defaultPatch();
		eqDelay(value, false).gainMilliDb = -6000;
		addTestLfo(value);
		writeRouting(writer, value);
		if (duplicate) writeRouting(writer, value);
	}
	writer.writeArrayStart("soundSources");
	if (row) {
		writer.writeOpeningTagBeginning("sound", true);
		writer.writeOpeningTagEnd();
		Patch value = RoutingState::defaultPatch(RoutingState::Domain::Sound);
		eqDelay(value, false).gainMilliDb = -12000;
		writeRouting(writer, value);
		writer.writeClosingTag("sound", true, true);
	}
	writer.writeArrayEnding("soundSources");
	writer.writeClosingTag("kit");
}

static std::string serialize(bool json, bool bus, bool row, bool duplicate = false, bool graph = false) {
	if (json) {
		JsonSerializer writer;
		writer.write("{");
		writeKit(writer, bus, row, duplicate, graph);
		writer.write("}");
		return {writer.getBufferPtr(), static_cast<size_t>(writer.bytesWritten())};
	}
	XMLSerializer writer;
	writeKit(writer, bus, row, duplicate, graph);
	return {writer.getBufferPtr(), static_cast<size_t>(writer.bytesWritten())};
}

static std::string serializeHeader(bool json, HostKit& kit) {
	Song song;
	alignas(Patch) unsigned char bytes[sizeof(Patch)];
	deluge::storage::SaveScratch scratch{bytes, sizeof(bytes)};
	if (json) {
		JsonSerializer writer;
		writer.write("{");
		writer.writeOpeningTagBeginning("kit");
		assert(kit.writeRoutingHeader(writer, nullptr, &song, &scratch));
		writer.writeArrayStart("soundSources");
		writer.writeArrayEnding("soundSources");
		writer.writeClosingTag("kit");
		writer.write("}");
		return {writer.getBufferPtr(), static_cast<size_t>(writer.bytesWritten())};
	}
	XMLSerializer writer;
	writer.writeOpeningTagBeginning("kit");
	assert(kit.writeRoutingHeader(writer, nullptr, &song, &scratch));
	writer.writeArrayStart("soundSources");
	writer.writeArrayEnding("soundSources");
	writer.writeClosingTag("kit");
	return {writer.getBufferPtr(), static_cast<size_t>(writer.bytesWritten())};
}

static ::Error parse(std::string bytes, bool json, HostKit& kit) {
	Song song;
	if (json) {
		JsonDeserializer reader(reinterpret_cast<uint8_t*>(bytes.data()), bytes.size());
		if (!reader.match('{') || std::strcmp(reader.readNextTagOrAttributeName(), "kit")) return ::Error::FILE_CORRUPTED;
		reader.match('{');
		return kit.readFromFile(reader, &song, nullptr, 0);
	}
	XMLMemoryReader reader;
	reader.use(bytes);
	if (std::strcmp(reader.readNextTagOrAttributeName(), "kit")) return ::Error::FILE_CORRUPTED;
	reader.match('{');
	return kit.readFromFile(reader, &song, nullptr, 0);
}

static bool matchesStereo(Patch patch, int32_t leftGain) {
	const auto& left = eqDelay(patch, false);
	const auto& right = eqDelay(patch, true);
	return !left.muted && !right.muted && left.gainMilliDb == leftGain && right.gainMilliDb == 0;
}

int main() {
	for (bool json : {false, true}) {
		HostKit kit;
		const auto full = serialize(json, true, true);
		assert(parse(full, json, kit) == ::Error::NONE);
		if (!kit.draftBusOwner_) { std::fprintf(stderr, "Kit bus route ignored\n"); return 71; }
		assert(kit.hasRow);
		// The real codec stores cables in canonical endpoint order, not insertion order.
		assert(matchesStereo(kit.draftBusOwner_->state().patch(), -6000) && matchesStereo(kit.row, -12000));
		assert(kit.draftBusOwner_->isOfflineLocked());
		assert(kit.fxRoutingMode() == fx::RoutingMode::FixedChain && !kit.draftBusOwner_->hasScratch());
		HostKit graph;
		assert(parse(serialize(json, true, false, false, true), json, graph) == ::Error::NONE);
		assert(graph.fxRoutingMode() == fx::RoutingMode::Graph && graph.draftBusOwner_ && graph.draftBusOwner_->hasScratch());
		HostKit graphRoundTrip;
		assert(parse(serializeHeader(json, graph), json, graphRoundTrip) == ::Error::NONE);
		assert(graphRoundTrip.fxRoutingMode() == fx::RoutingMode::Graph && graphRoundTrip.draftBusOwner_
		       && matchesStereo(graphRoundTrip.draftBusOwner_->state().patch(), -6000));
		checkTestLfo(graphRoundTrip.draftBusOwner_->state().patch(), true);
		assert(graphRoundTrip.draftBusOwner_->control());
		HostKit fixedRoundTrip;
		assert(parse(serializeHeader(json, kit), json, fixedRoundTrip) == ::Error::NONE);
		assert(fixedRoundTrip.fxRoutingMode() == fx::RoutingMode::FixedChain && fixedRoundTrip.draftBusOwner_
		       && matchesStereo(fixedRoundTrip.draftBusOwner_->state().patch(), -6000));
		checkTestLfo(fixedRoundTrip.draftBusOwner_->state().patch(), true);
		XMLSerializer outOfMemoryWriter;
		Song outputSong;
		outOfMemoryWriter.writeOpeningTagBeginning("kit");
		assert(!kit.writeRoutingHeader(outOfMemoryWriter, nullptr, &outputSong, nullptr));
		assert(outOfMemoryWriter.logicalWriteFailure() == ::Error::INSUFFICIENT_RAM);
		assert(kit.draftBusOwner_ && matchesStereo(kit.draftBusOwner_->state().patch(), -6000));
		runtimeFeatureSettings.enabled = false;
		HostKit graphWhileDisabled;
		assert(parse(serialize(json, true, false, false, true), json, graphWhileDisabled) == ::Error::NONE);
		assert(graphWhileDisabled.fxRoutingMode() == fx::RoutingMode::Graph && graphWhileDisabled.draftBusOwner_
		       && !graphWhileDisabled.draftBusOwner_->hasScratch()
		       && matchesStereo(graphWhileDisabled.draftBusOwner_->state().patch(), -6000));
		const auto disabledSave = serializeHeader(json, graphWhileDisabled);
		runtimeFeatureSettings.enabled = true;
		HostKit reenabled;
		assert(parse(disabledSave, json, reenabled) == ::Error::NONE);
		assert(reenabled.fxRoutingMode() == fx::RoutingMode::Graph && reenabled.draftBusOwner_
		       && reenabled.draftBusOwner_->hasScratch() && matchesStereo(reenabled.draftBusOwner_->state().patch(), -6000));
		HostKit defaultGraph;
		assert(parse(serialize(json, false, false, false, true), json, defaultGraph) == ::Error::NONE);
		assert(defaultGraph.fxRoutingMode() == fx::RoutingMode::Graph && defaultGraph.draftBusOwner_);
		auto badMode = serialize(json, false, false, false, true);
		const auto modeValue = badMode.find("graph");
		assert(modeValue != std::string::npos);
		badMode.replace(modeValue, 5, "wrong");
		HostKit unknownMode;
		assert(parse(badMode, json, unknownMode) == ::Error::FILE_CORRUPTED);
		assert(unknownMode.fxRoutingMode() == fx::RoutingMode::FixedChain && !unknownMode.draftBusOwner_);
		Song liveSong;
		assert(kit.joinKitRoutingLocked(&liveSong));
		assert(kit.draftBusOwner_->targetInSongLocked(&liveSong) == &kit);
		assert(!kit.joinKitRoutingLocked(&liveSong));
		assert(kit.leaveKitRoutingLocked(&liveSong));
		assert(kit.draftBusOwner_->isOfflineLocked());
		assert(kit.joinKitRoutingLocked(&liveSong));
		assert(kit.draftBusOwner_->targetInSongLocked(&liveSong) == &kit);
		HostKit live;
		live.kitRoutingSong_ = &liveSong;
		assert(parse(full, json, live) == ::Error::NONE);
		assert(live.draftBusOwner_ && live.draftBusOwner_->targetInSongLocked(&liveSong) == &live);
		HostKit invalidMembership;
		invalidMembership.kitRoutingMembershipInvalid_ = true;
		assert(parse(serialize(json, true, false), json, invalidMembership) == ::Error::UNSPECIFIED);
		assert(!invalidMembership.draftBusOwner_);
		HostKit flagChanged;
		runtimeFeatureSettings.enabled = true;
		GeneralMemoryAllocator::get().flipAt = 4;
		assert(parse(serialize(json, true, false), json, flagChanged) == ::Error::UNSPECIFIED);
		assert(!flagChanged.draftBusOwner_);
		GeneralMemoryAllocator::get().flipAt = -1;
		runtimeFeatureSettings.enabled = true;
		HostKit legacy;
		assert(parse(serialize(json, false, false), json, legacy) == ::Error::NONE);
		assert(!legacy.draftBusOwner_ && !legacy.hasRow);
		HostKit untouched;
		assert(parse(serialize(json, true, false, true), json, untouched) == ::Error::FILE_CORRUPTED);
		assert(!untouched.draftBusOwner_);
		GeneralMemoryAllocator::get().fail = true;
		assert(parse(serialize(json, true, false), json, untouched) == ::Error::INSUFFICIENT_RAM);
		GeneralMemoryAllocator::get().fail = false;
		assert(!untouched.draftBusOwner_);
		auto malformed = serialize(json, true, false);
		const auto version = malformed.find("version");
		assert(version != std::string::npos);
		const auto value = malformed.find('3', version);
		assert(value != std::string::npos);
		malformed[value] = '9';
		assert(parse(malformed, json, untouched) == ::Error::FILE_CORRUPTED);
		assert(!untouched.draftBusOwner_);
	}
	std::puts("Kit XML/JSON: graph and fixed recall, row isolation, membership, rejection and scratch failure passed");
}
