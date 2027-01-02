// Archive import (MG-354). See include/midigenesis/workspace/archive_import.h and
// specs/354-mg-354-archive-import/contracts/archive-import.md.
#include "midigenesis/workspace/archive_import.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <system_error>

#include "midigenesis/core/file_names.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/schema.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

std::string asciiLower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// Entry names in messages: printable ASCII only (others as '?'), at most 60 characters.
std::string shown(std::string_view name) {
    std::string out;
    for (char c : name.substr(0, 60)) {
        const auto u = static_cast<unsigned char>(c);
        out.push_back(u >= 0x20 && u < 0x7f ? c : '?');
    }
    if (name.size() > 60) out += "...";
    return "'" + out + "'";
}

bool validUtf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t n = 0;
        if (c < 0x80) n = 0;
        else if (c >= 0xc2 && c <= 0xdf) n = 1;
        else if (c >= 0xe0 && c <= 0xef) n = 2;
        else if (c >= 0xf0 && c <= 0xf4) n = 3;
        else return false;
        if (n > 0 && i + n >= s.size()) return false;
        for (std::size_t k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0u) != 0x80u) return false;
        i += n + 1;
    }
    return true;
}

// MG-1093b: the shared device-name rule of the export name rule (adds CONIN$ and CONOUT$).
bool deviceName(std::string_view component) { return mg::isReservedDeviceName(component); }

}  // namespace

Status validateArchiveEntryName(std::string_view name, std::size_t maxNameBytes) {
    const auto bad = [&](const std::string& why) { return Status::fail("ws.archive.path", "entry " + shown(name) + " " + why); };
    if (name.empty()) return bad("has no name");
    if (name.size() > maxNameBytes) return bad("has a name that is too long");
    if (!validUtf8(name)) return bad("is not valid UTF-8");
    for (char c : name) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u == 0x7f) return bad("contains a control character");
        if (c == '\\' || c == ':' || c == '<' || c == '>' || c == '"' || c == '|' || c == '?' || c == '*')
            return bad("contains a reserved character");
    }
    if (name.front() == '/') return bad("is an absolute path");
    if (name.back() == '/') return bad("is a folder entry");
    std::size_t start = 0;
    while (start <= name.size()) {
        const auto end = name.find('/', start);
        const std::string_view comp = name.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (comp.empty()) return bad("has an empty path component");
        if (comp == "." || comp == "..") return bad("leaves its folder");
        if (comp.back() == '.' || comp.back() == ' ') return bad("has a component ending with a dot or space");
        if (deviceName(comp)) return bad("uses a reserved device name");
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return okStatus();
}

std::uint64_t archiveEntryLimit(const std::string& name, const ImportLimits& limits) {
    const std::string assetPrefix = kArchiveAssetPrefix;
    if (name == kArchiveManifestEntry) return limits.maxManifestBytes;
    if (name == kArchiveBackupManifestEntry) return kMaxManifestBytes;  // MG-347 manifest bound
    if (name == kArchiveDatabaseEntry) return limits.maxSnapshotBytes;
    if (name.rfind(assetPrefix, 0) == 0 && validArchiveAssetName(name.substr(assetPrefix.size()))) return limits.maxAssetBytes;
    if (validArchiveRenderName(name)) return limits.maxAssetBytes;  // MG-676: data-only renders, ignored by import
    return 0;
}

Result<std::vector<ContainerEntry>> validateArchiveEntries(const std::string& archive, const ImportLimits& limits) {
    using R = Result<std::vector<ContainerEntry>>;
    ContainerLimits cl;
    cl.maxArchiveBytes = limits.maxArchiveBytes;
    cl.maxEntries = limits.maxEntries;
    cl.maxNameBytes = limits.maxNameBytes;
    auto dir = readContainerDirectory(archive, cl);
    if (!dir.ok()) return dir.error();
    std::vector<ContainerEntry> entries = std::move(dir).take();
    std::set<std::string> seen;
    std::uint64_t total = 0;
    for (const auto& e : entries) {
        if (auto s = validateArchiveEntryName(e.name, limits.maxNameBytes); !s.ok()) return s.error();
        // File type from the external attributes of the host that wrote the entry (APPNOTE 4.4.2 / 4.4.15).
        const unsigned host = e.versionMadeBy >> 8;
        if (host == 3) {
            const std::uint32_t type = (e.externalAttributes >> 16) & 0xF000u;
            if (type == 0xA000u) return R::fail("ws.archive.link", "entry " + shown(e.name) + " is a symbolic link");
            if (type == 0x4000u) return R::fail("ws.archive.path", "entry " + shown(e.name) + " is a folder entry");
            if (type != 0 && type != 0x8000u) return R::fail("ws.archive.link", "entry " + shown(e.name) + " is not a regular file");
        } else if (e.externalAttributes & 0x10u) {
            return R::fail("ws.archive.path", "entry " + shown(e.name) + " is a folder entry");
        }
        if (!seen.insert(asciiLower(e.name)).second) return R::fail("ws.archive.duplicate", "entry " + shown(e.name) + " appears more than once");
        if (e.flags & 0x0041u) return R::fail("ws.archive.method", "entry " + shown(e.name) + " is encrypted");
        if (e.flags & 0x0008u) return R::fail("ws.archive.method", "entry " + shown(e.name) + " uses a trailing data descriptor");
        // Declared expansion before anything else about the data: bombs are refused without reading them.
        if ((e.compressedSize == 0 && e.uncompressedSize > 0) ||
            (e.compressedSize > 0 && e.uncompressedSize / e.compressedSize >= limits.maxRatio && e.uncompressedSize > e.compressedSize))
            return R::fail("ws.archive.ratio", "entry " + shown(e.name) + " declares an expansion out of proportion");
        // MG-3851: DEFLATE entries (method 8) are imported too; every other method is still refused.
        if (e.method != 0 && e.method != 8) return R::fail("ws.archive.method", "entry " + shown(e.name) + " uses another compression method; only stored and DEFLATE entries are imported");
        if (e.method == 0 && e.compressedSize != e.uncompressedSize)
            return R::fail("ws.archive.ratio", "entry " + shown(e.name) + " declares a size different from its stored size");
        // Allowed entry set and per-kind limits.
        const std::uint64_t cap = archiveEntryLimit(e.name, limits);
        if (cap == 0) return R::fail("ws.archive.entries", "entry " + shown(e.name) + " is not part of a MidiGenesis archive");
        if (e.uncompressedSize > cap) return R::fail("ws.archive.limit", "entry " + shown(e.name) + " is larger than the import limit");
        total += e.uncompressedSize;
        if (total > limits.maxTotalBytes) return R::fail("ws.archive.limit", "the archive declares more data than the import limit");
        if (!e.localMatchesCentral) return R::fail("ws.archive.format", "entry " + shown(e.name) + " has a local header that disagrees with the directory");
    }
    if (entries.empty() || entries.front().name != kArchiveManifestEntry)
        return R::fail("ws.archive.entries", "the archive does not start with its manifest");
    return entries;
}

Result<ArchiveManifest> readArchiveManifest(const std::string& archive, const std::vector<ContainerEntry>& entries,
                                            const ImportLimits& limits) {
    using R = Result<ArchiveManifest>;
    if (entries.empty() || entries.front().name != kArchiveManifestEntry)
        return R::fail("ws.archive.entries", "the archive does not start with its manifest");
    auto text = readContainerEntry(archive, entries.front(), static_cast<std::size_t>(std::min<std::uint64_t>(limits.maxManifestBytes, kMaxArchiveManifestBytes)));
    if (!text.ok()) return text.error();
    auto manifest = archiveManifestFromJson(text.value());
    if (!manifest.ok()) return manifest.error();
    if (manifest->schemaVersion < 1 || manifest->schemaVersion > kSchemaVersion)
        return R::fail("ws.restore.schema", "the archive was written by a newer MidiGenesis (workspace schema " +
                                                std::to_string(manifest->schemaVersion) + "; this program reads up to " + std::to_string(kSchemaVersion) +
                                                "); nothing was imported");
    std::map<std::string, std::uint64_t> listed;
    for (const auto& r : manifest->entries) listed[r.name] = r.bytes;
    if (listed.size() + 1 != entries.size()) return R::fail("ws.archive.entries", "the archive and its manifest list different entries");
    for (std::size_t i = 1; i < entries.size(); ++i) {
        const auto it = listed.find(entries[i].name);
        if (it == listed.end()) return R::fail("ws.archive.entries", "entry " + shown(entries[i].name) + " is not listed in the manifest");
        if (it->second != entries[i].uncompressedSize)
            return R::fail("ws.archive.manifest", "entry " + shown(entries[i].name) + " has a different size than its manifest says");
    }
    if (!listed.count(kArchiveBackupManifestEntry) || !listed.count(kArchiveDatabaseEntry))
        return R::fail("ws.archive.entries", "the archive has no snapshot");
    return manifest;
}

Result<ImportReport> importArchiveAsNewWorkspace(const std::string& archive, const std::string& targetDirectory,
                                                 const std::string& databaseFileName, const StoreOpener& open,
                                                 const ImportLimits& limits, std::optional<UtcTime> now, const ImportObserver& observer) {
    using R = Result<ImportReport>;
    std::error_code ec;
    const fs::path target = pathFromUtf8(targetDirectory);
    if (targetDirectory.empty() || target.filename().empty()) return R::fail("ws.import.target", "no name was given for the new workspace folder");
    if (fs::exists(target, ec) || fs::is_symlink(target, ec)) return R::fail("ws.import.exists", "the new workspace folder already exists; nothing is overwritten");
    const fs::path parent = target.has_parent_path() ? target.parent_path() : fs::current_path(ec);
    if (!fs::is_directory(parent, ec)) return R::fail("ws.import.target", "the folder for the new workspace does not exist");
    // Gates 1 and 2: nothing is written yet.
    if (auto s = reportImport(observer, ImportStep::Check); !s.ok()) return s.error();
    auto entries = validateArchiveEntries(archive, limits);
    if (!entries.ok()) return entries.error();
    auto manifest = readArchiveManifest(archive, entries.value(), limits);
    if (!manifest.ok()) return manifest.error();
    // Gate 3: extract into a new staging folder next to the target.
    std::random_device rd;
    char hex[16];
    std::snprintf(hex, sizeof(hex), "%08x", static_cast<unsigned>(rd()));
    const fs::path staging = parent / (std::string(".importing-") + hex);
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(p, e);
        }
    } cleanup{staging};
    if (fs::exists(staging, ec) || !fs::create_directory(staging, ec) || ec) return R::fail("ws.import.io", "the import staging folder cannot be created");
    auto inspected = inspectArchive(archive, pathToUtf8(staging / "x"), open, observer);
    if (!inspected.ok()) return inspected.error();
    if (!(inspected->manifest == manifest.value())) return R::fail("ws.archive.manifest", "the archive manifest changed while it was read");
    auto restored = restoreBackupAsNewWorkspace(inspected->backupDirectory, targetDirectory, databaseFileName, open, now, observer);
    if (!restored.ok()) return restored.error();
    // From here the new folder is ours: any failure removes it again.
    const auto finish = [&]() -> Status {
        if (auto s = reportImport(observer, ImportStep::Finish); !s.ok()) return s;
        {
            auto store = open(pathToUtf8(target / pathFromUtf8(databaseFileName)), false);
            if (!store.ok()) return store.error();
            auto id = processIdGenerator().next<IdKind::Event>();
            if (!id.ok()) return id.error();
            Json payload = Json::object();
            payload["actor"] = Json("system");
            payload["archiveId"] = Json(manifest->archiveId);
            payload["archivedAt"] = Json(formatUtc(manifest->createdAt));
            payload["assets"] = Json(static_cast<std::uint64_t>(manifest->assets.size()));
            auto tx = store.value()->write();
            if (!tx.ok()) return tx.error();
            if (auto s = tx.value()->appendEvent(EventRecord{id.value(), kArchiveImportedEventKind, std::nullopt, payload.dump(), now.value_or(utcNow())});
                !s.ok())
                return s;
            if (auto s = tx.value()->commit(); !s.ok()) return s;
        }
        if (manifest->assets.empty()) return okStatus();
        const fs::path assetDir = target / kImportedAssetsFolder;
        if (!fs::create_directory(assetDir, ec) || ec) return Status::fail("ws.import.io", "the assets folder cannot be created");
        Json listing = Json::array();
        std::map<std::string, std::string> hashes;
        for (const auto& r : manifest->entries) hashes[r.name] = r.sha256;
        for (const auto& [name, licence] : manifest->assets) {
            const fs::path src = pathFromUtf8(inspected->assetDirectory) / pathFromUtf8(name);
            if (!fs::copy_file(src, assetDir / pathFromUtf8(name), fs::copy_options::none, ec) || ec)
                return Status::fail("ws.import.io", "an asset could not be copied into the new workspace");
            Json o = Json::object();
            o["name"] = Json(name);
            o["licence"] = Json(licence);
            o["sha256"] = Json(hashes[std::string(kArchiveAssetPrefix) + name]);
            listing.push(o);
        }
        const std::string text = listing.dump(2) + "\n";
        std::ofstream out(assetDir / kImportedLicencesFile, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out) return Status::fail("ws.import.io", "the licence listing could not be written");
        return okStatus();
    };
    if (auto s = finish(); !s.ok()) {
        fs::remove_all(target, ec);
        return s.error();
    }
    ImportReport report;
    report.manifest = std::move(manifest).take();
    report.restore = std::move(restored).take();
    report.assets = report.manifest.assets.size();
    (void)reportImport(observer, ImportStep::Done, 1.0);
    return report;
}

std::string_view importedAssetStateName(ImportedAssetState s) {
    switch (s) {
        case ImportedAssetState::Present: return "present";
        case ImportedAssetState::Missing: return "missing";
        case ImportedAssetState::Changed: return "changed";
        case ImportedAssetState::Unreadable: return "unreadable";
    }
    return "unreadable";
}

Result<ImportedAssetList> listImportedAssets(const std::string& songFolder) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path folder = pathFromUtf8(songFolder);
    if (!fs::is_directory(folder, ec) || ec) return Result<ImportedAssetList>::fail("ws.import.io", "the song folder cannot be read");
    ImportedAssetList out;
    const fs::path assets = folder / kImportedAssetsFolder;
    const fs::path listingFile = assets / kImportedLicencesFile;
    if (!fs::is_regular_file(fs::symlink_status(listingFile, ec)) || fs::is_symlink(fs::symlink_status(assets, ec))) {
        out.note = "no asset listing was found in this song's folder";
        return out;
    }
    out.listing = true;
    std::ifstream in(listingFile, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    auto unreadable = [&out] {
        out.unreadable = true;
        out.assets.clear();
        out.note = "the asset listing cannot be read";
        return out;
    };
    if (!j.ok() || !j.value().isArray()) return unreadable();
    for (const auto& e : j.value().asArray()) {
        if (!e.isObject() || !e["name"].isString() || !e["licence"].isString() || !e["sha256"].isString() || !validArchiveAssetName(e["name"].asString()))
            return unreadable();
        ImportedAsset a{e["name"].asString(), e["licence"].asString(), e["sha256"].asString(), ImportedAssetState::Present};
        const fs::path file = assets / pathFromUtf8(a.name);
        const auto st = fs::symlink_status(file, ec);
        if (st.type() == fs::file_type::not_found) a.state = ImportedAssetState::Missing;
        else if (st.type() == fs::file_type::none || st.type() == fs::file_type::unknown) a.state = ImportedAssetState::Unreadable;
        else if (!fs::is_regular_file(st)) a.state = ImportedAssetState::Changed;  // a link or a folder in its place
        else if (auto h = sha256File(pathToUtf8(file)); !h.ok()) a.state = ImportedAssetState::Unreadable;
        else if (h->first != a.sha256) a.state = ImportedAssetState::Changed;
        ec.clear();
        out.assets.push_back(a);
    }
    return out;
}

}  // namespace mg::ws
