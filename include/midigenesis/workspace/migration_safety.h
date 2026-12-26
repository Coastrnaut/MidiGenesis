#pragma once
// Migration safety (MG-352). Contract: specs/352-mg-352-migration-safety/contracts/migration-safety.md; decision:
// autocreator.md section 5 (schema migration; "Backups use online backup/consistent snapshot, verify hashes and
// integrity"; "no silent deletion of unique history"). Before a writable open applies any migration to an existing
// workspace, the database adapter writes a safety copy of the unchanged database (a consistent snapshot written by the
// engine) into <folder of the database>/migration-backups/<name>/ with exactly two files - backup.sqlite (the old
// layout) and manifest.json (mg.migration-backup/1) - and publishes it by renaming a staging folder. This header holds
// the engine-independent parts: the schema classification, the manifest, the folder name and the folder verification.
// Safety copies live outside the MG-347/348 backup root, so backup rotation never removes them. Part of mg_core: no Qt,
// no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kMigrationBackupSchema = "mg.migration-backup/1";
inline constexpr const char* kMigrationBackupDirectoryName = "migration-backups";
inline constexpr const char* kMigrationBackupDatabaseFile = "backup.sqlite";
inline constexpr const char* kMigrationBackupManifestFile = "manifest.json";
inline constexpr std::size_t kMaxMigrationManifestBytes = 64u * 1024u;

// Fresh: no tables (a new workspace). Current: user_version == kSchemaVersion. Upgrade: 1..kSchemaVersion-1.
// Newer: above kSchemaVersion (never modified). Errors: ws.schema.version (tables present but version <= 0, or a
// negative table count).
enum class SchemaState { Fresh, Current, Upgrade, Newer };
Result<SchemaState> classifySchema(long long tableCount, int userVersion);

struct MigrationBackupManifest {
    std::string id;  // = folder name
    UtcTime createdAt;
    int fromVersion = 0;  // 1..toVersion-1
    int toVersion = 0;
    std::string file = kMigrationBackupDatabaseFile;
    std::string fileSha256;  // 64 lowercase hex
    std::uint64_t fileBytes = 0;  // > 0
    bool operator==(const MigrationBackupManifest&) const = default;
};

std::string migrationManifestToJson(const MigrationBackupManifest& m);  // canonical bytes (sorted keys)
// Errors: ws.migration.manifest (too large, not JSON, unknown schema, a field missing or out of range).
Result<MigrationBackupManifest> migrationManifestFromJson(std::string_view text);

// pre-v<from>-to-v<to>-<yyyymmddThhmmssmmmZ>-<8 lowercase hex>
std::string migrationBackupFolderName(int fromVersion, int toVersion, UtcTime t, std::uint32_t random);

// Re-checks a published safety copy folder: the manifest parses, the folder holds exactly the two files, and the
// database file's size and SHA-256 equal the manifest's. The engine integrity check is the adapter's job (it runs it
// before publishing). Errors: ws.migration.manifest, ws.migration.missing, ws.migration.hash. Messages carry no paths.
Result<MigrationBackupManifest> verifyMigrationBackupFolder(const std::string& directory);

// MG-1394: the safety copies of a song folder, newest first (by date, then name); staging folders are left out and a song
// without copies gives an empty list. A copy whose manifest, parts or size are wrong has `problem` instead of a manifest;
// the hash is checked only by verifyMigrationBackupFolder. Reads only. Errors: ws.migration.missing (cannot be listed).
struct MigrationCopyListing {
    std::string directory;
    std::optional<MigrationBackupManifest> manifest;
    std::optional<Error> problem;
};
Result<std::vector<MigrationCopyListing>> listMigrationCopies(const std::string& songFolder);
// One sentence for the backup status: how many copies are kept, the newest date and how to restore; empty without copies.
std::string describeMigrationCopies(const std::vector<MigrationCopyListing>& copies);

// MG-4909: a healthy song of an older format is not a damaged one. One wording for health and validate: what it is and
// what happens next, what was checked, and both with the two format numbers for --json.
std::string olderFormatText(int schema);
std::string olderFormatChecked();
Json olderFormatJson(int schema);
// MG-4911: what a command line program says (on the error stream, so that --json stays one document) after its open
// upgraded the song: from which format, and where the safety copy is. One sentence, no line end.
std::string upgradeDoneText(const MigrationBackupManifest& copy, const std::string& directory);

}  // namespace mg::ws
