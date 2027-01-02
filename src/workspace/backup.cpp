// Backup creation (MG-347). See include/midigenesis/workspace/backup.h and
// specs/347-mg-347-backup-creation/contracts/backup.md.
#include "midigenesis/workspace/backup.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/transcripts.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}
Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }

fs::path u8path(const std::string& s) { return pathFromUtf8(s); }
std::string u8string(const fs::path& p) { return pathToUtf8(p); }

bool validLabel(const std::string& s) {
    if (s.size() > kMaxBackupLabelBytes) return false;
    return std::none_of(s.begin(), s.end(), [](char c) {
        const auto u = static_cast<unsigned char>(c);
        return u < 0x20 || u == 0x7f;
    });
}

// Removes a staging folder; failures are ignored (the folder name starts with a dot and is never listed).
void removeQuietly(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

Json summaryJson(const SnapshotSummary& s) {
    Json j = Json::object();
    j["workspaceId"] = Json(s.workspaceId);
    j["schemaVersion"] = Json(s.schemaVersion);
    Json branches = Json::array();
    for (const auto& b : s.branches) {
        Json o = Json::object();
        o["name"] = Json(b.name);
        o["id"] = Json(b.id);
        o["head"] = Json(b.head);
        branches.push(o);
    }
    j["branches"] = branches;
    Json revs = Json::array();
    for (const auto& r : s.revisions) revs.push(Json(r));
    j["revisions"] = revs;
    j["blobCount"] = Json(static_cast<std::uint64_t>(s.blobCount));
    j["blobDigest"] = Json(s.blobDigest);
    Json counts = Json::object();
    counts["events"] = Json(static_cast<std::uint64_t>(s.events));
    counts["candidates"] = Json(static_cast<std::uint64_t>(s.candidates));
    counts["proposals"] = Json(static_cast<std::uint64_t>(s.proposals));
    counts["decisions"] = Json(static_cast<std::uint64_t>(s.decisions));
    counts["sessions"] = Json(static_cast<std::uint64_t>(s.sessions));
    counts["tasks"] = Json(static_cast<std::uint64_t>(s.tasks));
    j["counts"] = counts;
    if (s.history) j["history"] = historyManifestToJson(*s.history);  // MG-390
    return j;
}

bool nonNegativeInt(const Json& j) { return j.isInt() && j.asInt() >= 0; }

std::optional<SnapshotSummary> summaryFrom(const Json& j) {
    if (!j.isObject() || !j["workspaceId"].isString() || !j["schemaVersion"].isInt() || !j["branches"].isArray() ||
        !j["revisions"].isArray() || !nonNegativeInt(j["blobCount"]) || !j["blobDigest"].isString() || !j["counts"].isObject())
        return std::nullopt;
    SnapshotSummary s;
    s.workspaceId = j["workspaceId"].asString();
    s.schemaVersion = static_cast<int>(j["schemaVersion"].asInt());
    for (const auto& b : j["branches"].asArray()) {
        if (!b.isObject() || !b["name"].isString() || !b["id"].isString() || !b["head"].isString()) return std::nullopt;
        s.branches.push_back({b["name"].asString(), b["id"].asString(), b["head"].asString()});
    }
    for (const auto& r : j["revisions"].asArray()) {
        if (!r.isString()) return std::nullopt;
        s.revisions.push_back(r.asString());
    }
    s.blobCount = static_cast<std::size_t>(j["blobCount"].asInt());
    s.blobDigest = j["blobDigest"].asString();
    const Json& c = j["counts"];
    for (const char* k : {"events", "candidates", "proposals", "decisions", "sessions", "tasks"})
        if (!nonNegativeInt(c[k])) return std::nullopt;
    s.events = static_cast<std::size_t>(c["events"].asInt());
    s.candidates = static_cast<std::size_t>(c["candidates"].asInt());
    s.proposals = static_cast<std::size_t>(c["proposals"].asInt());
    s.decisions = static_cast<std::size_t>(c["decisions"].asInt());
    s.sessions = static_cast<std::size_t>(c["sessions"].asInt());
    s.tasks = static_cast<std::size_t>(c["tasks"].asInt());
    if (j.contains("history")) {  // MG-390; absent in manifests written before it
        auto h = historyManifestFromJson(j["history"]);
        if (!h.ok()) return std::nullopt;
        s.history = std::move(h).take();
    }
    return s;
}

Result<std::string> readSmallFile(const fs::path& p, std::size_t limit) {
    std::error_code ec;
    const auto size = fs::file_size(p, ec);
    if (ec) return fail<std::string>("ws.backup.missing", "a backup file is missing or unreadable");
    if (size > limit) return fail<std::string>("ws.backup.manifest", "the backup manifest is too large");
    std::ifstream in(p, std::ios::binary);
    if (!in) return fail<std::string>("ws.backup.missing", "a backup file cannot be opened");
    std::string out(static_cast<std::size_t>(size), '\0');
    in.read(out.data(), static_cast<std::streamsize>(out.size()));
    if (static_cast<std::size_t>(in.gcount()) != out.size()) return fail<std::string>("ws.backup.io", "a backup file could not be read completely");
    return out;
}

// Summary of the store without the history description (MG-4084: also the live song's, for the size estimate).
Result<SnapshotSummary> summarizeWithoutHistory(StoreReader& reader) {
    using R = Result<SnapshotSummary>;
    auto w = reader.workspace();
    if (!w.ok()) return w.error();
    if (!w.value()) return R::fail("ws.backup.integrity", "the store holds no workspace record");
    auto inv = reader.inventory();
    if (!inv.ok()) return inv.error();
    auto branches = reader.branches();
    if (!branches.ok()) return branches.error();
    SnapshotSummary s;
    s.workspaceId = w.value()->id.str();
    s.schemaVersion = inv->schemaVersion;
    for (const auto& b : branches.value()) s.branches.push_back({b.name, b.id.str(), b.head ? b.head->str() : std::string()});
    std::sort(s.branches.begin(), s.branches.end(), [](const BackupBranch& a, const BackupBranch& b) { return a.name < b.name; });
    for (const auto& r : inv->revisions) s.revisions.push_back(r.str());
    std::vector<std::string> hashes = inv->blobHashes;
    std::sort(hashes.begin(), hashes.end());
    std::string joined;
    for (std::size_t i = 0; i < hashes.size(); ++i) {
        if (i) joined.push_back('\n');
        joined += hashes[i];
    }
    s.blobCount = hashes.size();
    s.blobDigest = sha256Hex(joined);
    s.events = inv->events;
    s.candidates = inv->candidates;
    s.proposals = inv->proposals;
    s.decisions = inv->decisions;
    s.sessions = inv->sessions;
    s.tasks = inv->tasks;
    return s;
}

Status writeNewFile(const fs::path& p, const std::string& bytes) {
    std::error_code ec;
    if (fs::exists(p, ec)) return Status::fail("ws.backup.exists", "a backup file already exists; nothing is overwritten");
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return Status::fail("ws.backup.io", "the backup manifest cannot be created");
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.flush();
    if (!out) return Status::fail("ws.backup.io", "the backup manifest could not be written completely");
    return okStatus();
}

// Integrity report and summary of a database file opened read-only (an older copy through openBackupCopy's private
// upgraded copy; the summary then reports the copy's own schema, so the manifest comparison stays exact).
Result<SnapshotSummary> checkCopy(const std::string& file, const StoreOpener& open) {
    auto copy = openBackupCopy(file, open);
    if (!copy.ok()) return err("ws.backup.integrity", "the backup copy cannot be opened (" + copy.error().code + ")");
    auto problems = copy.value().store->integrityProblems();
    if (!problems.ok()) return problems.error();
    if (!problems.value().empty()) {
        std::string msg = std::to_string(problems.value().size()) + " problem(s) in the backup copy: " + problems.value().front();
        return err("ws.backup.integrity", msg.substr(0, 400));
    }
    auto rd = copy.value().store->read();
    if (!rd.ok()) return rd.error();
    auto summary = summarizeSnapshot(*rd.value());
    if (!summary.ok()) return summary.error();
    if (copy.value().upgradedFrom > 0) summary.value().schemaVersion = copy.value().upgradedFrom;
    summary.value().events -= std::min(summary.value().events, copy.value().openEvents);
    // MG-390: the listed objects are part of the recomputed history; their bytes are re-hashed by the store's integrity
    // report above, and a restore decodes every version (MG-349), so no separate object pass runs here.
    // Every branch head must be a stored version of the copy (a readable head).
    for (const auto& b : summary->branches) {
        if (b.head.empty()) continue;
        auto id = RevisionId::parse(b.head);
        if (!id.ok()) return err("ws.backup.integrity", "a branch head is malformed in the backup copy");
        auto r = rd.value()->revision(id.value());
        if (!r.ok()) return r.error();
        if (!r.value()) return err("ws.backup.integrity", "a branch head is missing from the backup copy");
    }
    return summary;
}

}  // namespace

BackupCopyStore::BackupCopyStore(BackupCopyStore&& o) noexcept
    : store(std::move(o.store)), scratch(std::move(o.scratch)), upgradedFrom(o.upgradedFrom), openEvents(o.openEvents) {
    o.scratch.clear();
}
BackupCopyStore& BackupCopyStore::operator=(BackupCopyStore&& o) noexcept {
    if (this != &o) {
        store.reset();
        if (!scratch.empty()) {
            std::error_code ignored;
            fs::remove_all(u8path(scratch), ignored);
        }
        store = std::move(o.store);
        scratch = std::move(o.scratch);
        upgradedFrom = o.upgradedFrom;
        openEvents = o.openEvents;
        o.scratch.clear();
    }
    return *this;
}
BackupCopyStore::~BackupCopyStore() {
    store.reset();  // closed before its folder goes
    if (!scratch.empty()) {
        std::error_code ignored;
        fs::remove_all(u8path(scratch), ignored);
    }
}

Result<BackupCopyStore> openBackupCopy(const std::string& file, const StoreOpener& open) {
    using R = Result<BackupCopyStore>;
    BackupCopyStore out;
    auto direct = open(file, true);
    if (direct.ok()) {
        out.store = std::move(direct).take();
        return out;
    }
    if (direct.error().code != "ws.store.read_only") return direct.error();
    // The copy needs a schema upgrade. Its own schema is the SQLite header's user_version (offset 60, 4 bytes, big-endian).
    int from = 0;
    {
        std::ifstream in(u8path(file), std::ios::binary);
        unsigned char h[64] = {};
        if (!in.read(reinterpret_cast<char*>(h), sizeof(h))) return R::fail("ws.backup.io", "the backup copy header cannot be read");
        from = (int(h[60]) << 24) | (int(h[61]) << 16) | (int(h[62]) << 8) | int(h[63]);
    }
    if (from < 1 || from >= kSchemaVersion) return direct.error();
    std::random_device rnd;
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "%08x", static_cast<unsigned>(rnd()));
    std::error_code ec;
    const fs::path dir = fs::temp_directory_path(ec) / ("mg-backup-check-" + std::string(suffix));
    if (ec || !fs::create_directory(dir, ec) || ec)
        return R::fail("ws.backup.io", "a temporary folder for checking an older copy cannot be made");
    out.scratch = u8string(dir);
    out.upgradedFrom = from;
    if (!fs::copy_file(u8path(file), dir / "older-copy.sqlite", fs::copy_options::none, ec) || ec)
        return R::fail("ws.backup.io", "an older backup copy cannot be copied for checking");
    const UtcTime opened = utcNow();
    auto upgraded = open(u8string(dir / "older-copy.sqlite"), false);
    if (!upgraded.ok()) return upgraded.error();
    out.store = std::move(upgraded).take();
    // A writable open appends a durability.verified event when this machine's SQLite modes or version differ from the
    // copy's latest (MG-337; on linux-ci the engine version differs from the Windows copy's). It describes this check,
    // not the copy, so it is counted here and left out of the copy's summary.
    auto rd = out.store->read();
    if (!rd.ok()) return rd.error();
    auto newest = rd.value()->events(1);
    if (!newest.ok()) return newest.error();
    if (!newest.value().empty() && newest.value().front().kind == kDurabilityEventKind && newest.value().front().createdAt >= opened)
        out.openEvents = 1;
    return out;
}

std::string_view backupReasonName(BackupReason r) {
    switch (r) {
        case BackupReason::Manual: return "manual";
        case BackupReason::Scheduled: return "scheduled";
        case BackupReason::Named: return "named";
    }
    return "manual";
}

std::optional<BackupReason> backupReasonFromName(std::string_view name) {
    for (auto r : {BackupReason::Manual, BackupReason::Scheduled, BackupReason::Named})
        if (backupReasonName(r) == name) return r;
    return std::nullopt;
}

std::string backupFolderName(UtcTime t, std::uint32_t random) {
    std::string stamp;
    for (char c : formatUtc(t))  // 2026-12-01T12:34:56.789Z -> 20261201T123456789Z
        if (c != '-' && c != ':' && c != '.') stamp.push_back(c);
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "-%08x", static_cast<unsigned>(random));
    return stamp + suffix;
}

std::string manifestToJson(const BackupManifest& m) {
    Json j = Json::object();
    j["schema"] = Json(kBackupManifestSchema);
    j["backupId"] = Json(m.backupId);
    j["createdAt"] = Json(formatUtc(m.createdAt));
    j["reason"] = Json(backupReasonName(m.reason));
    j["label"] = Json(m.label);
    j["file"] = Json(m.file);
    j["fileSha256"] = Json(m.fileSha256);
    j["fileBytes"] = Json(m.fileBytes);
    Json ex = Json::array();
    for (const auto& t : m.excluded) ex.push(Json(t));
    j["excluded"] = ex;
    j["snapshot"] = summaryJson(m.snapshot);
    return j.dump(2) + "\n";
}

Result<BackupManifest> manifestFromJson(std::string_view text, std::size_t limit) {
    using R = Result<BackupManifest>;
    if (text.size() > limit) return R::fail("ws.backup.manifest", "the backup manifest is too large");
    // MG-4084: the JSON limits move with the file limit (Json::parse has its own 64 MiB default).
    Json::Limits jl;
    const std::size_t factor = std::max<std::size_t>(1, (limit + kMaxManifestBytes - 1) / kMaxManifestBytes);
    jl.maxBytes = std::max(limit, jl.maxBytes);
    jl.maxElements = jl.maxElements * factor;
    auto j = Json::parse(text, jl);
    if (!j.ok() || !j.value().isObject()) return R::fail("ws.backup.manifest", "the backup manifest is not a JSON object");
    const Json& o = j.value();
    if (o["schema"].asString() != kBackupManifestSchema) return R::fail("ws.backup.manifest", "unknown backup manifest schema");
    BackupManifest m;
    auto created = parseUtc(o["createdAt"].asString());
    auto reason = backupReasonFromName(o["reason"].asString());
    auto summary = summaryFrom(o["snapshot"]);
    if (!o["backupId"].isString() || !created.ok() || !reason || !o["label"].isString() || !o["file"].isString() ||
        !o["fileSha256"].isString() || !nonNegativeInt(o["fileBytes"]) || !o["excluded"].isArray() || !summary)
        return R::fail("ws.backup.manifest", "the backup manifest is incomplete or malformed");
    m.backupId = o["backupId"].asString();
    m.createdAt = created.value();
    m.reason = *reason;
    m.label = o["label"].asString();
    m.file = o["file"].asString();
    m.fileSha256 = o["fileSha256"].asString();
    m.fileBytes = static_cast<std::uint64_t>(o["fileBytes"].asInt());
    for (const auto& t : o["excluded"].asArray()) {
        if (!t.isString()) return R::fail("ws.backup.manifest", "the backup manifest is incomplete or malformed");
        m.excluded.push_back(t.asString());
    }
    m.snapshot = *summary;
    if (m.file != kBackupDatabaseFile || !validLabel(m.label)) return R::fail("ws.backup.manifest", "the backup manifest is malformed");
    return m;
}

Result<BackupManifest> readBackupManifest(const std::string& directory, std::size_t limit) {
    auto text = readSmallFile(u8path(directory) / kBackupManifestFile, limit);
    if (!text.ok()) return text.error();
    return manifestFromJson(text.value(), limit);
}

Result<SnapshotSummary> summarizeSnapshot(StoreReader& reader) {
    auto basic = summarizeWithoutHistory(reader);
    if (!basic.ok()) return basic.error();
    SnapshotSummary s = std::move(basic).take();
    auto history = buildHistoryManifest(reader);  // MG-390
    if (!history.ok()) return history.error();
    s.history = std::move(history).take();
    return s;
}

Result<BackupInfo> createBackup(WorkspaceStore& live, const BackupRequest& request, const StoreOpener& open) {
    using R = Result<BackupInfo>;
    if (!open) return R::fail("ws.backup.root", "no store opener");
    if (!validLabel(request.label)) return R::fail("ws.backup.label", "a backup label is at most 120 bytes without control characters");
    if (request.root.empty()) return R::fail("ws.backup.root", "no backup folder was given");
    const fs::path root = u8path(request.root);
    std::error_code ec;
    if (fs::exists(root, ec)) {
        if (!fs::is_directory(root, ec)) return R::fail("ws.backup.root", "the backup location is not a folder");
    } else if (!fs::create_directories(root, ec) || ec) {
        return R::fail("ws.backup.root", "the backup folder cannot be created");
    }
    const UtcTime now = request.now.value_or(utcNow());
    std::random_device rnd;
    const std::string name = request.name.value_or(backupFolderName(now, static_cast<std::uint32_t>(rnd())));
    if (name.empty() || name.front() == '.' || name.find_first_of("/\\:") != std::string::npos)
        return R::fail("ws.backup.root", "invalid backup folder name");
    std::vector<std::string> scrub;
    if (!request.includeTranscripts)
        for (auto t : workspaceExportExclusions()) scrub.emplace_back(t);
    if (!request.includeLocalOnlyDrafts) scrub.emplace_back(kLocalOnlyDraftsExclusion);  // MG-624
    if (!request.includeExchangeRecords) scrub.emplace_back(kExchangeRecordsExclusion);  // MG-4207, after the transcripts
    const auto makeManifest = [&](SnapshotSummary summary, std::string sha, std::uint64_t bytes) {
        BackupManifest m;
        m.backupId = name;
        m.createdAt = now;
        m.reason = request.reason;
        m.label = request.label;
        m.fileSha256 = std::move(sha);
        m.fileBytes = bytes;
        m.excluded = scrub;
        m.snapshot = std::move(summary);
        return m;
    };
    const char* kTooLarge = "the backup manifest is too large even without the history description";
    // Identity of the live workspace (read before the snapshot; the copy must be the same workspace). MG-4084: the live
    // song's summary without the history description, with the hash and size at full width, is the smallest manifest
    // this backup can have; over the limit, nothing is copied and no folder is made.
    std::string liveId;
    {
        auto rd = live.read();
        if (!rd.ok()) return rd.error();
        auto w = rd.value()->workspace();
        if (!w.ok()) return w.error();
        if (!w.value()) return R::fail("ws.backup.identity", "the live store holds no workspace record");
        liveId = w.value()->id.str();
        auto basic = summarizeWithoutHistory(*rd.value());
        if (!basic.ok()) return basic.error();
        const BackupManifest estimate = makeManifest(std::move(basic).take(), std::string(64, '0'),
                                                     static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
        if (manifestToJson(estimate).size() > request.manifestLimit) return R::fail("ws.backup.manifest", kTooLarge);
    }
    const fs::path finalDir = root / u8path(name);
    const fs::path staging = root / u8path(".staging-" + name);
    if (fs::exists(finalDir, ec) || fs::exists(staging, ec)) return R::fail("ws.backup.exists", "a backup with this name already exists; nothing is overwritten");
    if (!fs::create_directory(staging, ec) || ec) return R::fail("ws.backup.io", "the backup staging folder cannot be created");

    bool historyLeftOut = false;
    const auto fault = [&](std::string_view step) -> std::optional<Error> {
        if (!request.faultForTest) return std::nullopt;
        return request.faultForTest(step, u8string(staging));
    };
    auto run = [&]() -> Result<BackupManifest> {
        const fs::path dbFile = staging / kBackupDatabaseFile;
        // The engine's own message can name the target file: keep the code, use a plain sentence (FR-008).
        if (auto s = live.snapshotInto(u8string(dbFile), scrub); !s.ok())
            return err(s.error().code.c_str(), "the backup snapshot could not be written (" + s.error().code + ")");
        if (auto f = fault("copied")) return *f;
        auto hash = sha256File(u8string(dbFile));
        if (!hash.ok()) return err("ws.backup.io", "the backup copy cannot be read");
        auto summary = checkCopy(u8string(dbFile), open);
        if (!summary.ok()) return summary.error();
        if (summary->workspaceId != liveId) return err("ws.backup.identity", "the backup copy is another workspace");
        BackupManifest m = makeManifest(std::move(summary).take(), hash->first, hash->second);
        // Verification only read the copy: the file must be byte-identical to what was hashed.
        auto again = sha256File(u8string(dbFile));
        if (!again.ok() || again.value() != hash.value()) return err("ws.backup.mismatch", "the backup copy changed while it was verified");
        // Exactly the database copy so far (no side files left by the verification open).
        std::size_t entries = 0;
        for (const auto& e : fs::directory_iterator(staging, ec)) {
            (void)e;
            ++entries;
        }
        if (ec || entries != 1) return err("ws.backup.io", "unexpected files in the backup staging folder");
        // MG-4084: the history description is optional; a manifest over the limit is written without it.
        std::string text = manifestToJson(m);
        if (text.size() > request.manifestLimit && m.snapshot.history) {
            m.snapshot.history.reset();
            historyLeftOut = true;
            text = manifestToJson(m);
        }
        if (text.size() > request.manifestLimit) return err("ws.backup.manifest", kTooLarge);
        if (auto f = fault("manifest")) return *f;
        if (auto s = writeNewFile(staging / kBackupManifestFile, text); !s.ok()) return s.error();
        if (auto f = fault("written")) return *f;
        // MG-4084: the backup counts as made only when the reading step of listing, verification and restore gives the
        // written manifest back from the staging folder.
        auto back = readBackupManifest(u8string(staging), request.manifestLimit);
        if (!back.ok()) return back.error();
        if (!(back.value() == m)) return err("ws.backup.manifest", "the backup manifest does not read back as written");
        return m;
    };
    auto manifest = run();
    if (!manifest.ok()) {
        removeQuietly(staging);
        return manifest.error();
    }
    // One folder rename on the same volume; never replaces an existing folder. MG-5245: a scanner may still be reading the copy.
    if (const auto s = platform::renameFolder(staging, finalDir); !s.ok()) {
        removeQuietly(staging);
        return R::fail("ws.backup.io", "the backup could not be finished: " + s.error().message);
    }
    return BackupInfo{u8string(finalDir), std::move(manifest).take(), historyLeftOut};
}

Result<BackupManifest> verifyBackupFolder(const std::string& directory, const StoreOpener& open) {
    using R = Result<BackupManifest>;
    if (!open) return R::fail("ws.backup.integrity", "no store opener");
    const fs::path dir = u8path(directory);
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return R::fail("ws.backup.missing", "the backup folder does not exist");
    std::size_t entries = 0;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string f = u8string(e.path().filename());
        if (f != kBackupDatabaseFile && f != kBackupManifestFile) return R::fail("ws.backup.integrity", "the backup folder holds unexpected files");
        if (e.is_symlink(ec) || !e.is_regular_file(ec)) return R::fail("ws.backup.integrity", "the backup folder holds a link or folder");
        ++entries;
    }
    if (ec || entries != 2) return R::fail("ws.backup.missing", "the backup folder is incomplete");
    auto m = readBackupManifest(directory);
    if (!m.ok()) return m.error();
    const std::string dbFile = u8string(dir / kBackupDatabaseFile);
    auto hash = sha256File(dbFile);
    if (!hash.ok()) return R::fail("ws.backup.missing", "the backup copy cannot be read");
    if (hash->first != m->fileSha256 || hash->second != m->fileBytes)
        return R::fail("ws.backup.hash", "the backup copy does not match its recorded hash");
    auto summary = checkCopy(dbFile, open);
    if (!summary.ok()) return summary.error();
    // MG-390: manifests written before the history description existed are compared without it.
    SnapshotSummary recomputed = summary.value();
    if (!m->snapshot.history) recomputed.history.reset();
    if (!(recomputed == m->snapshot)) return R::fail("ws.backup.mismatch", "the backup manifest does not describe its copy");
    auto after = sha256File(dbFile);
    if (!after.ok() || after.value() != hash.value()) return R::fail("ws.backup.mismatch", "the backup copy changed while it was verified");
    return m;
}

Result<std::vector<BackupListing>> listBackups(const std::string& root) {
    std::vector<BackupListing> out;
    const fs::path dir = u8path(root);
    std::error_code ec;
    if (!fs::exists(dir, ec)) return out;
    if (!fs::is_directory(dir, ec)) return Result<std::vector<BackupListing>>::fail("ws.backup.root", "the backup location is not a folder");
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = u8string(e.path().filename());
        if (name.empty() || name.front() == '.' || !e.is_directory(ec)) continue;
        BackupListing l;
        l.directory = u8string(e.path());
        auto m = readBackupManifest(l.directory);
        if (m.ok() && m->backupId == name) l.manifest = std::move(m).take();
        else l.problem = m.ok() ? Error{"ws.backup.manifest", "the manifest names another backup"} : m.error();
        out.push_back(std::move(l));
    }
    if (ec) return Result<std::vector<BackupListing>>::fail("ws.backup.io", "the backup folder cannot be listed");
    std::sort(out.begin(), out.end(), [](const BackupListing& a, const BackupListing& b) { return a.directory < b.directory; });
    return out;
}

}  // namespace mg::ws
