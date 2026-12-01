# Contract: restore verification (`midigenesis/workspace/restore.h`, mg_core)

```cpp
namespace mg::ws {
struct BackupCheck { BackupManifest manifest; std::size_t versionsChecked = 0; };
// Errors: ws.backup.* (MG-347 checks), ws.restore.schema, ws.restore.content, ws.store.*. Never writes the backup.
Result<BackupCheck> verifyBackupForRestore(const std::string& backupDirectory, const StoreOpener& open);

struct RestoreReport { BackupManifest manifest; std::string targetDirectory; std::size_t versionsChecked = 0;
                       std::string head; };  // main head of the restored workspace
// Errors: ws.restore.exists, ws.restore.target, ws.restore.io, the verification errors, ws.store.*.
Result<RestoreReport> restoreBackupAsNewWorkspace(const std::string& backupDirectory, const std::string& targetDirectory,
                                                  const std::string& databaseFileName,  // the studio passes kDatabaseFileName
                                                  const StoreOpener& open, std::optional<UtcTime> now = std::nullopt);
}
```

Event `workspace.restored` (subject none, actor system): `{"backup": <backupId>, "backupCreatedAt": <utc>}`.

Studio: action `actionRestoreBackup` (File menu), `MainWindow::restoreBackup(QString backupDir, QString target)` returns
the plain result sentence (success or refusal reason).
