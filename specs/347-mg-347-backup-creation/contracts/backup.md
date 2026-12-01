# Contract: backup creation (`midigenesis/workspace/backup.h`, mg_core)

```cpp
namespace mg::ws {
inline constexpr const char* kBackupManifestSchema = "mg.backup/1";
inline constexpr const char* kBackupDatabaseFile = "backup.sqlite";
inline constexpr const char* kBackupManifestFile = "manifest.json";
inline constexpr std::size_t kMaxBackupLabelBytes = 120;

enum class BackupReason { Manual, Scheduled, Named };
std::string_view backupReasonName(BackupReason);            // manual | scheduled | named
std::optional<BackupReason> backupReasonFromName(std::string_view);

struct SnapshotSummary { ... };   // data-model.md; operator==
struct BackupManifest { ... };    // data-model.md; operator==
std::string manifestToJson(const BackupManifest&);          // canonical bytes
Result<BackupManifest> manifestFromJson(std::string_view);  // ws.backup.manifest
Result<SnapshotSummary> summarizeSnapshot(StoreReader&);    // ws.store.not_supported without inventory()

// Opens a database file as a workspace store (SQLite adapter: sqliteStoreOpener()).
using StoreOpener = std::function<Result<std::unique_ptr<WorkspaceStore>>(const std::string& path, bool readOnly)>;

struct BackupRequest {
    std::string root;                 // created when missing; must be a directory
    BackupReason reason = BackupReason::Manual;
    std::string label;                // manifest only
    bool includeTranscripts = false;  // default: workspaceExportExclusions() scrubbed from the copy
    std::optional<UtcTime> now;       // default utcNow()
};
struct BackupInfo { std::string directory; BackupManifest manifest; };

Result<BackupInfo> createBackup(WorkspaceStore& live, const BackupRequest&, const StoreOpener&);
// Verifies a backup folder's copy against its manifest (hash, size, integrity, summary). Used by MG-349.
Status verifyBackupFolder(const std::string& directory, const StoreOpener&);

struct BackupListing { std::string directory; std::optional<BackupManifest> manifest; std::optional<Error> problem; };
Result<std::vector<BackupListing>> listBackups(const std::string& root);  // published folders, oldest name first
}
```

Errors: `ws.backup.root` (root is not a directory or cannot be created), `ws.backup.label`, `ws.backup.exists` (target
name exists), `ws.backup.io` (file system), `ws.backup.integrity` (copy problems listed in the message, count bounded),
`ws.backup.identity` (copy is another workspace), `ws.backup.mismatch`, `ws.backup.manifest`, `ws.store.not_supported`,
`ws.store.busy`, `ws.store.*`. Messages never contain absolute paths.

Postconditions: on success exactly one new folder `<root>/<name>/` with two files; on failure no new published folder
and no staging folder; the live store's records are unchanged in both cases.

## Storage port additions (`store.h`)

```cpp
struct SnapshotInventory { int schemaVersion; std::vector<RevisionId> revisions; std::vector<std::string> blobHashes;
                           std::size_t events, candidates, proposals, decisions, sessions, tasks; };
class StoreReader { virtual Result<SnapshotInventory> inventory(); };              // default ws.store.not_supported
class WorkspaceStore {
    virtual Status snapshotInto(const std::string& path, const std::vector<std::string>& scrubTables);  // default not_supported
    virtual Result<std::vector<std::string>> integrityProblems();                     // default not_supported
};
```

SQLite: `snapshotInto` refuses while a transaction is open (`ws.store.busy`) or when the path exists
(`ws.backup.exists`); runs `VACUUM INTO`, then on a separate connection to the copy only: deletes rows of
`scrubTables`, sets `journal_mode=DELETE`, `VACUUM`, closes.
