#pragma once
// Backup creation (MG-347). Contract: specs/347-mg-347-backup-creation/contracts/backup.md; decision: autocreator.md
// section 5 item 5 ("Backups use online backup/consistent snapshot, verify hashes and integrity, never copy only live
// DB"; "excludes keys and raw transcripts by default") and docs/lab/engineering/rounds/round3/adr/0001-workspace.md "Durability and backup".
// A backup is a consistent snapshot written by the store itself into a new file (SQLite: VACUUM INTO), never a copy of
// the live database file. createBackup stages it in <root>/.staging-<name>/, scrubs the export-excluded transcript tables
// from the copy only (unless asked to keep them), hashes the file, opens the copy read-only through the caller's opener,
// runs the store's integrity report, recomputes the snapshot summary from the copy, checks the workspace identity, writes
// manifest.json (mg.backup/1), re-hashes the file and publishes by renaming the staging folder to <root>/<name>/. Any
// failure removes the staging folder; nothing is ever overwritten and the live store is never written. Part of mg_core:
// no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kBackupManifestSchema = "mg.backup/1";
inline constexpr const char* kBackupDatabaseFile = "backup.sqlite";
inline constexpr const char* kBackupManifestFile = "manifest.json";
inline constexpr const char* kBackupDirectoryName = "backups";  // default root: <workspace>/backups
inline constexpr std::size_t kMaxBackupLabelBytes = 120;
// MG-4084: the largest manifest a backup writes (every reader, also older programs, accepts it) and the cap of the
// backup manifest entry in a portable archive.
inline constexpr std::size_t kMaxManifestBytes = 64u * 1024u * 1024u;
// MG-4084: the largest manifest read from a backup folder on this computer (folders written by earlier programs could
// pass 64 MiB). The file size limit and the JSON reading limits are raised together.
inline constexpr std::size_t kMaxFolderManifestBytes = 256u * 1024u * 1024u;
// MG-4084: said when a backup is written without its (optional) history description because it was too large.
inline constexpr const char* kHistoryLeftOutNote = "history description left out: too large";

enum class BackupReason { Manual, Scheduled, Named };
std::string_view backupReasonName(BackupReason r);  // manual | scheduled | named
std::optional<BackupReason> backupReasonFromName(std::string_view name);

struct BackupBranch {
    std::string name, id, head;  // head empty when the branch has none
    bool operator==(const BackupBranch&) const = default;
};

struct SnapshotSummary {
    std::string workspaceId;
    int schemaVersion = 0;
    std::vector<BackupBranch> branches;  // sorted by name
    std::vector<std::string> revisions;  // version ids in sequence order
    std::size_t blobCount = 0;
    std::string blobDigest;              // SHA-256 hex over the sorted blob hashes joined by "\n"
    std::size_t events = 0, candidates = 0, proposals = 0, decisions = 0, sessions = 0, tasks = 0;
    // MG-390: the whole version history (graph, heads, names, removed sequences, referenced objects); absent in manifests
    // written before MG-390, which verify as before.
    std::optional<HistoryManifest> history;
    bool operator==(const SnapshotSummary&) const = default;
};

struct BackupManifest {
    std::string backupId;  // = folder name
    UtcTime createdAt;
    BackupReason reason = BackupReason::Manual;
    std::string label;
    std::string file = kBackupDatabaseFile;
    std::string fileSha256;
    std::uint64_t fileBytes = 0;
    std::vector<std::string> excluded;  // tables scrubbed from the copy
    SnapshotSummary snapshot;
    bool operator==(const BackupManifest&) const = default;
};

std::string manifestToJson(const BackupManifest& m);  // canonical bytes (sorted keys)
// ws.backup.manifest. MG-4084: refuses text larger than `limit` and parses with JSON limits raised to match it.
Result<BackupManifest> manifestFromJson(std::string_view text, std::size_t limit = kMaxFolderManifestBytes);
// MG-4084: the one reading step for a backup folder's manifest.json (listing, verification, restore and the read-back
// of a new backup). Errors: ws.backup.missing, ws.backup.manifest, ws.backup.io.
Result<BackupManifest> readBackupManifest(const std::string& directory, std::size_t limit = kMaxFolderManifestBytes);
// Reads identity, branches and the store inventory. Errors: ws.store.not_supported (no inventory), ws.store.*.
Result<SnapshotSummary> summarizeSnapshot(StoreReader& reader);

// MG-624: named exclusion for local-only drafts: `draft` blobs that an event names in its "localOnlyDraft" field (refused
// LLM plan texts and the person's unaccepted edits of them) and that no checkpoint references. Applied to the copy only.
inline constexpr const char* kLocalOnlyDraftsExclusion = "local_only_drafts";
// MG-4207: named exclusion for the records of AI exchanges without text (provider_audit and the events stored with its
// rows). Not part of workspaceExportExclusions(): archives written earlier hold the records and stay valid.
inline constexpr const char* kExchangeRecordsExclusion = "provider_audit";

// Opens a database file as a workspace store (SQLite adapter: sqliteStoreOpener() in sqlite_store.h).
using StoreOpener = std::function<Result<std::unique_ptr<WorkspaceStore>>(const std::string& path, bool readOnly)>;

// A backup or archive copy opened for checking. A copy written at an older schema cannot be opened read-only (its upgrade
// would write), so it is opened through a private upgraded copy in a temporary folder that is removed with this object;
// the checked file itself is never written. upgradedFrom is the copy's own schema (read from the file header) when that
// happened, 0 when the copy was opened as it is. (MG-1718: the first migration after the cross-version archive fixture.)
// openEvents counts the events the private open itself appended (the durability.verified event of this machine's SQLite
// when it differs from the copy's latest, MG-337); they are not part of the copy, so its summary leaves them out.
struct BackupCopyStore {
    std::unique_ptr<WorkspaceStore> store;
    std::string scratch;  // the temporary folder of an upgraded copy, empty otherwise
    int upgradedFrom = 0;
    std::size_t openEvents = 0;
    BackupCopyStore() = default;
    BackupCopyStore(BackupCopyStore&& o) noexcept;
    BackupCopyStore& operator=(BackupCopyStore&& o) noexcept;
    BackupCopyStore(const BackupCopyStore&) = delete;
    BackupCopyStore& operator=(const BackupCopyStore&) = delete;
    ~BackupCopyStore();
};
// Errors: those of the opener, ws.backup.io (the temporary copy cannot be made).
Result<BackupCopyStore> openBackupCopy(const std::string& file, const StoreOpener& open);

struct BackupRequest {
    std::string root;                  // created when missing; must be a directory
    BackupReason reason = BackupReason::Manual;
    std::string label;                 // manifest only, never in paths; <= 120 bytes, no control characters
    bool includeTranscripts = false;   // default: workspaceExportExclusions() scrubbed from the copy
    bool includeLocalOnlyDrafts = true;  // MG-624: local backups keep local-only drafts like other drafts
    bool includeExchangeRecords = true;  // MG-4207: local backups keep them; false needs includeTranscripts = false
    std::optional<UtcTime> now;        // default utcNow()
    std::optional<std::string> name;   // test only: the folder name (still refused when it exists)
    // MG-4084 test only: a smaller manifest limit (the write decision and the read-back use it).
    std::size_t manifestLimit = kMaxManifestBytes;
    // MG-4084 test only: called at the steps "copied" (the database copy is in the staging folder), "manifest" (before
    // the manifest is written) and "written" (after it is written, before its read-back), with the staging folder. A
    // returned error fails the backup at that step; the staging folder is removed.
    std::function<std::optional<Error>(std::string_view step, const std::string& stagingDirectory)> faultForTest;
};
struct BackupInfo {
    std::string directory;  // <root>/<name>
    BackupManifest manifest;
    bool historyLeftOut = false;  // MG-4084: written without snapshot.history (kHistoryLeftOutNote)
};

// Errors: ws.backup.root, ws.backup.label, ws.backup.exists, ws.backup.io, ws.backup.integrity, ws.backup.identity,
// ws.backup.mismatch, ws.backup.manifest, ws.store.not_supported, ws.store.busy, ws.store.*. Messages carry no absolute
// paths. MG-4084: a manifest over request.manifestLimit is written without the history description (historyLeftOut);
// still over it, the backup is refused (before the copy when the live song already shows it). A backup is published
// only after readBackupManifest(staging, manifestLimit) gives back the written manifest.
Result<BackupInfo> createBackup(WorkspaceStore& live, const BackupRequest& request, const StoreOpener& open);
// Re-checks a published backup folder: manifest readable, exactly the two files, file hash and size, the store's
// integrity report on a read-only open, and the summary recomputed from the copy equal to the manifest's.
// Errors: ws.backup.manifest, ws.backup.missing, ws.backup.hash, ws.backup.integrity, ws.backup.mismatch, ws.store.*.
Result<BackupManifest> verifyBackupFolder(const std::string& directory, const StoreOpener& open);

struct BackupListing {
    std::string directory;
    std::optional<BackupManifest> manifest;
    std::optional<Error> problem;  // unreadable manifest: listed as invalid, never skipped
};
// Published folders (staging folders are not listed), ordered by name (= creation time). A missing root is empty.
Result<std::vector<BackupListing>> listBackups(const std::string& root);

// Folder name for a backup created at `t`: yyyymmddThhmmssmmmZ-<8 lowercase hex>.
std::string backupFolderName(UtcTime t, std::uint32_t random);

}  // namespace mg::ws
