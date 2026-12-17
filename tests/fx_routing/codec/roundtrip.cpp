#include "model/fx_routing/routing_state.h"
#include "model/song/project_compatibility.h"
#include "storage/firmware_compatibility.h"
#include "storage/fx_routing_codec.h"
#include <cassert>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" void freezeWithError(char const*) { std::abort(); }

FileWriter::FileWriter() : writeClusterBuffer(static_cast<char*>(std::malloc(65536))), bufferSize(65536) {}
FileWriter::~FileWriter() { std::free(writeClusterBuffer); }
int32_t FileWriter::bytesWritten() { return fileWriteBufferCurrentPos; }
void FileWriter::resetWriter() { fileWriteBufferCurrentPos = 0; fileTotalBytesWritten = 0; }
void FileWriter::writeByte(int8_t value) {
	assert(static_cast<unsigned>(fileWriteBufferCurrentPos) < bufferSize);
	writeClusterBuffer[fileWriteBufferCurrentPos++] = value;
}
void FileWriter::writeChars(char const* text) { while (*text) writeByte(*text++); }
#ifndef FX_BROWSER_REFERENCE
Error FileWriter::closeAfterWriting(char const*, char const*, char const*) { return Error::NONE; }
#endif
void intToString(int32_t value, char* out, int32_t) { auto result = std::to_chars(out, out + 15, value); *result.ptr = 0; }
void intToHex(uint32_t value, char* out, int32_t length) {
	for (int i = length - 1; i >= 0; --i) { out[i] = "0123456789ABCDEF"[value & 15]; value >>= 4; }
	out[length] = 0;
}

class XMLMemoryReader : public XMLDeserializer {
public:
	void use(std::string& text) {
		reset();
		memoryBased = true;
		fileClusterBuffer = text.data();
		fileReadBufferCurrentPos = 0;
		currentReadBufferEndPos = text.size();
	}
};

bool readPresetEnvelope(Deserializer& reader, bool json, deluge::fx_routing::Patch& result) {
	if (json && !reader.match('{')) return false;
	if (std::strcmp(reader.readNextTagOrAttributeName(), "fxRoutingPreset")) return false;
	reader.match('{');
	bool found = false;
	const char* tag;
	while (*(tag = reader.readNextTagOrAttributeName())) {
		if (!std::strcmp(tag, "fxRouting")) {
			if (found || deluge::fx_routing::readRouting(reader, result) != ::Error::NONE) return false;
			found = true;
		}
		else {
			auto error = reader.tryReadingFirmwareTagFromFile(tag);
			if (error != ::Error::NONE && error != ::Error::RESULT_TAG_UNUSED) return false;
			reader.exitTag();
		}
	}
	return found;
}

static void addTestLfo(deluge::fx_routing::Patch& patch) {
	using namespace deluge::fx_routing;
	assert(patch.moduleCount < kMaxModules && patch.cableCount < kMaxCables);
	patch.modules[patch.moduleCount++] = {.id = 256, .type = ModuleType::Lfo, .page = 3,
	                                     .runtimeIdentity = 991, .lfoRate = 0x00200000, .lfoShape = 3};
	patch.cables[patch.cableCount++] = {{256, Port::ControlOutput}, {kEqualizerId, Port::EqualizerBass}, -37, false};
}

static void checkTestLfo(const deluge::fx_routing::Patch& patch, bool live) {
	using namespace deluge::fx_routing;
	bool source = false, connection = false;
	for (int i = 0; i < patch.moduleCount; ++i) {
		const auto& module = patch.modules[i];
		if (module.type != ModuleType::Lfo) continue;
		assert(module.id == 256 && module.lfoRate == 0x00200000 && module.lfoShape == 3);
		assert((module.runtimeIdentity != 0) == live && module.runtimeIdentity != 991);
		source = true;
	}
	for (int i = 0; i < patch.cableCount; ++i) {
		const auto& cable = patch.cables[i];
		if (cable.from.port != Port::ControlOutput) continue;
		assert(cable.from.module == 256 && cable.to == (Endpoint{kEqualizerId, Port::EqualizerBass}));
		assert(cable.gainMilliDb == -37 && !cable.muted);
		connection = true;
	}
	assert(source && connection);
}

#ifdef FX_BROWSER_REFERENCE
#include "preset_browser.h"
#endif

#ifdef FX_KIT_REFERENCE
#include "kit_roundtrip.h"
#else
int main() {
#ifdef FX_BROWSER_REFERENCE
	testPresetBrowser();
#endif
	using namespace deluge::fx_routing;
	namespace project = deluge::project_compatibility;
	namespace compatibility = deluge::firmware_compatibility;
	project::LocalSaveSchemaRequirement combined;
	combined.include(project::LocalSaveSchema::EXTERNAL_STEP);
	combined.include(project::LocalSaveSchema::CHOKE_GROUPS);
	combined.include(project::LocalSaveSchema::FX_ROUTING);
	combined.include(project::LocalSaveSchema::SOUND_FX_ROUTING);
	assert(project::earliestCompatibleFirmware(combined.value()) == "nl-save-schema-4");
	assert(project::maximumRequiredSchema(project::LocalSaveSchema::CHOKE_GROUPS,
	                                      project::LocalSaveSchema::SOUND_FX_ROUTING)
	       == project::LocalSaveSchema::SOUND_FX_ROUTING);
	assert(project::maximumRequiredSchema(project::LocalSaveSchema::CHOKE_GROUPS,
	                                      project::LocalSaveSchema::NONE)
	       == project::LocalSaveSchema::CHOKE_GROUPS);
	const auto current = FirmwareVersion::community({1, 3, 1});
	for (bool ignore : {false, true}) {
		assert(compatibility::kSupportedLocalSaveSchema == 4);
		assert(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-4", current, ignore) == ::Error::NONE);
		assert(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-5", current, ignore)
		       == ::Error::FILE_FIRMWARE_VERSION_TOO_NEW);
	}
	char fieldName[7];
	for (const auto& [index, expected] : {std::pair{0, "c0_g"}, {9, "c9_g"}, {10, "c10_g"},
	                                     {19, "c19_g"}, {20, "c20_g"}, {99, "c99_g"},
	                                     {100, "c100_g"}, {255, "c255_g"}}) {
		routingFieldName(fieldName, 'c', index, 'g');
		assert(std::strcmp(fieldName, expected) == 0);
	}
	assert(RoutingState::isCanonical(RoutingState::defaultPatch()));
	assert(!RoutingState::isCanonical(RoutingState::fixedRenderPatch()));
	const auto fullDefault = RoutingState::defaultPatch();
	assert(routingLayoutValid(fullDefault));
	Plan fullPlan{};
	assert(compile(fullDefault, fullPlan) == deluge::fx_routing::Error::None);
	assert(fullPlan.legacyPreFXWithBusModFX && fullPlan.explicitReverb);
	const auto soundDefault = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	auto soundControl = soundDefault;
	addTestLfo(soundControl);
	XMLSerializer controlWriter;
	writeRouting(controlWriter, soundControl);
	std::string controlBytes(controlWriter.getBufferPtr(), controlWriter.bytesWritten());
	XMLMemoryReader controlReader;
	controlReader.use(controlBytes);
	assert(!std::strcmp(controlReader.readNextTagOrAttributeName(), "fxRouting"));
	Patch recalled{};
	assert(readRouting(controlReader, recalled, RoutingState::Domain::Sound) == ::Error::NONE);
	checkTestLfo(recalled, false);
	auto macro = soundDefault;
	macro.modules[macro.moduleCount++] = {.id = 257, .type = ModuleType::Value, .page = 3, .valuePercent = -42};
	macro.cables[macro.cableCount++] = {{257, Port::ControlOutput}, {kEqualizerId, Port::EqualizerTrebleFreq}, -50, false};
	macro.cables[macro.cableCount++] = {{257, Port::ControlOutput}, {kReverbSendId, Port::ReverbAmount}, 75, false};
	XMLSerializer macroWriter;
	writeRouting(macroWriter, macro);
	std::string macroBytes(macroWriter.getBufferPtr(), macroWriter.bytesWritten());
	XMLMemoryReader macroReader;
	macroReader.use(macroBytes);
	assert(!std::strcmp(macroReader.readNextTagOrAttributeName(), "fxRouting"));
	Patch restoredMacro{};
	assert(readRouting(macroReader, restoredMacro, RoutingState::Domain::Sound) == ::Error::NONE);
	assert(restoredMacro.moduleCount == macro.moduleCount && restoredMacro.cableCount == macro.cableCount);
	assert(restoredMacro.modules[macro.moduleCount - 1].valuePercent == -42);
	assert(restoredMacro.cables[macro.cableCount - 2].gainMilliDb == -50);
	assert(restoredMacro.cables[macro.cableCount - 1].gainMilliDb == 75);
	assert(routingLayoutValid(soundDefault));
	XMLSerializer soundXml;
	writeRouting(soundXml, soundDefault);
	std::string soundBytes(soundXml.getBufferPtr(), soundXml.bytesWritten());
	XMLMemoryReader soundReader;
	soundReader.use(soundBytes);
	assert(std::strcmp(soundReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch soundFromXml{};
	assert(readRouting(soundReader, soundFromXml, RoutingState::Domain::Sound) == ::Error::NONE);
	assert(RoutingState::isCanonical(soundFromXml, RoutingState::Domain::Sound));
	assert(!RoutingState::isCanonical(soundFromXml, RoutingState::Domain::Audio));
	JsonSerializer soundJson;
	soundJson.write("{");
	writeRouting(soundJson, soundDefault);
	soundJson.write("}");
	std::string soundJsonBytes(soundJson.getBufferPtr(), soundJson.bytesWritten());
	JsonDeserializer soundJsonReader(reinterpret_cast<uint8_t*>(soundJsonBytes.data()), soundJsonBytes.size());
	assert(soundJsonReader.match('{'));
	assert(std::strcmp(soundJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch soundFromJson{};
	assert(readRouting(soundJsonReader, soundFromJson, RoutingState::Domain::Sound) == ::Error::NONE);
	assert(RoutingState::isCanonical(soundFromJson, RoutingState::Domain::Sound));
	// Audio-only per-voice stages cannot be silently accepted by the Sound post-mix renderer.
	XMLSerializer audioXml;
	writeRouting(audioXml, fullDefault);
	std::string audioBytes(audioXml.getBufferPtr(), audioXml.bytesWritten());
	XMLMemoryReader audioAsSoundReader;
	audioAsSoundReader.use(audioBytes);
	assert(std::strcmp(audioAsSoundReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch unchangedSound = soundDefault;
	assert(readRouting(audioAsSoundReader, unchangedSound, RoutingState::Domain::Sound) == ::Error::FILE_CORRUPTED);
	assert(RoutingState::isCanonical(unchangedSound, RoutingState::Domain::Sound));
	JsonSerializer audioJson;
	audioJson.write("{");
	writeRouting(audioJson, fullDefault);
	audioJson.write("}");
	std::string audioJsonBytes(audioJson.getBufferPtr(), audioJson.bytesWritten());
	JsonDeserializer audioAsSoundJsonReader(reinterpret_cast<uint8_t*>(audioJsonBytes.data()), audioJsonBytes.size());
	assert(audioAsSoundJsonReader.match('{'));
	assert(std::strcmp(audioAsSoundJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	assert(readRouting(audioAsSoundJsonReader, unchangedSound, RoutingState::Domain::Sound) == ::Error::FILE_CORRUPTED);
	assert(RoutingState::isCanonical(unchangedSound, RoutingState::Domain::Sound));
	Patch customSound = soundDefault;
	customSound.modules[1].color = 7;
	customSound.cables[0].gainMilliDb = -12000;
	JsonSerializer customSoundJson;
	customSoundJson.write("{");
	writeRouting(customSoundJson, customSound);
	customSoundJson.write("}");
	std::string customSoundBytes(customSoundJson.getBufferPtr(), customSoundJson.bytesWritten());
	JsonDeserializer customSoundReader(reinterpret_cast<uint8_t*>(customSoundBytes.data()), customSoundBytes.size());
	assert(customSoundReader.match('{'));
	assert(std::strcmp(customSoundReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch customSoundResult{};
	assert(readRouting(customSoundReader, customSoundResult, RoutingState::Domain::Sound) == ::Error::NONE);
	assert(!RoutingState::isCanonical(customSoundResult, RoutingState::Domain::Sound));
	bool foundColor = false, foundGain = false;
	for (unsigned i = 0; i < customSoundResult.moduleCount; ++i)
		if (customSoundResult.modules[i].id == customSound.modules[1].id)
			foundColor = customSoundResult.modules[i].color == 7;
	for (unsigned i = 0; i < customSoundResult.cableCount; ++i)
		foundGain |= customSoundResult.cables[i].gainMilliDb == -12000;
	assert(foundColor && foundGain);
	Patch original = RoutingState::fixedRenderPatch();
	original.cables[0].gainMilliDb = -12000;
	original.cables[0].from.port = Port::LeftOutput;
	original.cables[0].to.port = Port::RightInput;
	original.modules[1].color = 7;
	// Equalizer shares Delay's coordinates on a different page; overlap is valid only across pages.
	original.modules[1].page = 1;
	original.modules[1].column = original.modules[2].column;
	original.modules[1].row = original.modules[2].row;
	assert(routingLayoutValid(original));
	Patch overlapping = original;
	overlapping.modules[1].page = 0;
	assert(!routingLayoutValid(overlapping));
	JsonSerializer json;
	json.write("{");
	writeRouting(json, original);
	json.write("}");
	std::string jsonBytes(json.getBufferPtr(), json.bytesWritten());
	JsonDeserializer jsonReader(reinterpret_cast<uint8_t*>(jsonBytes.data()), jsonBytes.size());
	assert(jsonReader.match('{'));
	assert(std::strcmp(jsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch fromJson{};
	assert(readRouting(jsonReader, fromJson) == ::Error::NONE);
	assert(fromJson.cables[0].gainMilliDb == -12000);
	assert(fromJson.cables[0].from.port == Port::LeftOutput && fromJson.cables[0].to.port == Port::RightInput);
	assert(fromJson.modules[1].page == 1);
	assert(fromJson.modules[1].color == 7);
	Patch withStutter = original;
	withStutter.modules[withStutter.moduleCount++] = {kStutterId, ModuleType::Stutter, 0, 0, 6};
	JsonSerializer stutterJson;
	stutterJson.write("{");
	writeRouting(stutterJson, withStutter);
	stutterJson.write("}");
	std::string stutterBytes(stutterJson.getBufferPtr(), stutterJson.bytesWritten());
	JsonDeserializer stutterReader(reinterpret_cast<uint8_t*>(stutterBytes.data()), stutterBytes.size());
	assert(stutterReader.match('{'));
	assert(std::strcmp(stutterReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch restoredStutter{};
	assert(readRouting(stutterReader, restoredStutter) == ::Error::NONE);
	assert(restoredStutter.moduleCount == 5 && restoredStutter.modules[4].type == ModuleType::Stutter);
	Patch withModFx = original;
	withModFx.modules[withModFx.moduleCount++] = {kModFxId, ModuleType::ModFX, 0, 0, 6};
	XMLSerializer modFxXml;
	writeRouting(modFxXml, withModFx);
	std::string modFxBytes(modFxXml.getBufferPtr(), modFxXml.bytesWritten());
	XMLMemoryReader modFxReader;
	modFxReader.use(modFxBytes);
	assert(std::strcmp(modFxReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch restoredModFx{};
	assert(readRouting(modFxReader, restoredModFx) == ::Error::NONE);
	assert(restoredModFx.moduleCount == 5 && restoredModFx.modules[4].type == ModuleType::ModFX);
	JsonSerializer modFxJson;
	modFxJson.write("{");
	writeRouting(modFxJson, withModFx);
	modFxJson.write("}");
	std::string modFxJsonBytes(modFxJson.getBufferPtr(), modFxJson.bytesWritten());
	JsonDeserializer modFxJsonReader(reinterpret_cast<uint8_t*>(modFxJsonBytes.data()), modFxJsonBytes.size());
	assert(modFxJsonReader.match('{'));
	assert(std::strcmp(modFxJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch restoredModFxJson{};
	assert(readRouting(modFxJsonReader, restoredModFxJson) == ::Error::NONE);
	assert(restoredModFxJson.moduleCount == 5 && restoredModFxJson.modules[4].type == ModuleType::ModFX);
	Patch withReverb = withModFx;
	withReverb.modules[withReverb.moduleCount++] = {kReverbSendId, ModuleType::ReverbSend, 2, 0, 0};
	withReverb.modules[withReverb.moduleCount++] = {kReverbBusId, ModuleType::ReverbBus, 2, 4, 0};
	withReverb.cables[withReverb.cableCount++] = {{kInputId, Port::LeftOutput}, {kReverbSendId, Port::LeftInput}, 0, false};
	withReverb.cables[withReverb.cableCount++] = {{kReverbSendId, Port::MonoOutput}, {kReverbBusId, Port::MonoInput}, -6000, true};
	withReverb.cables[withReverb.cableCount++] = {{kModFxId, Port::GrainReverb}, {kReverbBusId, Port::MonoInput}, -3000, false};
	auto checkReverb = [&](const Patch& p) {
		assert(p.moduleCount == withReverb.moduleCount && p.cableCount == withReverb.cableCount);
		assert(p.modules[5].type == ModuleType::ReverbSend && p.modules[6].type == ModuleType::ReverbBus);
		assert(p.modules[5].page == 2 && p.modules[6].column == 4);
		bool sendFound = false, grainFound = false;
		for (unsigned i = 0; i < p.cableCount; ++i) {
			const auto& cable = p.cables[i];
			if (cable.from == Endpoint{kReverbSendId, Port::MonoOutput})
				sendFound = cable.to == Endpoint{kReverbBusId, Port::MonoInput} && cable.muted && cable.gainMilliDb == -6000;
			if (cable.from == Endpoint{kModFxId, Port::GrainReverb})
				grainFound = cable.to == Endpoint{kReverbBusId, Port::MonoInput} && !cable.muted && cable.gainMilliDb == -3000;
		}
		assert(sendFound && grainFound);
	};
	XMLSerializer reverbXml;
	writeRouting(reverbXml, withReverb);
	std::string reverbXmlBytes(reverbXml.getBufferPtr(), reverbXml.bytesWritten());
	XMLMemoryReader reverbXmlReader;
	reverbXmlReader.use(reverbXmlBytes);
	assert(std::strcmp(reverbXmlReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch restoredReverbXml{};
	assert(readRouting(reverbXmlReader, restoredReverbXml) == ::Error::NONE);
	checkReverb(restoredReverbXml);
	JsonSerializer reverbJson;
	reverbJson.write("{");
	writeRouting(reverbJson, withReverb);
	reverbJson.write("}");
	std::string reverbJsonBytes(reverbJson.getBufferPtr(), reverbJson.bytesWritten());
	JsonDeserializer reverbJsonReader(reinterpret_cast<uint8_t*>(reverbJsonBytes.data()), reverbJsonBytes.size());
	assert(reverbJsonReader.match('{'));
	assert(std::strcmp(reverbJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch restoredReverbJson{};
	assert(readRouting(reverbJsonReader, restoredReverbJson) == ::Error::NONE);
	checkReverb(restoredReverbJson);
	Patch withPreFX = original;
	withPreFX.modules[withPreFX.moduleCount++] = {kSaturationId, ModuleType::Saturation, 3, 0, 0};
	withPreFX.modules[withPreFX.moduleCount++] = {kFiltersId, ModuleType::Filters, 3, 0, 1};
	withPreFX.modules[withPreFX.moduleCount++] = {kBitReductionId, ModuleType::BitReduction, 3, 0, 2};
	withPreFX.cables[withPreFX.cableCount++] = {{kInputId, Port::LeftOutput}, {kSaturationId, Port::LeftInput}, -3000, false};
	withPreFX.cables[withPreFX.cableCount++] = {{kSaturationId, Port::LeftOutput}, {kFiltersId, Port::RightInput}, 0, true};
	withPreFX.cables[withPreFX.cableCount++] = {{kFiltersId, Port::RightOutput}, {kBitReductionId, Port::RightInput}, 0, false};
	auto checkPreFX = [&](const Patch& p) {
		assert(p.moduleCount == withPreFX.moduleCount && p.cableCount == withPreFX.cableCount);
		assert(p.modules[4].type == ModuleType::Saturation && p.modules[5].type == ModuleType::Filters
		       && p.modules[6].type == ModuleType::BitReduction);
		bool muted = false, attenuated = false;
		for (unsigned i = 0; i < p.cableCount; ++i) {
			const auto& cable = p.cables[i];
			if (cable.from.module == kSaturationId) muted = cable.to.module == kFiltersId && cable.muted;
			if (cable.to.module == kSaturationId) attenuated = cable.gainMilliDb == -3000 && !cable.muted;
		}
		assert(muted && attenuated);
	};
	XMLSerializer preFxXml;
	writeRouting(preFxXml, withPreFX);
	std::string preFxXmlBytes(preFxXml.getBufferPtr(), preFxXml.bytesWritten());
	auto invalidPreFx = preFxXmlBytes;
	const auto preFxType = invalidPreFx.find("m4_t=\"8\"");
	assert(preFxType != std::string::npos);
	invalidPreFx.replace(preFxType, std::strlen("m4_t=\"8\""), "m4_t=\"11\"");
	XMLMemoryReader invalidPreFxReader;
	invalidPreFxReader.use(invalidPreFx);
	assert(std::strcmp(invalidPreFxReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch unchangedPreFx = original;
	assert(readRouting(invalidPreFxReader, unchangedPreFx) == ::Error::FILE_CORRUPTED);
	assert(unchangedPreFx.moduleCount == original.moduleCount);
	XMLMemoryReader preFxXmlReader;
	preFxXmlReader.use(preFxXmlBytes);
	assert(std::strcmp(preFxXmlReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch preFxFromXml{};
	assert(readRouting(preFxXmlReader, preFxFromXml) == ::Error::NONE);
	checkPreFX(preFxFromXml);
	JsonSerializer preFxJson;
	preFxJson.write("{");
	writeRouting(preFxJson, withPreFX);
	preFxJson.write("}");
	std::string preFxJsonBytes(preFxJson.getBufferPtr(), preFxJson.bytesWritten());
	JsonDeserializer preFxJsonReader(reinterpret_cast<uint8_t*>(preFxJsonBytes.data()), preFxJsonBytes.size());
	assert(preFxJsonReader.match('{'));
	assert(std::strcmp(preFxJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch preFxFromJson{};
	assert(readRouting(preFxJsonReader, preFxFromJson) == ::Error::NONE);
	checkPreFX(preFxFromJson);
	XMLSerializer xml;
	writeRouting(xml, original);
	std::string xmlBytes(xml.getBufferPtr(), xml.bytesWritten());
	Patch reordered = original;
	std::swap(reordered.modules[0], reordered.modules[3]);
	std::swap(reordered.cables[0], reordered.cables[2]);
	XMLSerializer reorderedXml;
	writeRouting(reorderedXml, reordered);
	assert(xmlBytes == std::string(reorderedXml.getBufferPtr(), reorderedXml.bytesWritten()));
	auto malformed = xmlBytes;
	XMLMemoryReader xmlReader;
	xmlReader.use(xmlBytes);
	assert(std::strcmp(xmlReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch fromXml{};
	assert(readRouting(xmlReader, fromXml) == ::Error::NONE);
	assert(fromXml.cables[0].gainMilliDb == -12000);
	assert(fromXml.cables[0].from.port == Port::LeftOutput && fromXml.cables[0].to.port == Port::RightInput);
	assert(fromXml.modules[1].page == 1);
	assert(fromXml.modules[1].color == 7);
	auto invalidColor = malformed; // The XML reader mutates its input buffer in place.
	auto color = invalidColor.find("m1_c=\"7\"");
	assert(color != std::string::npos);
	invalidColor.replace(color, std::strlen("m1_c=\"7\""), "m1_c=\"9\"");
	XMLMemoryReader colorReader;
	colorReader.use(invalidColor);
	assert(std::strcmp(colorReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch colorUnchanged = original;
	assert(readRouting(colorReader, colorUnchanged) == ::Error::FILE_CORRUPTED);
	assert(colorUnchanged.modules[1].color == 7);
	auto version = malformed.find("version=\"2\"");
	assert(version != std::string::npos);
	malformed.replace(version, std::strlen("version=\"2\""), "version=\"3\"");
	XMLMemoryReader badReader;
	badReader.use(malformed);
	assert(std::strcmp(badReader.readNextTagOrAttributeName(), "fxRouting") == 0);
	Patch unchanged = original;
	assert(readRouting(badReader, unchanged) == ::Error::FILE_CORRUPTED);
	assert(unchanged.cables[0].gainMilliDb == -12000);
	for (bool json : {false, true}) {
		auto empty = RoutingState::defaultPatch();
		empty.cableCount = 0;
		Patch decoded{};
		if (json) {
			JsonSerializer out;
			out.write("{");
			out.writeOpeningTagBeginning("fxRoutingPreset");
			out.writeEarliestCompatibleFirmwareVersion("nl-save-schema-3");
			writeRouting(out, empty);
			out.writeClosingTag("fxRoutingPreset");
			out.write("}");
			std::string bytes(out.getBufferPtr(), out.bytesWritten());
			JsonDeserializer reader(reinterpret_cast<uint8_t*>(bytes.data()), bytes.size());
			assert(readPresetEnvelope(reader, true, decoded));
		}
		else {
			XMLSerializer out;
			out.writeOpeningTagBeginning("fxRoutingPreset");
			out.writeEarliestCompatibleFirmwareVersion("nl-save-schema-3");
			out.writeOpeningTagEnd();
			writeRouting(out, empty);
			out.writeClosingTag("fxRoutingPreset");
			std::string bytes(out.getBufferPtr(), out.bytesWritten());
			XMLMemoryReader reader;
			reader.use(bytes);
			assert(readPresetEnvelope(reader, false, decoded));
		}
		assert(decoded.moduleCount == empty.moduleCount && decoded.cableCount == 0);
	}
	XMLSerializer xmlPreset;
	xmlPreset.writeOpeningTagBeginning("fxRoutingPreset");
	xmlPreset.writeEarliestCompatibleFirmwareVersion("nl-save-schema-3");
	xmlPreset.writeOpeningTagEnd();
	writeRouting(xmlPreset, original);
	xmlPreset.writeClosingTag("fxRoutingPreset");
	std::string presetXml(xmlPreset.getBufferPtr(), xmlPreset.bytesWritten());
	XMLMemoryReader xmlPresetReader;
	xmlPresetReader.use(presetXml);
	Patch loadedXmlPreset{};
	assert(readPresetEnvelope(xmlPresetReader, false, loadedXmlPreset));
	assert(loadedXmlPreset.cables[0].gainMilliDb == -12000);
	JsonSerializer jsonPreset;
	jsonPreset.write("{");
	jsonPreset.writeOpeningTagBeginning("fxRoutingPreset");
	jsonPreset.writeEarliestCompatibleFirmwareVersion("nl-save-schema-3");
	writeRouting(jsonPreset, original);
	jsonPreset.writeClosingTag("fxRoutingPreset");
	jsonPreset.write("}");
	std::string presetJson(jsonPreset.getBufferPtr(), jsonPreset.bytesWritten());
	JsonDeserializer jsonPresetReader(reinterpret_cast<uint8_t*>(presetJson.data()), presetJson.size());
	Patch loadedJsonPreset{};
	assert(readPresetEnvelope(jsonPresetReader, true, loadedJsonPreset));
	assert(loadedJsonPreset.cables[0].gainMilliDb == -12000);
	if constexpr (kMaxCables >= 28 && kMaxInstructions >= 64) {
		// Exercise actual serializer indices above 19 in an expanded-capacity host build.
		Patch many = RoutingState::fixedRenderPatch();
		many.cableCount = 0;
		auto connect = [&](uint16_t from, Port source, uint16_t to, Port destination) {
			many.cables[many.cableCount++] = {{from, source}, {to, destination}, 0, false};
		};
		for (auto source : {Port::LeftOutput, Port::RightOutput})
			for (auto target : {kEqualizerId, kDelayId, kOutputId})
				for (auto destination : {Port::LeftInput, Port::RightInput}) connect(kInputId, source, target, destination);
		for (auto source : {Port::LeftOutput, Port::RightOutput})
			for (auto target : {kDelayId, kOutputId})
				for (auto destination : {Port::LeftInput, Port::RightInput}) connect(kEqualizerId, source, target, destination);
		for (auto source : {Port::DelayMixLeft, Port::DelayMixRight, Port::DelayWetLeft, Port::DelayWetRight})
			for (auto destination : {Port::LeftInput, Port::RightInput}) connect(kDelayId, source, kOutputId, destination);
		assert(many.cableCount == 28);
		Plan plan{};
		assert(compile(many, plan) == deluge::fx_routing::Error::None);
		XMLSerializer manyXml;
		writeRouting(manyXml, many);
		std::string bytes(manyXml.getBufferPtr(), manyXml.bytesWritten());
		assert(bytes.find("c20_s=") != std::string::npos);
		XMLMemoryReader reader;
		reader.use(bytes);
		assert(std::strcmp(reader.readNextTagOrAttributeName(), "fxRouting") == 0);
		Patch restored{};
		assert(readRouting(reader, restored) == ::Error::NONE);
		assert(restored.cableCount == many.cableCount);
		for (unsigned i = 0; i < many.cableCount; ++i) {
			bool found = false;
			for (unsigned j = 0; j < restored.cableCount; ++j)
				found |= many.cables[i].from == restored.cables[j].from && many.cables[i].to == restored.cables[j].to;
			assert(found);
		}
		JsonSerializer manyJson;
		manyJson.write("{");
		writeRouting(manyJson, many);
		manyJson.write("}");
		std::string jsonText(manyJson.getBufferPtr(), manyJson.bytesWritten());
		assert(jsonText.find("c20_s") != std::string::npos);
		JsonDeserializer manyJsonReader(reinterpret_cast<uint8_t*>(jsonText.data()), jsonText.size());
		assert(manyJsonReader.match('{'));
		assert(std::strcmp(manyJsonReader.readNextTagOrAttributeName(), "fxRouting") == 0);
		Patch restoredJson{};
		assert(readRouting(manyJsonReader, restoredJson) == ::Error::NONE);
		assert(restoredJson.cableCount == many.cableCount);
		for (unsigned i = 0; i < many.cableCount; ++i) {
			bool found = false;
			for (unsigned j = 0; j < restoredJson.cableCount; ++j)
				found |= many.cables[i].from == restoredJson.cables[j].from && many.cables[i].to == restoredJson.cables[j].to;
			assert(found);
		}
	}
	std::puts("production XML and JSON serializer/reader round trips passed");
}
#endif
