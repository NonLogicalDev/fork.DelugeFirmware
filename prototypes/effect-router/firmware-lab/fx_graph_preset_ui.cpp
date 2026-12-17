// SPDX-License-Identifier: GPL-3.0-or-later
#include "fx_graph_preset_ui.h"
#include "preset_native_params.h"
#include "preset_xml_envelope.h"
#include "gui/context_menu/overwrite_file.h"
#include "gui/l10n/l10n.h"
#include "gui/l10n/strings.h"
#include "gui/ui/load/load_ui.h"
#include "gui/ui/save/save_ui.h"
#include "hid/display/display.h"
#include "storage/file_item.h"
#include "storage/storage_manager.h"

namespace deluge::fx_routing {
namespace {
constexpr char kFolder[] = "FXROUTING";
// Load and save UIs cannot be open simultaneously. Reuse one buffer so the
// loader does not put another full graph on the device stack.
GraphPreset workspace{};

// Save and restore the underlying file position so the deserializer's loaded
// cluster and next physical read remain unchanged after this integrity check.
// This is control-side staging code; target card latency is not yet measured.
::Error verifyXmlEnvelope(FileDeserializer& reader) {
	FIL& file = reader.readFIL;
	const auto originalPosition = f_tell(&file);
	if (f_lseek(&file, 0) != FR_OK) return ::Error::SD_CARD;
	PresetXmlEnvelope envelope;
	char buffer[256];
	UINT read = 0;
	FRESULT result = FR_OK;
	do {
		result = f_read(&file, buffer, sizeof(buffer), &read);
		if (result != FR_OK || !envelope.feed(buffer, read)) break;
	} while (read);
	const bool complete = result == FR_OK && envelope.complete();
	if (f_lseek(&file, originalPosition) != FR_OK || result != FR_OK) return ::Error::SD_CARD;
	return complete ? ::Error::NONE : ::Error::FILE_CORRUPTED;
}

class GraphPresetSave final : public SaveUI {
public:
	bool opened() override {
		outputTypeToLoad = OutputType::NONE;
		filePrefix = "FX";
		title = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_SAVE_ROUTING);
		if (!SaveUI::opened()) return false;
		if (auto error = createFoldersRecursiveIfNotExists(kFolder); error != ::Error::NONE) {
			display->displayError(error); return false;
		}
		currentDir.set(kFolder);
		enteredText.set("FX001");
		enteredTextEditPos = enteredText.getLength();
		if (auto error = arrivedInNewFolder(0, enteredText.get(), kFolder); error != ::Error::NONE) {
			display->displayError(error); return false;
		}
		focusRegained(); return true;
	}
	bool performSave(bool mayOverwrite) override {
		String path;
		auto error = getCurrentFilePath(&path);
		if (error == ::Error::NONE) error = StorageManager::createXMLFile(path.get(), smSerializer, mayOverwrite, false);
		if (error == ::Error::FILE_ALREADY_EXISTS) {
			deluge::gui::context_menu::overwriteFile.currentSaveUI = this;
			if (deluge::gui::context_menu::overwriteFile.setupAndCheckAvailability()) {
				openUI(&deluge::gui::context_menu::overwriteFile); return true;
			}
			return false;
		}
		if (error != ::Error::NONE) { display->displayError(error); return false; }
		smSerializer.writeOpeningTagBeginning("fxRoutingPreset");
		smSerializer.writeFirmwareVersion();
		smSerializer.writeEarliestCompatibleFirmwareVersion("nl-save-schema-3");
		smSerializer.writeOpeningTagEnd();
		writePresetBody(smSerializer, workspace);
		smSerializer.writeClosingTag("fxRoutingPreset");
		error = smSerializer.closeFileAfterWriting(path.get(), "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n",
		                                           "</fxRoutingPreset>\n");
		if (error != ::Error::NONE) { display->displayError(error); return false; }
		close(); return true;
	}
	UIType getUIType() override { return UIType::SAVE_FX_ROUTING_PRESET; }
};

class GraphPresetLoad final : public LoadUI {
public:
	RoutingState::Domain domain = RoutingState::Domain::Audio;
	ValidatePresetValue validate{};
	ValidateCompletePreset validateComplete{};
	AcceptPreset accept{};
	bool opened() override {
		outputTypeToLoad = OutputType::NONE; filePrefix = "FX";
		title = deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_LOAD_ROUTING);
		if (auto error = beginSlotSession(); error != ::Error::NONE) { display->displayError(error); return false; }
		if (auto error = createFoldersRecursiveIfNotExists(kFolder); error != ::Error::NONE) {
			display->displayError(error); return false;
		}
		currentDir.set(kFolder);
		if (auto error = arrivedInNewFolder(0, nullptr, kFolder); error != ::Error::NONE) {
			display->displayError(error); return false;
		}
		focusRegained(); return true;
	}
	UIType getUIType() override { return UIType::LOAD_FX_ROUTING_PRESET; }
protected:
	void enterKeyPress() override {
		auto* item = getCurrentFileItem();
		if (!item) return;
		if (item->isFolder) {
			if (auto error = goIntoFolder(item->filename.get()); error != ::Error::NONE) display->displayError(error);
			return;
		}
		auto error = StorageManager::openDelugeFile(item, "fxRoutingPreset");
		if (error != ::Error::NONE) { display->displayError(error); return; }
		const bool json = activeDeserializer == &smJsonDeserializer;
		if (!json) error = verifyXmlEnvelope(*activeDeserializer);
		if (error != ::Error::NONE) {
			activeDeserializer->closeWriter(); display->displayError(error); return;
		}
		auto validInput = [&] { return json || !activeDeserializer->reachedReadEnd(); };
		error = readPresetBody(*activeDeserializer, workspace, domain, validate, validateComplete, validInput);
		if (error == ::Error::NONE && json && !activeDeserializer->match('}')) error = ::Error::FILE_CORRUPTED;
		if (activeDeserializer->closeWriter() != FR_OK && error == ::Error::NONE) error = ::Error::SD_CARD;
		if (error != ::Error::NONE) { display->displayError(error); return; }
		// Keep the browser open when the owner cannot publish the preset. It can
		// then report an error without losing the current selection and graph.
		if (!accept(workspace)) {
			display->displayPopup(deluge::l10n::get(deluge::l10n::String::STRING_FOR_NL_FX_LOAD_FAILED));
			return;
		}
		close();
	}
};

GraphPresetSave saveUI;
GraphPresetLoad loadUI;
} // namespace

bool openGraphPresetSave(const GraphPreset& snapshot, ValidateCompletePreset validate) {
	if (isUIOpen(&saveUI) || isUIOpen(&loadUI) || !validate || snapshot.graph.moduleCount > kMaxModules
	    || snapshot.graph.cableCount > kMaxCables || snapshot.valueCount > kMaxPresetValues
	    || !validate(snapshot)) return false;
	workspace = snapshot;
	return openUI(&saveUI);
}
bool openGraphPresetLoad(RoutingState::Domain domain, ValidatePresetValue validateValue,
                         ValidateCompletePreset validateComplete, AcceptPreset accept) {
	if (isUIOpen(&saveUI) || isUIOpen(&loadUI) || !validateValue || !validateComplete || !accept) return false;
	loadUI.domain = domain; loadUI.validate = validateValue; loadUI.validateComplete = validateComplete; loadUI.accept = accept;
	return openUI(&loadUI);
}
} // namespace deluge::fx_routing
