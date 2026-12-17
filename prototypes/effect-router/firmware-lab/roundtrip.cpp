#include "fx_graph_preset.h"
#include "preset_xml_envelope.h"
#include <cassert>
#include <charconv>
#include <cstdlib>
#include <cstring>
#include <string>

extern "C" void freezeWithError(char const*) { std::abort(); }
FileWriter::FileWriter() : writeClusterBuffer(static_cast<char*>(std::malloc(65536))), bufferSize(65536) {}
FileWriter::~FileWriter() { std::free(writeClusterBuffer); }
int32_t FileWriter::bytesWritten() { return fileWriteBufferCurrentPos; }
void FileWriter::resetWriter() { fileWriteBufferCurrentPos = 0; fileTotalBytesWritten = 0; }
void FileWriter::writeByte(int8_t c) { assert(static_cast<unsigned>(fileWriteBufferCurrentPos) < bufferSize); writeClusterBuffer[fileWriteBufferCurrentPos++] = c; }
void FileWriter::writeChars(char const* s) { while (*s) writeByte(*s++); }
Error FileWriter::closeAfterWriting(char const*, char const*, char const*) { return Error::NONE; }
void intToString(int32_t v, char* out, int32_t) { auto r = std::to_chars(out, out + 15, v); *r.ptr = 0; }
void intToHex(uint32_t v, char* out, int32_t length) { for (int i = length - 1; i >= 0; --i) { out[i] = "0123456789ABCDEF"[v & 15]; v >>= 4; } out[length] = 0; }

class XMLMemoryReader : public XMLDeserializer {
public:
	void use(std::string& text) { reset(); memoryBased = true; fileClusterBuffer = text.data(); fileReadBufferCurrentPos = 0; currentReadBufferEndPos = text.size(); }
	bool reachedEnd() const { return reachedBufferEnd; }
};
using namespace deluge::fx_routing;

// Test-only whitelist: real integration must define every supported field and
// validate it for the owning module type and domain before publishing.
static bool validValue(const Patch& graph, const PresetValue& value) {
	for (unsigned i = 0; i < graph.moduleCount; ++i) {
		const auto& module = graph.modules[i];
		if (module.id == value.module)
			return (module.type == ModuleType::Equalizer && value.field == 1)
			       || (module.type == ModuleType::Delay && value.field == 2);
	}
	return false;
}
static bool complete(const GraphPreset& preset) { return preset.valueCount == 2; }
static bool same(const GraphPreset& left, const GraphPreset& right) {
	if (left.graph.moduleCount != right.graph.moduleCount || left.graph.cableCount != right.graph.cableCount
	    || left.valueCount != right.valueCount) return false;
	// Codec order is canonical by module ID and cable endpoints; compare the
	// resulting objects by identity rather than their array positions.
	for (unsigned i = 0; i < left.graph.moduleCount; ++i) {
		const auto& a = left.graph.modules[i];
		bool found = false;
		for (unsigned j = 0; j < right.graph.moduleCount; ++j) {
			const auto& b = right.graph.modules[j];
			if (a.id == b.id && a.type == b.type && a.page == b.page && a.column == b.column && a.row == b.row
			    && a.color == b.color && a.lfoRate == b.lfoRate && a.lfoShape == b.lfoShape) found = true;
		}
		if (!found) return false;
	}
	for (unsigned i = 0; i < left.graph.cableCount; ++i) {
		const auto& a = left.graph.cables[i];
		bool found = false;
		for (unsigned j = 0; j < right.graph.cableCount; ++j) {
			const auto& b = right.graph.cables[j];
			if (a.from == b.from && a.to == b.to && a.gainMilliDb == b.gainMilliDb && a.muted == b.muted) found = true;
		}
		if (!found) return false;
	}
	for (unsigned i = 0; i < left.valueCount; ++i)
		if (left.values[i].module != right.values[i].module || left.values[i].field != right.values[i].field
		    || left.values[i].value != right.values[i].value) return false;
	return true;
}
static ::Error readXml(std::string text, GraphPreset& result, RoutingState::Domain domain = RoutingState::Domain::Audio) {
	PresetXmlEnvelope envelope;
	if (!envelope.feed(text.data(), text.size()) || !envelope.complete()) return ::Error::FILE_CORRUPTED;
	XMLMemoryReader reader;
	reader.use(text);
	if (std::strcmp(reader.readNextTagOrAttributeName(), "fxRoutingPreset")) return ::Error::FILE_CORRUPTED;
	return readPresetBody(reader, result, domain, validValue, complete, [&] { return !reader.reachedEnd(); });
}
static ::Error readJson(std::string text, GraphPreset& result, RoutingState::Domain domain = RoutingState::Domain::Audio) {
	JsonDeserializer reader(reinterpret_cast<uint8_t*>(text.data()), text.size());
	if (!reader.match('{') || std::strcmp(reader.readNextTagOrAttributeName(), "fxRoutingPreset")) return ::Error::FILE_CORRUPTED;
	GraphPreset candidate{};
	auto error = readPresetBody(reader, candidate, domain, validValue, complete, [] { return true; });
	if (error != ::Error::NONE || !reader.match('}')) return ::Error::FILE_CORRUPTED;
	result = candidate;
	return ::Error::NONE;
}
int main() {
	const std::string streamedXml = "<?xml version=\"1.0\"?><fxRoutingPreset><!-- check -->"
	                                "<fxRouting value=\"quoted > text\"/><fxValues/></fxRoutingPreset>";
	PresetXmlEnvelope streamed;
	for (char c : streamedXml) assert(streamed.feed(&c, 1));
	assert(streamed.complete());
	const std::string badNest = "<fxRoutingPreset><fxRouting></wrong></fxRoutingPreset>";
	PresetXmlEnvelope badEnvelope;
	assert(!badEnvelope.feed(badNest.data(), badNest.size()) || !badEnvelope.complete());
	GraphPreset expected{};
	expected.graph = RoutingState::defaultPatch();
	expected.valueCount = 2;
	expected.values[0] = {kEqualizerId, 1, -123456789};
	expected.values[1] = {kDelayId, 2, 123456789};
	GraphPreset invalidCount = expected;
	invalidCount.valueCount = 255;
	XMLSerializer invalidWriter;
	assert(!writePresetBody(invalidWriter, invalidCount) && invalidWriter.bytesWritten() == 0);
	XMLSerializer xml;
	xml.writeOpeningTagBeginning("fxRoutingPreset"); xml.writeOpeningTagEnd();
	writePresetBody(xml, expected); xml.writeClosingTag("fxRoutingPreset");
	std::string bytes(xml.getBufferPtr(), xml.bytesWritten());
	GraphPreset restored{};
	assert(readXml(bytes, restored) == ::Error::NONE && same(expected, restored));
	std::string noTrailingWhitespace = bytes;
	while (!noTrailingWhitespace.empty() && (noTrailingWhitespace.back() == '\n' || noTrailingWhitespace.back() == ' '))
		noTrailingWhitespace.pop_back();
	GraphPreset noTrailingResult{};
	assert(readXml(noTrailingWhitespace, noTrailingResult) == ::Error::NONE && same(expected, noTrailingResult));
	JsonSerializer json;
	json.write("{"); json.writeOpeningTagBeginning("fxRoutingPreset"); json.writeOpeningTagEnd();
	writePresetBody(json, expected); json.writeClosingTag("fxRoutingPreset"); json.write("}");
	std::string jsonBytes(json.getBufferPtr(), json.bytesWritten());
	GraphPreset jsonRestored{};
	assert(readJson(jsonBytes, jsonRestored) == ::Error::NONE && same(expected, jsonRestored));
	GraphPreset soundPreset = expected;
	soundPreset.graph = RoutingState::defaultPatch(RoutingState::Domain::Sound);
	XMLSerializer soundXml;
	soundXml.writeOpeningTagBeginning("fxRoutingPreset"); soundXml.writeOpeningTagEnd();
	writePresetBody(soundXml, soundPreset); soundXml.writeClosingTag("fxRoutingPreset");
	std::string soundBytes(soundXml.getBufferPtr(), soundXml.bytesWritten());
	GraphPreset soundRestored{};
	assert(readXml(soundBytes, soundRestored, RoutingState::Domain::Sound) == ::Error::NONE
	       && same(soundPreset, soundRestored));
	GraphPreset modulated = soundPreset;
	auto& lfo = modulated.graph.modules[modulated.graph.moduleCount++];
	lfo = {.id = 256, .type = ModuleType::Lfo, .page = 2, .column = 0, .row = 0, .lfoRate = 123456, .lfoShape = 3};
	modulated.graph.cables[modulated.graph.cableCount++] = {{256, Port::ControlOutput}, {kEqualizerId, Port::EqualizerBass}, -37, false};
	XMLSerializer lfoXml;
	lfoXml.writeOpeningTagBeginning("fxRoutingPreset"); lfoXml.writeOpeningTagEnd();
	writePresetBody(lfoXml, modulated); lfoXml.writeClosingTag("fxRoutingPreset");
	std::string lfoBytes(lfoXml.getBufferPtr(), lfoXml.bytesWritten());
	GraphPreset lfoRestored{};
	assert(readXml(lfoBytes, lfoRestored, RoutingState::Domain::Sound) == ::Error::NONE && same(modulated, lfoRestored));
	JsonSerializer lfoJson;
	lfoJson.write("{"); lfoJson.writeOpeningTagBeginning("fxRoutingPreset"); lfoJson.writeOpeningTagEnd();
	writePresetBody(lfoJson, modulated); lfoJson.writeClosingTag("fxRoutingPreset"); lfoJson.write("}");
	std::string lfoJsonBytes(lfoJson.getBufferPtr(), lfoJson.bytesWritten());
	GraphPreset lfoJsonRestored{};
	assert(readJson(lfoJsonBytes, lfoJsonRestored, RoutingState::Domain::Sound) == ::Error::NONE && same(modulated, lfoJsonRestored));

	GraphPreset unchanged = expected;
	std::string truncated = bytes;
	truncated.erase(truncated.find("</fxRoutingPreset>"));
	assert(readXml(truncated, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	std::string wrongClose = bytes;
	const auto wrongClosePosition = wrongClose.find("</fxRoutingPreset>");
	assert(wrongClosePosition != std::string::npos);
	wrongClose.replace(wrongClosePosition, std::strlen("</fxRoutingPreset>"), "</wrongTag>");
	assert(readXml(wrongClose, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	truncated = jsonBytes;
	truncated.pop_back();
	assert(readJson(truncated, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	std::string bad = bytes;
	auto index = bad.find("v0_f=\"1\""); assert(index != std::string::npos); bad.replace(index, 8, "v0_f=\"9\"");
	assert(readXml(bad, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	bad = bytes; index = bad.find("v1_m=\"3\""); assert(index != std::string::npos); bad.replace(index, 8, "v1_m=\"2\"");
	index = bad.find("v1_f=\"2\""); assert(index != std::string::npos); bad.replace(index, 8, "v1_f=\"1\"");
	assert(readXml(bad, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	bad = bytes; index = bad.find("v0_v=\"-123456789\""); assert(index != std::string::npos); bad.replace(index, 17, "v0_v=\"oops\"");
	assert(readXml(bad, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	bad = bytes; index = bad.find("count=\"2\""); assert(index != std::string::npos); bad.replace(index, 9, "count=\"1\"");
	assert(readXml(bad, unchanged) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
	assert(readXml(bytes, unchanged, RoutingState::Domain::Sound) == ::Error::FILE_CORRUPTED && same(expected, unchanged));
}
