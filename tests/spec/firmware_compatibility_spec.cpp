#include "model/song/project_compatibility.h"
#include "storage/firmware_compatibility.h"
#include "cppspec.hpp"

namespace compatibility = deluge::firmware_compatibility;
namespace project = deluge::project_compatibility;

// clang-format off
describe firmware_compatibility("Firmware compatibility", $ {
	it("accepts only local schemas supported by the enabled layers", _ {
		auto current = FirmwareVersion::community({1, 3, 1});
		for (bool ignore : {false, true}) {
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-0", current, ignore))
			    .to_equal(Error::NONE);
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-1", current, ignore))
			    .to_equal(compatibility::kSupportedLocalSaveSchema >= 1 ? Error::NONE : Error::FILE_FIRMWARE_VERSION_TOO_NEW);
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-2", current, ignore))
			    .to_equal(compatibility::kSupportedLocalSaveSchema >= 2 ? Error::NONE : Error::FILE_FIRMWARE_VERSION_TOO_NEW);
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-3", current, ignore))
			    .to_equal(compatibility::kSupportedLocalSaveSchema >= 3 ? Error::NONE : Error::FILE_FIRMWARE_VERSION_TOO_NEW);
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-4", current, ignore))
			    .to_equal(compatibility::kSupportedLocalSaveSchema >= 4 ? Error::NONE : Error::FILE_FIRMWARE_VERSION_TOO_NEW);
			expect(compatibility::evaluateEarliestCompatibleFirmware("nl-save-schema-5", current, ignore))
			    .to_equal(Error::FILE_FIRMWARE_VERSION_TOO_NEW);
		}
	});
	it("fails closed on malformed local requirements", _ {
		auto current = FirmwareVersion::community({1, 3, 1});
		for (std::string_view requirement : {"", "n", "nl", "nl-", "nl-save", "nl-save-schema", "nl-save-schema1",
		                                     "nl-other-1", "nl-save-schema-", "nl-save-schema-01", "nl-save-schema-one",
		                                     "nl-save-schema-1-extra", "nl-save-schema-999999999999999999999999"}) {
			for (bool ignore : {false, true}) {
				expect(compatibility::evaluateEarliestCompatibleFirmware(requirement, current, ignore))
				    .to_equal(Error::FILE_FIRMWARE_VERSION_TOO_NEW);
			}
		}
	});
	it("keeps normal firmware version comparisons", _ {
		auto current = FirmwareVersion::community({1, 3, 1});
		expect(compatibility::evaluateEarliestCompatibleFirmware("4.1.0-alpha", current, false)).to_equal(Error::NONE);
		expect(compatibility::evaluateEarliestCompatibleFirmware("c1.3.2", current, false))
		    .to_equal(Error::FILE_FIRMWARE_VERSION_TOO_NEW);
		expect(compatibility::evaluateEarliestCompatibleFirmware("c1.3.2", current, true)).to_equal(Error::NONE);
	});
	it("retains the maximum required schema when combining independent owners", _ {
		project::LocalSaveSchemaRequirement requirement;
		requirement.include(project::LocalSaveSchema::EXTERNAL_STEP);
		requirement.include(project::LocalSaveSchema::NONE);
		requirement.include(project::LocalSaveSchema::CHOKE_GROUPS);
		requirement.include(project::LocalSaveSchema::EXTERNAL_STEP);
		expect(requirement.value()).to_equal(project::LocalSaveSchema::CHOKE_GROUPS);
		expect(project::earliestCompatibleFirmware(requirement.value())).to_equal(compatibility::kLocalSaveSchema2);
		requirement.include(project::LocalSaveSchema::FX_ROUTING);
		expect(project::earliestCompatibleFirmware(requirement.value())).to_equal(compatibility::kLocalSaveSchema3);
		requirement.include(project::LocalSaveSchema::SOUND_FX_ROUTING);
		expect(project::earliestCompatibleFirmware(requirement.value())).to_equal(compatibility::kLocalSaveSchema4);
	});
});
// clang-format on
CPPSPEC_SPEC(firmware_compatibility)
