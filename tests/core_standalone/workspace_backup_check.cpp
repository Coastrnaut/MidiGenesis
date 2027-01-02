// Qt-free backup creation check (MG-347): links only mg_core and runs in every preset including core-only.
// Memory stores stand in for the database (the engine snapshot itself is covered by test_workspace_backup with real
// SQLite files). A scripted store writes a placeholder copy file and the opener returns a view of a memory store, so
// this check covers the orchestration: manifest codec (canonical bytes, round trip, malformed input), the snapshot
// summary of a memory store (version ids in sequence order, blob digest, counts), publishing exactly two files under
// <root>/<yyyymmddThhmmssmmmZ>-<8 hex>/, a manifest derived from the opened copy, no overwrite, failures at the
// snapshot / open / integrity / identity steps leaving neither a published nor a staging folder, label and root
// validation, the memory store's not-supported snapshot, listing (an unreadable manifest is reported, not skipped),
// verifyBackupFolder (hash mismatch, manifest mismatch, extra file), and no absolute path in any error message.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

mg::Composition seed(int offset) {
    mg::Composition c;
    c.title = "Backup";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// A view of a memory store with a scripted snapshot and integrity report.
class ScriptedStore final : public WorkspaceStore {
public:
    explicit ScriptedStore(MemoryWorkspaceStore& inner) : inner_(&inner) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner_->read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override { return inner_->write(); }
    bool readOnly() const override { return inner_->readOnly(); }
    mg::Status snapshotInto(const std::string& path, const std::vector<std::string>& scrub) override {
        lastScrub = scrub;
        ++snapshots;
        if (failSnapshot) return mg::Status::fail("ws.store.disk_full", "no space left");
        if (fs::exists(fs::path(path))) return mg::Status::fail("ws.backup.exists", "exists");
        std::ofstream out(fs::path(path), std::ios::binary);
        out << "placeholder database copy " << snapshots;
        return mg::okStatus();
    }
    mg::Result<std::vector<std::string>> integrityProblems() override {
        if (checkError) return *checkError;
        return problems;
    }
    MemoryWorkspaceStore* inner_;
    std::vector<std::string> problems;
    std::optional<mg::Error> checkError;  // MG-5015: damage stopped the check
    std::vector<std::string> lastScrub;
    bool failSnapshot = false;
    int snapshots = 0;
};

struct Fixture {
    MemoryWorkspaceStore mem;
    MemoryWorkspaceStore other;
    std::optional<WorkspaceService> svc;
    std::optional<ScriptedStore> live;
    fs::path root;
    std::vector<std::string> copyProblems;
    std::optional<mg::Error> copyCheckError;
    bool openFails = false;
    bool openOther = false;
    int opens = 0;
    bool init(const char* tag) {
        auto s = WorkspaceService::create(mem, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        for (int i = 0; i < 3; ++i)
            if (!b->edit(seed(i), "edit").ok()) return false;
        if (!WorkspaceService::create(other, "other").ok()) return false;
        live.emplace(mem);
        root = fs::temp_directory_path() / (std::string("mg_backup_check_") + tag);
        std::error_code ec;
        fs::remove_all(root, ec);
        return true;
    }
    StoreOpener opener() {
        return [this](const std::string&, bool readOnly) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
            ++opens;
            if (!readOnly) return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("test.mode", "verification opens read-only");
            if (openFails) return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("ws.store.corrupt", "not a database");
            auto s = std::make_unique<ScriptedStore>(openOther ? other : mem);
            s->problems = copyProblems;
            s->checkError = copyCheckError;
            return std::unique_ptr<WorkspaceStore>(std::move(s));
        };
    }
    BackupRequest request(const char* label = "") {
        BackupRequest r;
        r.root = root.string();
        r.label = label;
        r.now = mg::ws::UtcTime{1764590400123};  // 2025-12-01T12:00:00.123Z
        return r;
    }
    std::size_t entries() {
        std::error_code ec;
        std::size_t n = 0;
        if (!fs::exists(root, ec)) return 0;
        for (const auto& e : fs::directory_iterator(root, ec)) {
            (void)e;
            ++n;
        }
        return n;
    }
};

bool noPath(const mg::Error& e) { return e.message.find(":\\") == std::string::npos && e.message.find("/Users/") == std::string::npos && e.message.find("mg_backup_check") == std::string::npos; }

int checkManifestCodec() {
    BackupManifest m;
    m.backupId = "20251201T120000123Z-0000abcd";
    m.createdAt = UtcTime{1764590400123};
    m.reason = BackupReason::Named;
    m.label = "before the bridge rewrite";
    m.fileSha256 = std::string(64, 'a');
    m.fileBytes = 4096;
    m.excluded = {"provider_transcripts", "transcript_settings"};
    m.snapshot.workspaceId = "wsp_x";
    m.snapshot.schemaVersion = 6;
    m.snapshot.branches = {{"main", "brn_1", "rev_2"}};
    m.snapshot.revisions = {"rev_1", "rev_2"};
    m.snapshot.blobCount = 3;
    m.snapshot.blobDigest = std::string(64, 'b');
    m.snapshot.events = 7;
    const std::string text = manifestToJson(m);
    auto back = manifestFromJson(text);
    CHECK(back.ok() && back.value() == m);
    CHECK(manifestToJson(back.value()) == text);  // canonical bytes
    CHECK(text.find("\"schema\": \"mg.backup/1\"") != std::string::npos);
    CHECK(!manifestFromJson("[]").ok() && manifestFromJson("[]").error().code == "ws.backup.manifest");
    CHECK(manifestFromJson("{\"schema\":\"mg.backup/9\"}").error().code == "ws.backup.manifest");
    std::string broken = text;
    broken.replace(broken.find("\"reason\": \"named\""), 17, "\"reason\": \"weekly\"");
    CHECK(!manifestFromJson(broken).ok());
    CHECK(backupFolderName(UtcTime{1764590400123}, 0xabcdu) == "20251201T120000123Z-0000abcd");
    CHECK(backupReasonFromName("scheduled") == BackupReason::Scheduled && !backupReasonFromName("x"));
    return 0;
}

int checkSummary() {
    Fixture f;
    CHECK(f.init("summary"));
    auto rd = f.mem.read();
    auto s = summarizeSnapshot(*rd.value());
    CHECK(s.ok());
    auto hist = f.svc->history("main", kMaxHistoryLimit);
    CHECK(hist.ok() && s->revisions.size() == hist->size());
    CHECK(s->branches.size() == 1 && s->branches.front().name == "main" && s->branches.front().head == s->revisions.back());
    CHECK(s->blobCount > 0 && s->blobDigest.size() == 64 && s->schemaVersion == kSchemaVersion);
    auto again = summarizeSnapshot(*f.mem.read().value());
    CHECK(again.ok() && again.value() == s.value());  // deterministic
    return 0;
}

int checkCreateAndList() {
    Fixture f;
    CHECK(f.init("create"));
    auto info = createBackup(*f.live, f.request("first"), f.opener());
    if (!info.ok()) std::fprintf(stderr, "%s %s\n", info.error().code.c_str(), info.error().message.c_str());
    CHECK(info.ok());
    CHECK(fs::path(info->directory).filename().string() == "20251201T120000123Z-" + info->manifest.backupId.substr(20));
    CHECK(info->manifest.backupId.size() == 28 && info->manifest.backupId.substr(0, 20) == "20251201T120000123Z-");
    CHECK(f.live->lastScrub.size() == 2);  // transcript tables scrubbed by default
    CHECK(info->manifest.excluded == f.live->lastScrub);
    CHECK(f.entries() == 1);  // only the published folder: no staging folder left
    std::size_t files = 0;
    for (const auto& e : fs::directory_iterator(fs::path(info->directory))) {
        const auto n = e.path().filename().string();
        CHECK(n == kBackupDatabaseFile || n == kBackupManifestFile);
        ++files;
    }
    CHECK(files == 2);
    auto summary = summarizeSnapshot(*f.mem.read().value());
    CHECK(summary.ok() && summary.value() == info->manifest.snapshot);  // manifest describes the opened copy
    CHECK(info->manifest.label == "first" && info->manifest.reason == BackupReason::Manual);
    auto verified = verifyBackupFolder(info->directory, f.opener());
    CHECK(verified.ok() && verified.value() == info->manifest);

    // Same name again: refused, nothing overwritten.
    BackupRequest same = f.request();
    same.name = info->manifest.backupId;
    auto dup = createBackup(*f.live, same, f.opener());
    CHECK(!dup.ok() && dup.error().code == "ws.backup.exists" && noPath(dup.error()));
    CHECK(verifyBackupFolder(info->directory, f.opener()).ok());

    // Opt-in transcripts: nothing scrubbed.
    BackupRequest keep = f.request();
    keep.includeTranscripts = true;
    keep.now = UtcTime{1764590401000};
    auto kept = createBackup(*f.live, keep, f.opener());
    CHECK(kept.ok() && f.live->lastScrub.empty() && kept->manifest.excluded.empty());

    // Listing: oldest first, an unreadable manifest is reported, staging folders are not listed.
    fs::create_directory(f.root / "20200101T000000000Z-deadbeef");
    { std::ofstream(f.root / "20200101T000000000Z-deadbeef" / kBackupManifestFile) << "{not json"; }
    fs::create_directory(f.root / ".staging-x");
    auto list = listBackups(f.root.string());
    CHECK(list.ok() && list->size() == 3);
    CHECK(list->front().problem && !list->front().manifest);
    CHECK(list.value()[1].manifest && list.value()[1].manifest->backupId == info->manifest.backupId);
    auto none = listBackups((f.root / "missing").string());
    CHECK(none.ok() && none->empty());

    // verifyBackupFolder: tampered copy, tampered manifest, extra file.
    {
        std::ofstream(fs::path(info->directory) / kBackupDatabaseFile, std::ios::app) << "x";
        auto bad = verifyBackupFolder(info->directory, f.opener());
        CHECK(!bad.ok() && bad.error().code == "ws.backup.hash");
    }
    {
        BackupManifest m = kept->manifest;
        m.snapshot.events += 1;
        fs::remove(fs::path(kept->directory) / kBackupManifestFile);
        { std::ofstream(fs::path(kept->directory) / kBackupManifestFile, std::ios::binary) << manifestToJson(m); }
        auto bad = verifyBackupFolder(kept->directory, f.opener());
        CHECK(!bad.ok() && bad.error().code == "ws.backup.mismatch");
        std::ofstream(fs::path(kept->directory) / "extra.txt") << "x";
        auto extra = verifyBackupFolder(kept->directory, f.opener());
        CHECK(!extra.ok() && extra.error().code == "ws.backup.integrity");
    }
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

int checkFailuresPublishNothing() {
    Fixture f;
    CHECK(f.init("fail"));
    const auto before = summarizeSnapshot(*f.mem.read().value());
    auto expectNothing = [&](const mg::Result<BackupInfo>& r, const char* code) {
        if (r.ok() || r.error().code != code || !noPath(r.error())) {
            std::fprintf(stderr, "expected %s got %s\n", code, r.ok() ? "ok" : r.error().code.c_str());
            return false;
        }
        return f.entries() == 0;
    };
    f.live->failSnapshot = true;
    CHECK(expectNothing(createBackup(*f.live, f.request(), f.opener()), "ws.store.disk_full"));
    f.live->failSnapshot = false;
    f.openFails = true;
    CHECK(expectNothing(createBackup(*f.live, f.request(), f.opener()), "ws.backup.integrity"));
    f.openFails = false;
    f.copyProblems = {"integrity_check: page 3 is never used"};
    CHECK(expectNothing(createBackup(*f.live, f.request(), f.opener()), "ws.backup.integrity"));
    f.copyProblems.clear();
    for (const char* code : {"ws.store.corrupt", "ws.store.sql"}) {  // MG-5015: a check that damage stopped still refuses the backup
        f.copyCheckError = mg::Error{code, "the check stopped"};
        CHECK(expectNothing(createBackup(*f.live, f.request(), f.opener()), code));
    }
    f.copyCheckError.reset();
    f.openOther = true;
    CHECK(expectNothing(createBackup(*f.live, f.request(), f.opener()), "ws.backup.identity"));
    f.openOther = false;
    CHECK(expectNothing(createBackup(*f.live, f.request("bad\nlabel"), f.opener()), "ws.backup.label"));
    CHECK(expectNothing(createBackup(*f.live, f.request(std::string(121, 'x').c_str()), f.opener()), "ws.backup.label"));
    // The memory store itself cannot snapshot.
    {
        auto r = createBackup(f.mem, f.request(), f.opener());
        CHECK(!r.ok() && r.error().code == "ws.store.not_supported");
        std::size_t staging = 0;
        for (const auto& e : fs::directory_iterator(f.root)) {
            (void)e;
            ++staging;
        }
        CHECK(staging == 0);
    }
    // A root that is a file.
    {
        std::error_code ec;
        fs::remove_all(f.root, ec);
        { std::ofstream(f.root) << "file"; }
        auto r = createBackup(*f.live, f.request(), f.opener());
        CHECK(!r.ok() && r.error().code == "ws.backup.root" && noPath(r.error()));
        fs::remove(f.root, ec);
    }
    // The live store was never written.
    const auto after = summarizeSnapshot(*f.mem.read().value());
    CHECK(before.ok() && after.ok() && before.value() == after.value());
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_backup_core_check) {
    if (checkManifestCodec()) return 1;
    if (checkSummary()) return 1;
    if (checkCreateAndList()) return 1;
    if (checkFailuresPublishNothing()) return 1;
    std::puts("workspace_backup_check: OK");
    return 0;
}
