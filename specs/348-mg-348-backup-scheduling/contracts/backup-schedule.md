# Contract: backup scheduling (`midigenesis/workspace/backup_schedule.h`, mg_core)

```cpp
namespace mg::ws {
struct BackupPolicy { bool enabled = true; int intervalHours = 24; int keepScheduled = 7;
                      std::uint64_t quotaBytes = 1ull << 30; std::string root; };
Status validateBackupPolicy(const BackupPolicy&);  // ws.backup.policy

struct RotationInput { std::vector<BackupListing> backups; std::map<std::string, std::uint64_t> folderBytes;
                       std::set<std::string> liveRevisions; BackupPolicy policy; };
struct RotationPlan { std::vector<std::string> remove; std::size_t keptUnique = 0; std::uint64_t bytesAfter = 0;
                      bool overQuota = false; };
RotationPlan planRotation(const RotationInput&);   // pure

struct BackupStatus { ... };                       // data-model.md
std::string describeBackupStatus(const BackupStatus&, UtcTime now);  // plain sentence, no paths

class BackupScheduler {
public:
    // Errors: ws.backup.policy. The store must outlive the scheduler; calls run on the store's thread.
    static Result<BackupScheduler> create(WorkspaceStore& live, StoreOpener open, BackupPolicy policy);
    Status setPolicy(BackupPolicy policy);           // ws.backup.policy
    const BackupPolicy& policy() const;
    // Creates a scheduled backup when enabled and due (no scheduled backup newer than now - interval), then rotates.
    // Returns the created backup or nullopt (not due / disabled). A failure is returned and kept in the status.
    Result<std::optional<BackupInfo>> tick(UtcTime now);
    Result<BackupInfo> backupNow(UtcTime now, BackupReason reason, std::string label);  // manual or named
    Status refresh(UtcTime now);                       // re-reads the folder (count, bytes, next due)
    const BackupStatus& status() const;
};
}
```

Rotation removes only folders it listed under the policy root, by `std::filesystem::remove_all`; a removal failure is
reported in the status and stops the run. Nothing in the live song is written.

## Studio

- File > Back Up Now (`actionBackupNow`), File > Create Named Backup... (`actionBackupNamed`, asks a label), File >
  Backup Status... (`actionBackupStatus`, a message box with `describeBackupStatus`).
- Status bar label `backupStatusLabel` with accessible name "Backup status: ...", updated after every tick/backup.
- Timer: tick at attach and every 60 s while a workspace is attached; nothing runs without an attached workspace.
