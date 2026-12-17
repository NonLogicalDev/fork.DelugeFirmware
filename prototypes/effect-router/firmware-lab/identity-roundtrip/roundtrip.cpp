#define main basic_preset_roundtrip
#include "../roundtrip.cpp"
#undef main
#include "graph_identity_codec.h"

int main() {
	using namespace deluge::fx_routing::automation;
	GraphPreset source{};
	source.graph = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	auto& lfo = source.graph.modules[source.graph.moduleCount++];
	lfo = {.id = 256, .type = ModuleType::Lfo, .page = 2, .lfoRate = 123456, .lfoShape = 3,
	       .automationIdentity = 9};
	source.graph.cables[source.graph.cableCount++] = {{256, Port::ControlOutput}, {kEqualizerId, Port::EqualizerBass}, -37, false};
	source.valueCount = 2;
	source.values[0] = {kEqualizerId, 1, 23};
	source.values[1] = {kDelayId, 2, 42};
	XMLSerializer xml;
	xml.writeOpeningTagBeginning("fxRoutingPreset"); xml.writeOpeningTagEnd();
	writePresetBody(xml, source); xml.writeClosingTag("fxRoutingPreset");
	std::string bytes(xml.getBufferPtr(), xml.bytesWritten());
	GraphPreset loaded{};
	assert(readXml(bytes, loaded, RoutingState::Domain::Sound) == ::Error::NONE);
	assert(same(source, loaded));
	Module* loadedLfo = nullptr;
	for (unsigned i = 0; i < loaded.graph.moduleCount; ++i)
		if (loaded.graph.modules[i].id == 256) loadedLfo = &loaded.graph.modules[i];
	assert(loadedLfo && loadedLfo->automationIdentity == 0 && loadedLfo->lfoRate == 123456 && loadedLfo->lfoShape == 3);
	IdentitySource destinationLedger(50);
	IdentitySource preparedLedger = destinationLedger;
	GraphIdentityMetadata metadata{};
	assert(prepareFreshIdentities(loaded.graph, preparedLedger, metadata));
	assert(destinationLedger.highWater() == 50 && preparedLedger.highWater() == 51);
	assert(loadedLfo->automationIdentity == 51 && metadata.count == 1 && metadata.entries[0].module == 256);
	assert(source.graph.modules[source.graph.moduleCount - 1].automationIdentity == 9);
	// Native EQ and Delay automation are separate from these graph identities.
	assert(loaded.values[0].module == kEqualizerId && loaded.values[0].value == 23);
	assert(loaded.values[1].module == kDelayId && loaded.values[1].value == 42);
	IdentitySource exhausted(kMaxModuleIdentity);
	GraphPreset unchanged = loaded;
	GraphIdentityMetadata previous = metadata;
	assert(!prepareFreshIdentities(loaded.graph, exhausted, metadata));
	assert(exhausted.highWater() == kMaxModuleIdentity && loadedLfo->automationIdentity == 51);
	assert(same(unchanged, loaded) && metadata.highWater == previous.highWater && metadata.count == previous.count);
	// The caller would assign preparedLedger only when graph, settings, and
	// resources are committed together; a failed publication discards the copy.
	assert(destinationLedger.highWater() == 50);
}
