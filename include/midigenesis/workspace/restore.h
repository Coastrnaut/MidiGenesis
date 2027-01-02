#pragma once
// Restore verification (MG-349). Contract: specs/349-mg-349-restore-verification/contracts/restore.md; decision:
// autocreator.md section 5 item 5 ("Recovery browser offers inspect, resume, restore as new workspace, export; no
// destructive default"; "never overwrite original"). Before a backup is opened for restore everything is checked: the
// manifest's schema version (1..kSchemaVersion), the MG-347 folder verification (exact files, SHA-256 and size,
// integrity / foreign keys / blob re-hash, recomputed summary) and a decode of every stored version with all content it
// refers to. A restore creates a NEW workspace folder only: the verified file is copied into a staging folder next to the
// target, re-hashed, opened writable there (normal migrations), given a workspace.restored event, integrity-checked and
// published by renaming the staging folder. The backup and the original workspace are never opened writable; any failure
// leaves neither target nor staging folder. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/import_progress.h"

namespace mg::ws {

// The new folder of a restore or a salvage: a free place with a plain name, never inside `sourceDirectory`.
// Errors: ws.restore.exists, ws.restore.target.
Status checkRestoreTarget(const std::string& sourceDirectory, const std::string& targetDirectory);

struct BackupCheck {
    BackupManifest manifest;
    std::size_t versionsChecked = 0;
};
// Errors: ws.backup.* (MG-347), ws.restore.schema, ws.restore.content, ws.store.*. Never writes the backup.
// MG-3814: `observer` (optional, also below) hears the archive import's steps Verify, ReadVersions (per version) and
// Create; when it answers false the result is kImportCancelled and the usual clean-up has run.
Result<BackupCheck> verifyBackupForRestore(const std::string& backupDirectory, const StoreOpener& open, const ImportObserver& observer = {});

struct RestoreReport {
    BackupManifest manifest;
    std::string targetDirectory;
    std::size_t versionsChecked = 0;
    std::string head;  // main head of the restored workspace
};
// Errors: ws.restore.exists, ws.restore.target, ws.restore.io, the verification errors, ws.store.*.
Result<RestoreReport> restoreBackupAsNewWorkspace(const std::string& backupDirectory, const std::string& targetDirectory,
                                                  const std::string& databaseFileName,
                                                  const StoreOpener& open, std::optional<UtcTime> now = std::nullopt,
                                                  const ImportObserver& observer = {});

// MG-1394: restores a folder of either kind. A copy made before a file upgrade (MG-352, manifest mg.migration-backup/1) is
// checked like a backup (parts, size, hash, integrity, every version decoded) and becomes a new workspace the same way; its
// workspace.restored event also carries fromFileVersion. Any other folder goes to restoreBackupAsNewWorkspace. The copy is
// only read; a target inside it is refused. Errors: also ws.migration.*.
Result<RestoreReport> restoreCopyAsNewWorkspace(const std::string& copyDirectory, const std::string& targetDirectory,
                                                const std::string& databaseFileName,
                                                const StoreOpener& open, std::optional<UtcTime> now = std::nullopt,
                                                const ImportObserver& observer = {});

}  // namespace mg::ws
