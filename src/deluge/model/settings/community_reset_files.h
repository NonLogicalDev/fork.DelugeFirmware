// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstring>
namespace deluge::settings {
enum class FileAction { Done, Missing, Exists, Failed };
enum class ResetFilesResult { Success, Failed, RecoveryNeeded };
inline constexpr const char* kLegacyCommunityFile = "CommunityFeatures.XML";

template <size_t N, typename Rename>
FileAction backupCommunityFile(const char* path, char (&destination)[N], Rename&& rename) {
	const size_t length = strlen(path);
	if (length + 10 >= N) return FileAction::Failed;
	memcpy(destination, path, length);
	memcpy(destination + length, ".reset-", 7);
	for (int suffix = 0; suffix < 1000; ++suffix) {
		destination[length + 7] = '0' + suffix / 100;
		destination[length + 8] = '0' + (suffix / 10) % 10;
		destination[length + 9] = '0' + suffix % 10;
		destination[length + 10] = 0;
		const auto result = rename(path, destination);
		if (result != FileAction::Exists) return result;
	}
	return FileAction::Failed;
}
// Both files move to unique, non-overwriting backups. A failed second move
// restores the legacy file; a failed rollback leaves its backup recoverable.
template <typename Backup, typename Restore>
ResetFilesResult resetCommunitySettingsFiles(Backup&& backup, Restore&& restore, const char* currentPath) {
	const auto moved = backup(kLegacyCommunityFile, true);
	if (moved == FileAction::Failed || moved == FileAction::Exists) return ResetFilesResult::Failed;
	const auto current = backup(currentPath, false);
	if (current == FileAction::Failed || current == FileAction::Exists) {
		if (moved == FileAction::Done && !restore())
			return ResetFilesResult::RecoveryNeeded;
		return ResetFilesResult::Failed;
	}
	return ResetFilesResult::Success;
}
} // namespace deluge::settings
