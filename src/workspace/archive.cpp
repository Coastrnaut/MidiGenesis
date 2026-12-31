// Portable archive (MG-353). See include/midigenesis/workspace/archive.h and
// specs/353-mg-353-portable-archive/contracts/archive.md.
#include "midigenesis/workspace/archive.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string_view>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive_check.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/schema.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

bool lowerHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string asciiLower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}


// MG-1139: the longest path suffix an export writes below its staging folder: the snapshot (createBackup's
// ".staging-<name>/backup.sqlite-journal"), the read-back copy ("verify/backup/..."), renders
// ("verify/renders/<rev id, at most 48>.notes.json") and assets ("verify/assets/<name>"). MG-1282: the backup folder
// name is backupFolderName's 28 characters (yyyymmddThhmmssmmmZ-xxxxxxxx); MG-1139 counted 26.
std::size_t stagingDepth(const ArchiveRequest& request) {
    const std::size_t nameLength = backupFolderName(UtcTime{}, 0).size();
    std::size_t depth = std::string("/.staging-").size() + nameLength + std::string("/backup.sqlite-journal").size();
    depth = std::max(depth, std::string("/verify/backup/backup.sqlite-journal").size());
    if (request.renders) depth = std::max(depth, std::string("/verify/renders/").size() + 48 + std::string(".notes.json").size());
    for (const auto& a : request.assets) depth = std::max(depth, std::string("/verify/assets/").size() + a.name.size());
    return depth;
}

constexpr std::size_t kPathLimit = 259;  // Windows MAX_PATH without the terminator (MG-1139, MG-1282)
constexpr bool kPathLimited =
#ifdef _WIN32
    true;
#else
    false;
#endif

// MG-1282: where the export writes and how deep. The staging folder goes beside the target as before (MG-1139), or in
// the system temporary folder when only that keeps its deepest file under the limit; `fits` is false when neither
// does or when the partial file, the target or a sibling the caller writes would reach the limit. Without a path
// limit (Linux, macOS) everything fits.
struct ExportPlan {
    fs::path stagingParent;
    bool fits = true;
    std::size_t deepest = 0;      // the deepest path of the best layout, in characters
    bool deepestInTemp = false;   // that path is below the temporary folder
};

ExportPlan planExport(const fs::path& folder, const fs::path& target, const fs::path& partial, const std::string& stagingName,
                      std::size_t depth, const std::vector<std::string>& siblings) {
    ExportPlan plan;
    plan.stagingParent = folder;
    if constexpr (!kPathLimited) return plan;
    std::error_code ec;
    const fs::path absFolder = fs::absolute(folder, ec);
    if (ec) return plan;
    // Beside the target: the target, the partial file, each sibling's temporary save name (".<name>.<pid>-<n>.tmp",
    // at most 24 characters more than the name) and the sibling itself.
    std::size_t beside = fs::absolute(target, ec).native().size();
    beside = std::max(beside, fs::absolute(partial, ec).native().size());
    for (const auto& s : siblings) beside = std::max(beside, (absFolder / pathFromUtf8(s)).native().size() + 24);
    const std::size_t here = (absFolder / stagingName).native().size() + depth;
    std::size_t there = static_cast<std::size_t>(-1);
    const fs::path temp = fs::temp_directory_path(ec);
    if (!ec && fs::is_directory(temp, ec)) there = (temp / stagingName).native().size() + depth;
    if (here < kPathLimit) {
        plan.deepest = std::max(beside, here);
    } else if (there < kPathLimit) {
        plan.stagingParent = temp;
        plan.deepest = std::max(beside, there);
    } else {
        plan.deepest = std::max(beside, std::min(here, there));
        plan.deepestInTemp = there < here && there >= beside;
        plan.fits = false;
        return plan;
    }
    plan.fits = beside < kPathLimit;
    return plan;
}

std::string pathTooLongMessage(std::size_t length, bool inTemp) {
    return "the archive export would write a path of " + std::to_string(length) + " characters, at or over the Windows limit of " +
           std::to_string(kPathLimit) + ", below the " + (inTemp ? "temporary folder (TEMP)" : "export folder") +
           "; move the project or export to a shorter folder";
}

}  // namespace

bool validArchiveAssetName(const std::string& name) {
    if (name.empty() || name.size() > kMaxAssetNameBytes || name.front() == '.') return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '_' || c == '-';
    });
}

bool validArchiveLicence(const std::string& text) {
    if (text.empty() || text.size() > kMaxLicenceBytes) return false;
    return std::none_of(text.begin(), text.end(), [](char c) {
        const auto u = static_cast<unsigned char>(c);
        return u < 0x20 || u == 0x7f;
    });
}

std::string_view archiveTranscriptsName(ArchiveTranscripts t) {
    return t == ArchiveTranscripts::Excluded ? "excluded" : "protected";
}

std::string archiveManifestToJson(const ArchiveManifest& m) {
    Json j = Json::object();
    j["schema"] = Json(kArchiveManifestSchema);
    j["archiveId"] = Json(m.archiveId);
    j["createdAt"] = Json(formatUtc(m.createdAt));
    j["workspaceId"] = Json(m.workspaceId);
    j["schemaVersion"] = Json(m.schemaVersion);
    j["transcripts"] = Json(std::string(archiveTranscriptsName(m.transcripts)));
    Json entries = Json::array();
    for (const auto& e : m.entries) {
        Json o = Json::object();
        o["name"] = Json(e.name);
        o["sha256"] = Json(e.sha256);
        o["bytes"] = Json(e.bytes);
        entries.push(o);
    }
    j["entries"] = entries;
    Json assets = Json::array();
    for (const auto& [name, licence] : m.assets) {
        Json o = Json::object();
        o["name"] = Json(name);
        o["licence"] = Json(licence);
        assets.push(o);
    }
    j["assets"] = assets;
    if (!m.writtenBy.isNull()) j["writtenBy"] = m.writtenBy;
    if (!m.takes.isNull()) j["takes"] = m.takes;
    return j.dump(2) + "\n";
}

Result<ArchiveManifest> archiveManifestFromJson(std::string_view text) {
    using R = Result<ArchiveManifest>;
    const auto bad = [](const std::string& why) { return R::fail("ws.archive.manifest", "the archive manifest " + why); };
    if (text.size() > kMaxArchiveManifestBytes) return bad("is too large");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return bad("is not a JSON object");
    const Json& o = j.value();
    const std::string format = o["schema"].isString() ? o["schema"].asString() : std::string();
    if (format != kArchiveManifestSchema) {
        // MG-2645: too new is not the same as damaged.
        const std::string known = kArchiveManifestSchema, family = known.substr(0, known.find('/') + 1);
        const std::string number = format.rfind(family, 0) == 0 ? format.substr(family.size()) : std::string();
        if (number.empty() || number.size() > 9 || number.find_first_not_of("0123456789") != std::string::npos) return bad("has an unknown schema");
        return R::fail("ws.archive.version", "the archive has format " + number + "; this program reads format " + known.substr(family.size()) +
                                                 "; a newer MidiGenesis is needed");
    }
    if (!o["archiveId"].isString() || !o["createdAt"].isString() || !o["workspaceId"].isString() || !o["schemaVersion"].isInt() ||
        !o["transcripts"].isString() || !o["entries"].isArray() || !o["assets"].isArray())
        return bad("is incomplete");
    ArchiveManifest m;
    m.archiveId = o["archiveId"].asString();
    auto created = parseUtc(o["createdAt"].asString());
    if (!created.ok()) return bad("has an invalid time");
    m.createdAt = created.value();
    m.workspaceId = o["workspaceId"].asString();
    const auto sv = o["schemaVersion"].asInt();
    if (sv < 1 || sv > 1000000) return bad("has an invalid schema version");
    m.schemaVersion = static_cast<int>(sv);
    const std::string tr = o["transcripts"].asString();
    if (tr == "excluded") m.transcripts = ArchiveTranscripts::Excluded;
    else if (tr == "protected") m.transcripts = ArchiveTranscripts::KeepProtected;
    else return bad("has an unknown transcript policy");
    std::set<std::string> names;
    for (const auto& e : o["entries"].asArray()) {
        if (!e.isObject() || !e["name"].isString() || !e["sha256"].isString() || !e["bytes"].isInt() || e["bytes"].asInt() < 0)
            return bad("has a malformed entry");
        ArchiveEntryRecord r{e["name"].asString(), e["sha256"].asString(), static_cast<std::uint64_t>(e["bytes"].asInt())};
        if (r.name.empty() || r.name.size() > 240 || r.name == kArchiveManifestEntry || !lowerHex64(r.sha256)) return bad("has a malformed entry");
        if (!names.insert(asciiLower(r.name)).second) return bad("lists an entry twice");
        m.entries.push_back(std::move(r));
    }
    if (!std::is_sorted(m.entries.begin(), m.entries.end(), [](const auto& a, const auto& b) { return a.name < b.name; }))
        return bad("lists entries out of order");
    for (const auto& a : o["assets"].asArray()) {
        if (!a.isObject() || !a["name"].isString() || !a["licence"].isString()) return bad("has a malformed asset");
        const std::string name = a["name"].asString(), licence = a["licence"].asString();
        if (!validArchiveAssetName(name) || !validArchiveLicence(licence)) return bad("has an asset without a valid name or licence");
        if (!names.count(asciiLower(std::string(kArchiveAssetPrefix) + name))) return bad("lists an asset that is not in the archive");
        m.assets.emplace_back(name, licence);
    }
    if (m.assets.size() > kMaxArchiveAssets) return bad("lists too many assets");
    // Every assets/ entry has a licence statement.
    std::size_t assetEntries = 0;
    for (const auto& e : m.entries)
        if (e.name.rfind(kArchiveAssetPrefix, 0) == 0) ++assetEntries;
    if (assetEntries != m.assets.size()) return bad("has asset files without licence statements");
    m.writtenBy = o["writtenBy"];
    m.takes = o["takes"];
    return m;
}

Result<ArchiveInspection> inspectArchive(const std::string& archive, const std::string& scratch, const StoreOpener& open,
                                         const ImportObserver& observer) {
    using R = Result<ArchiveInspection>;
    std::error_code ec;
    const fs::path root = pathFromUtf8(scratch);
    if (fs::exists(root, ec) || fs::is_symlink(root, ec)) return R::fail("ws.archive.scratch", "the inspection folder already exists");
    auto dir = readContainerDirectory(archive);
    if (!dir.ok()) return dir.error();
    const auto& entries = dir.value();
    if (entries.empty() || entries.front().name != kArchiveManifestEntry)
        return R::fail("ws.archive.entries", "the archive does not start with its manifest");
    for (const auto& e : entries)
        if (!e.localMatchesCentral) return R::fail("ws.archive.format", "an entry's local header disagrees with the archive directory");
    auto text = readContainerEntry(archive, entries.front(), kMaxArchiveManifestBytes);
    if (!text.ok()) return text.error();
    auto manifest = archiveManifestFromJson(text.value());
    if (!manifest.ok()) return manifest.error();
    // Exactly the listed entries (plus the manifest), each once.
    std::map<std::string, const ArchiveEntryRecord*> listed;
    for (const auto& r : manifest->entries) listed[r.name] = &r;
    if (entries.size() != listed.size() + 1) return R::fail("ws.archive.entries", "the archive holds entries its manifest does not list");
    if (!listed.count(kArchiveBackupManifestEntry) || !listed.count(kArchiveDatabaseEntry))
        return R::fail("ws.archive.entries", "the archive has no snapshot");
    for (std::size_t i = 1; i < entries.size(); ++i) {
        const std::string& n = entries[i].name;
        const bool known = n == kArchiveBackupManifestEntry || n == kArchiveDatabaseEntry ||
                           (n.rfind(kArchiveAssetPrefix, 0) == 0 && validArchiveAssetName(n.substr(std::string(kArchiveAssetPrefix).size()))) ||
                           validArchiveRenderName(n);  // MG-676
        if (!known || !listed.count(n)) return R::fail("ws.archive.entries", "the archive holds an unexpected entry");
    }
    std::set<std::string> seen;
    for (const auto& e : entries)
        if (!seen.insert(e.name).second) return R::fail("ws.archive.entries", "the archive holds an entry twice");
    // Extract into the new scratch folder; check size and SHA-256 of every file.
    const fs::path backupDir = root / "backup";
    const fs::path assetDir = root / "assets";
    fs::create_directories(backupDir, ec);
    if (ec) return R::fail("ws.archive.scratch", "the inspection folder cannot be created");
    const fs::path renderDir = root / "renders";
    bool anyAsset = false, anyRender = false;
    std::uint64_t total = 0, before = 0;  // MG-3814: progress by bytes over every entry
    for (std::size_t i = 1; i < entries.size(); ++i) total += entries[i].uncompressedSize;
    const auto unpacked = [&](std::uint64_t bytes) {
        return reportImport(observer, ImportStep::Unpack, total ? static_cast<double>(before + bytes) / static_cast<double>(total) : 0.0);
    };
    if (auto s = unpacked(0); !s.ok()) return s.error();
    for (std::size_t i = 1; i < entries.size(); ++i) {
        const auto& e = entries[i];
        fs::path target;
        if (e.name == kArchiveBackupManifestEntry) target = backupDir / kBackupManifestFile;
        else if (e.name == kArchiveDatabaseEntry) target = backupDir / kBackupDatabaseFile;
        else if (validArchiveRenderName(e.name)) {  // MG-676
            if (!anyRender) {
                fs::create_directories(renderDir, ec);
                if (ec) return R::fail("ws.archive.scratch", "the inspection folder cannot be created");
                anyRender = true;
            }
            target = renderDir / pathFromUtf8(e.name.substr(std::string(kArchiveRendersPrefix).size()));
        } else {
            if (!anyAsset) {
                fs::create_directories(assetDir, ec);
                if (ec) return R::fail("ws.archive.scratch", "the inspection folder cannot be created");
                anyAsset = true;
            }
            target = assetDir / pathFromUtf8(e.name.substr(std::string(kArchiveAssetPrefix).size()));
        }
        if (auto s = extractContainerEntry(archive, e, pathToUtf8(target), unpacked); !s.ok()) {
            if (s.error().code == "ws.archive.crc") return R::fail("ws.archive.crc", "the file " + e.name + " in the archive does not match its checksum");
            return s.error();
        }
        before += e.uncompressedSize;
        auto hashed = sha256File(pathToUtf8(target));
        if (!hashed.ok()) return R::fail("ws.archive.io", "an extracted file cannot be read");
        const auto* rec = listed[e.name];
        if (hashed.value().first != rec->sha256 || hashed.value().second != rec->bytes)
            return R::fail("ws.archive.hash", "the file " + e.name + " in the archive does not match the size or checksum in the list of contents");
    }
    if (auto s = reportImport(observer, ImportStep::Verify); !s.ok()) return s.error();
    auto snapshot = verifyBackupFolder(pathToUtf8(backupDir), open);
    if (!snapshot.ok()) return snapshot.error();
    if (snapshot->snapshot.workspaceId != manifest->workspaceId || snapshot->snapshot.schemaVersion != manifest->schemaVersion)
        return R::fail("ws.archive.manifest", "the archive manifest does not describe its snapshot");
    ArchiveInspection out;
    out.manifest = std::move(manifest).take();
    out.snapshot = std::move(snapshot).take();
    out.backupDirectory = pathToUtf8(backupDir);
    out.assetDirectory = anyAsset ? pathToUtf8(assetDir) : std::string();
    out.renderDirectory = anyRender ? pathToUtf8(renderDir) : std::string();
    return out;
}

Status checkArchiveAssets(const std::vector<ArchiveAsset>& assets) {
    const auto refuse = [](const char* why) { return Status::fail("ws.archive.asset", why); };
    if (assets.size() > kMaxArchiveAssets) return refuse("too many assets");
    std::set<std::string> names;
    for (const auto& a : assets) {
        if (!validArchiveAssetName(a.name)) return refuse("an asset name must use letters, digits, '.', '_' or '-' (no leading dot, at most 100)");
        if (!validArchiveLicence(a.licence)) return refuse("every asset needs a licence statement (1..300 characters, one line)");
        if (!names.insert(asciiLower(a.name)).second) return refuse("two assets have the same name");
        std::error_code ec;
        const fs::path src = pathFromUtf8(a.sourcePath);
        if (fs::is_symlink(src, ec) || !fs::is_regular_file(src, ec)) return refuse("an asset is not a regular file");
    }
    return okStatus();
}
namespace {
// MG-4921: refuses, before anything is packed, a part that an import would not accept, and names it.
Status fitsImport(const ArchiveManifest& m, std::uint64_t contentsBytes, const ImportLimits& limits) {
    const auto fits = [](const std::string& part, std::uint64_t bytes, std::uint64_t limit) {
        if (bytes <= limit) return okStatus();
        return Status::fail("ws.archive.too_large", part + " has " + std::to_string(bytes) + " bytes and an import accepts at most " + std::to_string(limit) +
                                                        "; the archive was not made");
    };
    for (const auto& e : m.entries) {
        const bool render = validArchiveRenderName(e.name);
        std::string part = "the file " + e.name;
        if (e.name == kArchiveDatabaseEntry) part = "the song's database";
        else if (e.name == kArchiveBackupManifestEntry) part = "the list of the song's versions";
        else if (e.name == kArchiveRenderIndexEntry) part = "the list of the readable copies";
        else if (!render) part = "the asset '" + e.name.substr(std::string_view(kArchiveAssetPrefix).size()) + "'";
        if (auto s = fits(part, e.bytes, render ? limits.maxRenderBytes : archiveEntryLimit(e.name, limits)); !s.ok()) return s;
    }
    if (m.entries.size() + 1 > limits.maxEntries)
        return Status::fail("ws.archive.too_large", "the archive would hold " + std::to_string(m.entries.size() + 1) + " files and an import accepts at most " +
                                                        std::to_string(limits.maxEntries) + "; the archive was not made");
    return fits("the archive's list of contents", contentsBytes, limits.maxManifestBytes);
}
}  // namespace

Result<ArchiveReport> exportArchive(WorkspaceStore& live, const ArchiveRequest& request, const StoreOpener& open) {
    using R = Result<ArchiveReport>;
    std::error_code ec;
    const fs::path target = pathFromUtf8(request.target);
    const std::string ext = asciiLower(pathToUtf8(target.extension()));
    if (request.target.empty() || ext != kArchiveExtension || target.stem().empty())
        return R::fail("ws.archive.target", "the archive name must end with .mgarchive");
    const fs::path folder = target.has_parent_path() ? target.parent_path() : fs::current_path(ec);
    if (!fs::is_directory(folder, ec)) return R::fail("ws.archive.target", "the folder for the archive does not exist");
    if (fs::exists(target, ec) || fs::is_symlink(target, ec)) {
        if (!request.replace) return R::fail("ws.archive.exists", "a file with that name already exists; nothing is overwritten");
        if (!fs::is_regular_file(target, ec)) return R::fail("ws.archive.exists", "the archive name is taken by something that is not a file; nothing is overwritten");
    }
    // Assets: validated before anything is written.
    if (const Status st = checkArchiveAssets(request.assets); !st.ok()) return st.error();
    std::random_device rd;
    char hex[16];
    std::snprintf(hex, sizeof(hex), "%08x", static_cast<unsigned>(rd()));
    const std::string stagingName = std::string(".mgarchive-staging-") + hex;
    fs::path partial = folder / ("." + pathToUtf8(target.filename()) + ".partial-" + hex);
#ifdef _WIN32
    // MG-1139: the partial file stays beside the target (the final hard link or rename never crosses volumes); in a
    // folder so deep that its usual name would reach the 260-character limit, it takes a short name instead.
    if (fs::absolute(partial, ec).native().size() >= 259) partial = folder / (std::string(".mga-") + hex);
    ec.clear();
#endif
    // MG-1282: the whole layout is checked before anything is written; a path that would reach the Windows limit
    // refuses here, with nothing created.
    const std::size_t depth = stagingDepth(request);
    const ExportPlan plan = planExport(folder, target, partial, stagingName, depth, request.siblings);
    if (!plan.fits) return R::fail(kArchivePathTooLong, pathTooLongMessage(plan.deepest, plan.deepestInTemp));
    const auto noSafeName = [](const Status& s) {
        return R::fail(kArchiveNoSafeName, "the archive was not saved: " + s.error().message + "; choose a folder on another disk");
    };
    if (!request.replace) {  // MG-1282 (FR-019); the probe names are no longer than the shortest partial name
        const auto safe = platform::checkPlaceNewFile(folder / (std::string(".mgp-") + hex), folder / (std::string(".mgq-") + hex),
                                                      request.replaceOptions);
        if (!safe.ok()) return noSafeName(safe);
    }
    const fs::path staging = plan.stagingParent / stagingName;  // MG-1139
    struct Cleanup {
        fs::path staging, partial;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(staging, e);
            fs::remove(partial, e);
        }
    } cleanup{staging, partial};
    if (fs::exists(staging, ec) || !fs::create_directory(staging, ec) || ec)
        return R::fail("ws.archive.io", "the temporary folder for the archive cannot be created");
    const UtcTime now = request.now.value_or(utcNow());
    BackupRequest br;
    br.root = pathToUtf8(staging);
    br.reason = BackupReason::Manual;
    br.label = "portable archive";
    // MG-355: transcripts are excluded unless explicitly kept as they are protected (ciphertext only). No cipher is ever
    // involved here: nothing is decrypted, re-encrypted or written as plaintext.
    br.includeTranscripts = request.transcripts == ArchiveTranscripts::KeepProtected;
    br.includeLocalOnlyDrafts = request.localDrafts == ArchiveLocalDrafts::Included;  // MG-624: excluded by default
    br.includeExchangeRecords = br.includeTranscripts || request.exchangeRecords;  // MG-4207: excluded by default
    br.now = now;
    auto backup = createBackup(live, br, open);
    if (!backup.ok()) return backup.error();
    const fs::path backupDir = pathFromUtf8(backup->directory);
    ArchiveManifest m;
    m.archiveId = backupFolderName(now, static_cast<std::uint32_t>(rd()));
    m.createdAt = now;
    m.workspaceId = backup->manifest.snapshot.workspaceId;
    m.schemaVersion = backup->manifest.snapshot.schemaVersion;
    m.transcripts = request.transcripts;
    std::vector<ContainerSource> sources;
    const auto addFile = [&](const std::string& name, const fs::path& file) -> Status {
        auto h = sha256File(pathToUtf8(file));
        if (!h.ok()) return Status::fail("ws.archive.io", "a file for the archive cannot be read");
        m.entries.push_back({name, h.value().first, h.value().second});
        sources.push_back({name, pathToUtf8(file), {}});
        return okStatus();
    };
    if (auto s = addFile(kArchiveBackupManifestEntry, backupDir / kBackupManifestFile); !s.ok()) return s.error();
    if (auto s = addFile(kArchiveDatabaseEntry, backupDir / kBackupDatabaseFile); !s.ok()) return s.error();
    std::vector<ArchiveAsset> assets = request.assets;
    std::sort(assets.begin(), assets.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    for (const auto& a : assets) {
        if (auto s = addFile(std::string(kArchiveAssetPrefix) + a.name, pathFromUtf8(a.sourcePath)); !s.ok()) return s.error();
        m.assets.emplace_back(a.name, a.licence);
    }
    // MG-676: data-only renders of every branch head, read from the staged snapshot (the data this archive holds).
    std::uint64_t renderBytes = 0;
    std::size_t renderedHeads = 0;
    std::vector<HeadWithoutCopy> withoutCopy;
    if (request.renders) {
        auto opened = open(pathToUtf8(backupDir / kBackupDatabaseFile), true);
        if (!opened.ok()) return opened.error();
        std::unique_ptr<WorkspaceStore> snapshotStore = std::move(opened).take();
        Result<ArchiveRenderSet> set = [&]() -> Result<ArchiveRenderSet> {
            auto reader = snapshotStore->read();
            if (!reader.ok()) return reader.error();
            return renderHeads(*reader.value(), kMaxRenderedHeads, request.limits.maxRenderBytes);
        }();
        snapshotStore.reset();  // closed before the archive is packed and verified
        if (!set.ok()) return set.error();
        ArchiveRenderSet renders = std::move(set).take();
        for (auto& f : renders.files) {
            m.entries.push_back({f.name, sha256Hex(f.bytes), static_cast<std::uint64_t>(f.bytes.size())});
            renderBytes += f.bytes.size();
            sources.push_back({f.name, {}, std::move(f.bytes)});
        }
        renderedHeads = renders.renderedHeads;
        withoutCopy = std::move(renders.withoutCopy);
        m.takes = renders.takes;  // MG-2645
    }
    m.writtenBy = archiveOrigin();  // MG-2645
    std::sort(m.entries.begin(), m.entries.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    sources.insert(sources.begin(), ContainerSource{kArchiveManifestEntry, {}, archiveManifestToJson(m)});
    if (auto s = fitsImport(m, sources.front().bytes.size(), request.limits); !s.ok()) return s.error();  // MG-4921
    ContainerWriteOptions writeOptions;
    writeOptions.deflate = request.compact;  // MG-3851
    if (auto s = writeContainer(pathToUtf8(partial), sources, writeOptions); !s.ok()) return s.error();
    // MG-4921: the import's own checks, so that an archive that gets its name can be imported.
    const auto refused = [](const Error& e) { return R::fail(e.code, "the archive was not made, because an import would refuse it: " + e.message); };
    auto listed = validateArchiveEntries(pathToUtf8(partial), request.limits);
    if (!listed.ok()) return refused(listed.error());
    if (auto read = readArchiveManifest(pathToUtf8(partial), listed.value(), request.limits); !read.ok()) return refused(read.error());
    // Independent re-read of what was written before it gets its name.
    auto check = inspectArchive(pathToUtf8(partial), pathToUtf8(staging / "verify"), open);
    if (!check.ok()) return check.error();
    if (!(check->manifest == m)) return R::fail("ws.archive.manifest", "the written archive does not read back as written");
    auto whole = sha256File(pathToUtf8(partial));
    if (!whole.ok()) return R::fail("ws.archive.io", "the written archive cannot be read back");
    std::string folderNotFlushed;  // MG-1282 (FR-017): the archive is in place, so this is no failure
    if (request.replace) {
        // MG-1282: one replace step, the first that touches an existing archive.
        if (auto s = platform::replaceFile(partial, target, request.replaceOptions); !s.ok()) {
            // The message of replaceFile names no path and ends with the system's reason.
            if (s.error().code != "io.folder_flush")
                return R::fail("ws.archive.io", "the archive could not be given its name; an existing archive was not changed (" + s.error().message + ")");
            folderNotFlushed = s.error().message;
        }
    } else {
        // MG-1282 (FR-015): one step that never replaces a file, also one that appeared since the check above.
        if (auto s = platform::placeNewFile(partial, target, request.replaceOptions); !s.ok()) {
            if (s.error().code == "io.exists") return R::fail("ws.archive.exists", "a file with that name appeared; nothing is overwritten");
            if (s.error().code == "io.no_exclusive_rename") return noSafeName(s);
            if (s.error().code != "io.folder_flush")
                return R::fail("ws.archive.io", "the archive could not be given its name (" + s.error().message + ")");
            folderNotFlushed = s.error().message;
        }
    }
    ArchiveReport report;
    report.path = request.target;
    report.manifest = std::move(m);
    report.snapshot = backup->manifest;
    report.bytes = whole.value().second;
    report.sha256 = whole.value().first;
    report.renderBytes = renderBytes;
    report.renderedHeads = renderedHeads;
    report.withoutCopy = std::move(withoutCopy);
    report.folderNotFlushed = std::move(folderNotFlushed);
    return report;
}

}  // namespace mg::ws
