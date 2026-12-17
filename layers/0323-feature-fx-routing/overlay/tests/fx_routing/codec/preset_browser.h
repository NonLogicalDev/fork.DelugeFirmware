// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gui/ui/fx_routing_preset.h"
#include "storage/fx_routing_preset_xml.h"
#include <algorithm>

namespace card {
std::string bytes;
std::string readBuffer;
XMLMemoryReader reader;
bool readFailure{}, closeFailure{};
unsigned closes{};
}

const char* kFirmwareVersionStringShort = "c1.3.1";
XMLSerializer smSerializer;
JsonDeserializer smJsonDeserializer;
FileDeserializer* activeDeserializer = &card::reader;

Error FileWriter::closeAfterWriting(char const* path, char const* start, char const* end) {
	if (!path) return Error::NONE;
	card::bytes.assign(writeClusterBuffer, bytesWritten());
	assert(card::bytes.starts_with(start) && card::bytes.ends_with(end));
	return Error::NONE;
}
FRESULT FileReader::closeWriter() {
	assert(readFIL.fptr == 7);
	++card::closes;
	return card::closeFailure ? FR_DISK_ERR : FR_OK;
}
FRESULT f_lseek(FIL* file, FSIZE_t offset) {
	file->fptr = offset;
	return FR_OK;
}
FRESULT f_read(FIL* file, void* target, UINT size, UINT* count) {
	if (card::readFailure) return FR_DISK_ERR;
	*count = std::min<size_t>(size, card::bytes.size() - file->fptr);
	std::memcpy(target, card::bytes.data() + file->fptr, *count);
	file->fptr += *count;
	return FR_OK;
}
Error StorageManager::createXMLFile(const char* path, XMLSerializer& writer, bool overwrite, bool) {
	assert(!std::strcmp(path, "FXROUTING/FX001.XML"));
	if (!card::bytes.empty() && !overwrite) return Error::FILE_ALREADY_EXISTS;
	writer.reset();
	writer.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
	return Error::NONE;
}
Error StorageManager::openDelugeFile(FileItem*, const char* root, const char*, bool) {
	// The XML reader terminates strings in its cluster buffer, never in the stored file.
	card::readBuffer = card::bytes;
	card::reader.use(card::readBuffer);
	card::reader.readFIL.fptr = 7;
	return !std::strcmp(card::reader.readNextTagOrAttributeName(), root) ? Error::NONE : Error::FILE_CORRUPTED;
}

namespace deluge::l10n {
enum class String { STRING_FOR_NL_FX_SAVE_ROUTING, STRING_FOR_NL_FX_LOAD_ROUTING };
inline const char* get(String) { return "FX"; }
}
namespace deluge::fx_routing {
struct String {
	std::string text;
	void set(const char* value) { text = value; }
	const char* get() const { return text.c_str(); }
	int getLength() const { return text.size(); }
};
struct Item { bool isFolder{}; String filename; };
enum class UIType { SAVE_FX_ROUTING_PRESET, LOAD_FX_ROUTING_PRESET };
enum class OutputType { NONE };
struct Screens {
	::Error error{};
	void displayError(::Error value) { error = value; }
} screen;
auto* display = &screen;
struct Browser {
	OutputType outputTypeToLoad{};
	const char* filePrefix{};
	const char* title{};
	String enteredText, currentDir;
	int enteredTextEditPos{};
	bool visible{};
	virtual bool opened() { return true; }
	virtual UIType getUIType() = 0;
	virtual void enterKeyPress() {}
	void close() { visible = false; }
	void focusRegained() {}
	::Error beginSlotSession() { return ::Error::NONE; }
	::Error createFoldersRecursiveIfNotExists(const char* directory) {
		assert(!std::strcmp(directory, "FXROUTING"));
		return ::Error::NONE;
	}
	::Error arrivedInNewFolder(int, const char*, const char*) { return ::Error::NONE; }
	::Error goIntoFolder(const char*) { return ::Error::NONE; }
	::Error getCurrentFilePath(String* path) {
		path->text = currentDir.text + "/" + enteredText.text + ".XML";
		return ::Error::NONE;
	}
	Item item;
	Item* getCurrentFileItem() { return &item; }
};
struct SaveUI : Browser { virtual bool performSave(bool) = 0; };
struct LoadUI : Browser {};
bool openUI(Browser* ui) { return ui->visible = ui->opened(); }
bool isUIOpen(Browser* ui) { return ui->visible; }
namespace StorageManager {
using ::StorageManager::createXMLFile;
::Error openDelugeFile(Item*, const char* name) { return ::StorageManager::openDelugeFile(nullptr, name); }
}
}
namespace deluge::gui::context_menu {
struct Confirm {
	deluge::fx_routing::SaveUI* currentSaveUI{};
	bool setupAndCheckAvailability() { return true; }
} overwriteFile;
bool openUI(Confirm*) { return true; }
}
#include "preset_handlers.inc"

static void testPresetBrowser() {
	using namespace deluge::fx_routing;
	static GraphPreset accepted;
	static int published = 0;
	static bool busy = false;
	auto validate = [](const GraphPreset& preset) { return preset.valueCount == 1; };
	auto load = [&] {
		return openRoutingPresetLoad(RoutingState::Domain::Audio,
			[](const Patch&, const PresetValue& value) { return value.module == kEqualizerId && value.field == 1; },
			validate, [](const GraphPreset& value) {
				if (busy) return false;
				accepted = value;
				++published;
				return true;
			});
	};
	GraphPreset snapshot{};
	snapshot.graph = RoutingState::defaultPatch();
	snapshot.graph.cables[0].gainMilliDb = -12000;
	addTestLfo(snapshot.graph);
	snapshot.valueCount = 1;
	snapshot.values[0] = {kEqualizerId, 1, -1234567};
	assert(openRoutingPresetSave(snapshot, validate));
	assert(!load());
	snapshot.values[0].value = 42;
	assert(saveUI.performSave(false) && !saveUI.visible);
	const auto original = card::bytes;
	assert(original.size() > 256 && original.find("-1234567") != std::string::npos);
	assert(load());
	auto enter = [] { static_cast<Browser&>(loadUI).enterKeyPress(); };
	enter();
	assert(!loadUI.visible && published == 1 && accepted.values[0].value == -1234567);
	assert(accepted.graph.cables[0].gainMilliDb == -12000);
	checkTestLfo(accepted.graph, false);
	assert(card::bytes == original);
	assert(openRoutingPresetSave(snapshot, validate));
	assert(saveUI.performSave(false) && saveUI.visible && card::bytes == original);
	assert(deluge::gui::context_menu::overwriteFile.currentSaveUI == &saveUI);
	saveUI.close();
	assert(card::bytes == original);
	assert(openRoutingPresetSave(snapshot, validate));
	assert(saveUI.performSave(false));
	assert(saveUI.performSave(true) && !saveUI.visible && card::bytes != original);
	assert(load());
	assert(!openRoutingPresetSave(snapshot, validate));
	const auto good = card::bytes;
	auto reject = [&] {
		auto closes = card::closes;
		enter();
		assert(card::closes == closes + 1 && loadUI.visible && published == 1 && accepted.values[0].value == -1234567);
	};
	card::bytes.resize(good.size() - 6);
	reject();
	auto corrupt = [&](const char* before, const char* after) {
		card::bytes = good;
		const size_t pos = card::bytes.find(before);
		assert(pos != std::string::npos);
		card::bytes.replace(pos, std::strlen(before), after);
		reject();
	};
	corrupt("nl-save-schema-4", "nl-save-schema-5");
	assert(screen.error == ::Error::FILE_FIRMWARE_VERSION_TOO_NEW);
	corrupt("v0_f=\"1\"", "v0_f=\"63\"");
	corrupt("v0_v=\"42\"", "v0_v=\"42\" v0_v=\"7\"");
	corrupt("</fxRoutingPreset>", "</wrongRoot>");
	card::bytes = good;
	card::readFailure = true; reject(); card::readFailure = false;
	card::closeFailure = true; reject(); card::closeFailure = false;
	busy = true; reject(); busy = false;
	enter();
	assert(published == 2 && accepted.values[0].value == 42 && !loadUI.visible);
	std::puts("FX browser: snapshot, overwrite, load, rejection and retry passed");
}
