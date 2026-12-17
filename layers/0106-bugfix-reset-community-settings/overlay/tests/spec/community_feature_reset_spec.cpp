#include "model/settings/community_reset_files.h"
#include "cppspec.hpp"
#include <string_view>
#include <vector>

using namespace deluge::settings;
describe community_feature_reset("Community settings reset files", $ {
	it("uses a new backup name when earlier backups exist", _ {
		char destination[80]{};
		int calls = 0;
		auto rename = [&](const char*, const char*) { return ++calls < 3 ? FileAction::Exists : FileAction::Done; };
		expect(backupCommunityFile("CommunityFeatures.XML", destination, rename) == FileAction::Done).to_equal(true);
		expect(std::string_view(destination) == "CommunityFeatures.XML.reset-002").to_equal(true);
	});
	it("fails safely if every backup name is occupied", _ {
		char destination[80]{};
		int calls = 0;
		auto rename = [&](const char*, const char*) { ++calls; return FileAction::Exists; };
		expect(backupCommunityFile("CommunityFeatures.XML", destination, rename) == FileAction::Failed).to_equal(true);
		expect(calls).to_equal(1000);
	});
	it("backs up both paths, legacy first", _ {
		std::vector<std::string_view> paths;
		auto backup = [&](const char* path, bool) { paths.emplace_back(path); return FileAction::Done; };
		auto restore = [] { return true; };
		expect(resetCommunitySettingsFiles(backup, restore, "SETTINGS/CommunityFeatures.XML") == ResetFilesResult::Success)
		    .to_equal(true);
		expect(paths.size()).to_equal(size_t{2});
		expect(paths[0] == kLegacyCommunityFile).to_equal(true);
		expect(paths[1] == "SETTINGS/CommunityFeatures.XML").to_equal(true);
	});
	it("does not touch the current file when the legacy backup fails", _ {
		int calls = 0;
		auto backup = [&](const char*, bool) { ++calls; return FileAction::Failed; };
		expect(resetCommunitySettingsFiles(backup, [] { return true; }, "current") == ResetFilesResult::Failed)
		    .to_equal(true);
		expect(calls).to_equal(1);
	});
	it("restores the legacy file when the current backup fails", _ {
		int calls = 0, restores = 0;
		auto backup = [&](const char*, bool) { return ++calls == 1 ? FileAction::Done : FileAction::Failed; };
		auto restore = [&] { ++restores; return true; };
		expect(resetCommunitySettingsFiles(backup, restore, "current") == ResetFilesResult::Failed).to_equal(true);
		expect(restores).to_equal(1);
	});
	it("reports the recoverable backup if rollback fails", _ {
		int calls = 0;
		auto backup = [&](const char*, bool) { return ++calls == 1 ? FileAction::Done : FileAction::Failed; };
		expect(resetCommunitySettingsFiles(backup, [] { return false; }, "current") == ResetFilesResult::RecoveryNeeded)
		    .to_equal(true);
	});
	it("accepts already absent files", _ {
		auto backup = [](const char*, bool) { return FileAction::Missing; };
		expect(resetCommunitySettingsFiles(backup, [] { return true; }, "current") == ResetFilesResult::Success)
		    .to_equal(true);
	});
});

CPPSPEC_SPEC(community_feature_reset)
