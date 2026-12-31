#pragma once
// Portable archive (MG-353). Contract: specs/353-mg-353-portable-archive/contracts/archive.md; decision: autocreator.md
// section 5 ("portable .mgarchive (single file containing consistent snapshot and manifest, optional rights-cleared
// assets)"; "Archive includes all referenced revision objects, tasks/candidates and minimal provenance; excludes keys
// and raw transcripts by default"). An archive is one file in the stored-only container of archive_container.h with:
//   mgarchive.json          mg.archive/1: entries with SHA-256 and size, workspace id, schema version, transcript
//                           policy, assets with their licence statements
//   backup/manifest.json    the MG-347 mg.backup/1 manifest of the snapshot
//   backup/backup.sqlite    the MG-347 snapshot: written by the engine, rollback journal (no write-ahead sidecar),
//                           export-excluded transcript tables scrubbed unless the transcript policy keeps them
//   assets/<name>           optional files the person declares licensed for this archive
//   renders/...             MG-676 data-only renders (archive_renders.h): per branch head an SMF and a JSON note list,
//                           plus renders/index.json, rendered from the staged snapshot; on by default
// exportArchive writes a staging backup (createBackup), packs it with the assets into "<target>.partial-<hex>",
// verifies the whole archive (inspectArchive into a scratch folder) and publishes it under the target name without ever
// replacing an existing file; every temporary file and folder is removed whatever happens. Part of mg_core: no Qt, no
// network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/archive_limits.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/import_progress.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kArchiveManifestSchema = "mg.archive/1";
inline constexpr const char* kArchiveExtension = ".mgarchive";
inline constexpr const char* kArchiveManifestEntry = "mgarchive.json";
inline constexpr const char* kArchiveBackupManifestEntry = "backup/manifest.json";
inline constexpr const char* kArchiveDatabaseEntry = "backup/backup.sqlite";
inline constexpr const char* kArchiveAssetPrefix = "assets/";
inline constexpr std::size_t kMaxArchiveManifestBytes = 1024u * 1024u;
inline constexpr std::size_t kMaxArchiveAssets = 64;
inline constexpr std::size_t kMaxAssetNameBytes = 100;
inline constexpr std::size_t kMaxLicenceBytes = 300;

// Transcript policy (MG-355). Excluded (default, and the studio's only policy): the export-excluded transcript tables are
// scrubbed from the snapshot. KeepProtected (explicit request only): transcript rows and settings are kept exactly as
// stored - ciphertext bound to the Windows account that saved it, unreadable elsewhere; the song never needs them. There
// is no readable policy: the request carries no cipher and nothing is ever decrypted for an archive.
enum class ArchiveTranscripts { Excluded, KeepProtected };
std::string_view archiveTranscriptsName(ArchiveTranscripts t);  // excluded | protected

// MG-624: local-only drafts (refused LLM plan texts and unaccepted edits of them, kLocalOnlyDraftsExclusion) stay out of
// a portable archive unless the person asks to include them; the backup manifest inside lists the exclusion.
enum class ArchiveLocalDrafts { Excluded, Included };

struct ArchiveAsset {
    std::string name;     // assets/<name>: [A-Za-z0-9._-], no leading dot, <= 100 bytes, unique ignoring case
    std::string licence;  // non-empty statement of the rights the person holds, <= 300 bytes, no control characters
    std::string sourcePath;  // regular file (not a link)
    bool operator==(const ArchiveAsset&) const = default;
};

// What an archive with the default request never holds; every route that exports says it (MG-4921).
inline constexpr const char* kArchiveLeftOut = "stored AI transcripts, the records of AI exchanges, and AI drafts that were refused or not accepted";

// Asset rules shared by export and import (MG-354).
bool validArchiveAssetName(const std::string& name);  // [A-Za-z0-9._-]{1,100}, no leading dot
bool validArchiveLicence(const std::string& text);    // 1..300 bytes, no control characters
// Why the export refuses these attached files (ws.archive.asset), before anything is written. The estimate gives the same reason (MG-1629).
Status checkArchiveAssets(const std::vector<ArchiveAsset>& assets);

struct ArchiveEntryRecord {
    std::string name, sha256;
    std::uint64_t bytes = 0;
    bool operator==(const ArchiveEntryRecord&) const = default;
};

struct ArchiveManifest {
    std::string archiveId;
    UtcTime createdAt;
    std::string workspaceId;
    int schemaVersion = 0;
    ArchiveTranscripts transcripts = ArchiveTranscripts::Excluded;
    std::vector<ArchiveEntryRecord> entries;  // every entry except mgarchive.json, sorted by name
    std::vector<std::pair<std::string, std::string>> assets;  // (name, licence), sorted by name
    // MG-2645, null when the archive does not have them: who wrote it ({"system", "toolchain"}) and what each take file carries,
    // changes or leaves out (archive_check.h). Programs from before MG-2645 pass over them.
    Json writtenBy, takes;
    bool operator==(const ArchiveManifest&) const = default;
};
std::string archiveManifestToJson(const ArchiveManifest& m);
Result<ArchiveManifest> archiveManifestFromJson(std::string_view text);  // ws.archive.manifest, ws.archive.version

struct ArchiveRequest {
    std::string target;  // ends with .mgarchive; must not exist unless `replace`; its folder must exist
    // MG-1282: true replaces an existing archive file, but only in the last step, after the new archive was written
    // beside it and read back; on every failure before that, and on a crash, the old file is left as it was.
    bool replace = false;
    platform::SaveOptions replaceOptions;  // test switches of the last step (replaceFile, placeNewFile); no product caller
    ArchiveTranscripts transcripts = ArchiveTranscripts::Excluded;
    ArchiveLocalDrafts localDrafts = ArchiveLocalDrafts::Excluded;  // MG-624
    // MG-4207: the records of AI exchanges without text stay out, as the transcripts do. They go along with protected
    // transcripts (which refer to them) or when asked for; archives written before this rule hold them.
    bool exchangeRecords = false;
    bool renders = true;  // MG-676: data-only renders of every branch head (false: the MG-353 layout exactly)
    std::vector<ArchiveAsset> assets;
    std::optional<UtcTime> now;
    // MG-1282: other files the caller writes beside the archive by an atomic save (for example the studio export
    // manifest); counted in the up-front path-length check with the save's temporary-name margin.
    std::vector<std::string> siblings;
    // MG-3851: the compact form: entries compressed with the in-house DEFLATE writer where that makes them smaller
    // (ContainerWriteOptions::deflate). Off by default: the stored form keeps its bytes.
    bool compact = false;
    ImportLimits limits;  // MG-4921: what an import accepts; tests set smaller ones, no product caller does
};
struct ArchiveReport {
    std::string path;
    ArchiveManifest manifest;
    BackupManifest snapshot;
    std::uint64_t bytes = 0;
    std::string sha256;             // of the whole archive file, taken before it gets its name (MG-1282)
    std::uint64_t renderBytes = 0;  // MG-676: total bytes of the renders/ entries (the measured size cost)
    std::size_t renderedHeads = 0;  // MG-676: distinct head revisions rendered
    std::vector<HeadWithoutCopy> withoutCopy;  // MG-4921: branches without readable copies; callers tell the person
    // MG-1282: not empty when the archive is complete and in place, but its folder could not be flushed to the device:
    // the reason. The archive may then be missing after a power loss; callers tell the person.
    std::string folderNotFlushed;
};
// MG-1282/1283: on Windows an export whose deepest path would reach 259 characters is refused before anything is
// written.
inline constexpr const char* kArchivePathTooLong = "ws.archive.path_too_long";
// MG-1282: without `replace`, on a disk that can name a file only at the risk of replacing another one. Refused before the
// archive is built; with `replace` the export works there.
inline constexpr const char* kArchiveNoSafeName = "ws.archive.no_safe_name";
// Errors: ws.archive.target, ws.archive.exists, ws.archive.asset, ws.archive.io, ws.archive.path_too_long,
// ws.archive.no_safe_name, ws.archive.too_large, the MG-347
// backup errors, the inspectArchive errors. Messages carry no absolute paths.
// MG-4921: a part above a limit of the import gives ws.archive.too_large; the import's own checks (archive_import.h) run on
// the written file before it gets its name, so an archive that is reported as made can be imported.
Result<ArchiveReport> exportArchive(WorkspaceStore& live, const ArchiveRequest& request, const StoreOpener& open);

struct ArchiveInspection {
    ArchiveManifest manifest;
    BackupManifest snapshot;
    std::string backupDirectory;  // <scratch>/backup: an MG-347 backup folder (verified)
    std::string assetDirectory;   // <scratch>/assets (empty when there are none)
    std::string renderDirectory;  // MG-676: <scratch>/renders (empty when the archive has no renders)
};
// Validates the container, extracts every entry into the new folder `scratch` (created; must not exist), checks every
// SHA-256 and size against mgarchive.json and verifies the backup folder with verifyBackupFolder. The caller removes
// `scratch`. Errors: ws.archive.* , ws.backup.*, ws.store.*.
// MG-3814: `observer` (optional) hears the Unpack step by bytes and the start of Verify; kImportCancelled when it stops.
Result<ArchiveInspection> inspectArchive(const std::string& archive, const std::string& scratch, const StoreOpener& open,
                                         const ImportObserver& observer = {});

}  // namespace mg::ws
