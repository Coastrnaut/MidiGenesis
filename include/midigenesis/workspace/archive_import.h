#pragma once
// Archive import (MG-354). Contract: specs/354-mg-354-archive-import/contracts/archive-import.md; decision: autocreator.md
// section 5 ("Archive import validates paths, symlinks, duplicate names, limits and hashes before extracting into new
// workspace; never overwrite original"). Three gates: (1) validateArchiveEntries reads only the container directory and
// refuses hostile names, links and special files, folder entries, duplicates (ignoring ASCII case), encryption, data
// descriptors, compression, out-of-proportion declared sizes, oversize entries and totals and disagreeing headers;
// (2) readArchiveManifest reads only the bounded mgarchive.json and requires exactly the listed entries; (3)
// importArchiveAsNewWorkspace extracts into a new staging folder (MG-353 inspectArchive: checksums, SHA-256, sizes, backup
// verification) and creates the workspace through the MG-349 restore-as-new path, then records an archive.imported event
// and copies the licensed assets. Nothing is ever written into an existing folder; the archive is only read. Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/restore.h"

namespace mg::ws {

inline constexpr const char* kArchiveImportedEventKind = "archive.imported";
inline constexpr const char* kImportedAssetsFolder = "assets";
inline constexpr const char* kImportedLicencesFile = "LICENCES.json";

// MG-1639: the assets a song folder received with an imported archive, checked against the licence listing written at
// import (assets/LICENCES.json). Reads only songFolder/assets; a link is reported changed and never followed; no network.
enum class ImportedAssetState { Present, Missing, Changed, Unreadable };  // Unreadable: it is there but can't be read
std::string_view importedAssetStateName(ImportedAssetState s);  // present | missing | changed | unreadable
struct ImportedAsset {
    std::string name, licence, sha256;
    ImportedAssetState state = ImportedAssetState::Present;
};
struct ImportedAssetList {
    bool listing = false;     // false: the folder has no assets/LICENCES.json (which doesn't prove that the song had no assets)
    bool unreadable = false;  // the listing is not an array of {name, licence, sha256} strings with valid names
    std::string note;
    std::vector<ImportedAsset> assets;
};
// Errors: ws.import.io only when the song folder itself cannot be read.
Result<ImportedAssetList> listImportedAssets(const std::string& songFolder);

struct ImportLimits {
    std::uint64_t maxArchiveBytes = kPortableArchiveMaxBytes;  // MG-3850: 64 GiB (was 4 GiB - 1)
    std::size_t maxEntries = 256;
    std::size_t maxNameBytes = 240;
    std::uint64_t maxManifestBytes = 1024u * 1024u;
    std::uint64_t maxSnapshotBytes = 0xFFFFFFFFull;
    std::uint64_t maxAssetBytes = 1024ull * 1024u * 1024u;
    std::uint64_t maxTotalBytes = kPortableArchiveMaxBytes;  // MG-3850: 64 GiB (was 8 GiB)
    std::uint64_t maxRatio = 100;  // declared uncompressed / stored bytes (stored entries must be exactly 1)
};

// Name rules (ws.archive.path): UTF-8 without control characters, at most `maxNameBytes`, no backslash or colon or
// other Windows-reserved character, no leading slash, no empty, "." or ".." component, no component ending with a dot
// or space, no Windows device name, no trailing slash. Device names follow the rule shared with the export name rule
// (mg::isReservedDeviceName, MG-1093b): CON, PRN, AUX, NUL, COM0-9, LPT0-9, COM/LPT with a superscript 1-3, CONIN$ and
// CONOUT$, in any ASCII letter case, also with an extension and with spaces before the extension.
Status validateArchiveEntryName(std::string_view name, std::size_t maxNameBytes = 240);

// Gate 1 (directory only). Errors: ws.archive.format, ws.archive.limit, ws.archive.path, ws.archive.link,
// ws.archive.duplicate, ws.archive.method, ws.archive.ratio, ws.archive.entries.
Result<std::vector<ContainerEntry>> validateArchiveEntries(const std::string& archive, const ImportLimits& limits = {});

// Gate 2 (only the bounded manifest is read). Errors: ws.archive.manifest, ws.archive.entries, ws.archive.limit,
// ws.archive.crc, ws.restore.schema (schema version outside 1..kSchemaVersion).
Result<ArchiveManifest> readArchiveManifest(const std::string& archive, const std::vector<ContainerEntry>& entries,
                                            const ImportLimits& limits = {});

struct ImportReport {
    ArchiveManifest manifest;
    RestoreReport restore;
    std::size_t assets = 0;
};
// Errors: ws.import.exists (target exists), ws.import.target (parent missing / empty name), ws.import.io, the gate
// errors, ws.archive.crc / ws.archive.hash, ws.backup.*, ws.restore.*, ws.store.*. Messages carry no absolute paths.
// MG-3814: `observer` (optional) hears every step of import_progress.h in order; when it answers false in any of them the
// import stops, everything it made is removed and the error is ws.import.cancelled.
Result<ImportReport> importArchiveAsNewWorkspace(const std::string& archive, const std::string& targetDirectory,
                                                 const std::string& databaseFileName, const StoreOpener& open,
                                                 const ImportLimits& limits = {}, std::optional<UtcTime> now = std::nullopt,
                                                 const ImportObserver& observer = {});

}  // namespace mg::ws
