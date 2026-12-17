# Community Features reset

Resetting Community Features keeps non-overwriting backups of any existing settings files. A backup has the original
name followed by `.reset-NNN`, where `NNN` is a three-digit number. The current settings file is
`SETTINGS/CommunityFeatures.XML`; older cards may also have `CommunityFeatures.XML` at the SD card root.

If reset cannot finish, the Deluge keeps its current in-memory Community Features settings. On a 7SEG display:

- **FAIL** means the settings reset failed.
- **RSTR** means the reset failed and the root settings backup could not be restored automatically. Find the
  `CommunityFeatures.XML.reset-NNN` file at the SD card root and recover it as `CommunityFeatures.XML` after checking
  that doing so will not overwrite a file you need. Preserve the backup until you have checked the restored settings.

On OLED, the message describes the failure. With additional features that prepare state before reset, check their
settings after a failure; they may already have changed.
