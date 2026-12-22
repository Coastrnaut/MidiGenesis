# Data model (MG-1394)

- **MigrationCopyListing**: `directory`; `manifest` (MG-352 manifest) or `problem`. Newest first by date, then name.
- **RestoreReport** (MG-349): for a safety copy `manifest.backupId` is the copy's id, `manifest.createdAt` its date,
  `manifest.snapshot.workspaceId` the song's identity and `manifest.snapshot.schemaVersion` the old file version.
- **Event** `workspace.restored`: payload `backup` and `backupCreatedAt` as today, plus `fromFileVersion` for a safety copy.
