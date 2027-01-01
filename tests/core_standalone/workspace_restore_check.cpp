// Qt-free restore verification check (MG-349): links only mg_core and runs in every preset including core-only.
// A scripted snapshot store over a memory workspace stands in for the database file (the real SQLite restore, the
// corruption cases and the "original unchanged" proof are tests/workspace_qt/test_workspace_restore.cpp). Covers: an
// existing target is refused before anything is read; a manifest with a schema outside 1..kSchemaVersion is refused
// (ws.restore.schema); a verified backup restores into a new folder (staging renamed, report with versions checked and
// head, restore event recorded); a backup whose copy cannot be opened is refused and leaves no target or staging folder;
// messages carry no absolute paths.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include <optional>

#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

mg::Composition seed(int offset) {
    mg::Composition c;
    c.title = "Restore";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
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

class ScriptedStore final : public WorkspaceStore {
public:
    explicit ScriptedStore(MemoryWorkspaceStore& inner) : inner_(&inner) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner_->read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override { return inner_->write(); }
    bool readOnly() const override { return inner_->readOnly(); }
    mg::Status snapshotInto(const std::string& path, const std::vector<std::string>&) override {
        std::ofstream(fs::path(path), std::ios::binary) << "placeholder copy";
        return mg::okStatus();
    }
    mg::Result<std::vector<std::string>> integrityProblems() override {
        if (checkError) return *checkError;
        return std::vector<std::string>{};
    }
    std::optional<mg::Error> checkError;  // MG-5015: damage stopped the check
    MemoryWorkspaceStore* inner_;
};

bool noPath(const mg::Error& e) { return e.message.find(":\\") == std::string::npos && e.message.find("mg_restore_check") == std::string::npos; }

std::size_t entries(const fs::path& p) {
    std::size_t n = 0;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(p, ec)) {
        (void)e;
        ++n;
    }
    return n;
}

int run() {
    MemoryWorkspaceStore mem;
    auto svc = WorkspaceService::create(mem, "song");
    CHECK(svc.ok());
    auto b = DocumentBridge::attach(svc.value());
    CHECK(b.ok());
    for (int i = 0; i < 3; ++i) CHECK(b->edit(seed(i), "edit").ok());
    ScriptedStore live(mem);
    bool openFails = false;
    std::optional<mg::Error> checkError;
    StoreOpener opener = [&](const std::string&, bool) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
        if (openFails) return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("ws.store.corrupt", "not a database");
        auto s = std::make_unique<ScriptedStore>(mem);
        s->checkError = checkError;
        return std::unique_ptr<WorkspaceStore>(std::move(s));
    };
    const fs::path root = fs::temp_directory_path() / "mg_restore_check";
    const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code ec;
    fs::remove_all(root, ec);
    BackupRequest req;
    req.root = (root / "backups").string();
    auto backup = createBackup(live, req, opener);
    CHECK(backup.ok());

    // Existing target: refused before anything else.
    fs::create_directories(root / "existing");
    auto exists = restoreBackupAsNewWorkspace(backup->directory, (root / "existing").string(), "song.db", opener);
    CHECK(!exists.ok() && exists.error().code == "ws.restore.exists" && noPath(exists.error()));

    // Verified restore into a new folder.
    const auto eventsBefore = mem.read().value()->events(1000000).value().size();
    auto check = verifyBackupForRestore(backup->directory, opener);
    CHECK(check.ok() && check->versionsChecked == backup->manifest.snapshot.revisions.size());
    auto restored = restoreBackupAsNewWorkspace(backup->directory, (root / "restored" / "song").string(), "song.db", opener, UtcTime{1764590400000});
    if (!restored.ok()) std::fprintf(stderr, "%s %s\n", restored.error().code.c_str(), restored.error().message.c_str());
    CHECK(restored.ok());
    CHECK(fs::exists(root / "restored" / "song" / "song.db"));
    CHECK(entries(root / "restored") == 1);  // no staging folder left
    CHECK(restored->versionsChecked == backup->manifest.snapshot.revisions.size() && !restored->head.empty() && restored->manifest == backup->manifest);
    auto events = mem.read().value()->events(1000000);  // the scripted "copy" is this memory store
    CHECK(events.ok() && events->size() == eventsBefore + 1 && events->front().kind == "workspace.restored");
    CHECK(events->front().payload.find(backup->manifest.backupId) != std::string::npos);

    // MG-5015: a check that damage stopped still refuses the restore, and nothing is created.
    for (const char* code : {"ws.store.corrupt", "ws.store.sql"}) {
        checkError = mg::Error{code, "the check stopped"};
        auto stopped = restoreBackupAsNewWorkspace(backup->directory, (root / "stopped").string(), "song.db", opener);
        CHECK(!stopped.ok() && stopped.error().code == code && !fs::exists(root / "stopped"));
        checkError.reset();
    }

    // Newer schema in the manifest: refused before opening anything.
    {
        BackupManifest m = backup->manifest;
        m.snapshot.schemaVersion = kSchemaVersion + 1;
        const fs::path mp = fs::path(backup->directory) / kBackupManifestFile;
        fs::remove(mp);
        std::ofstream(mp, std::ios::binary) << manifestToJson(m);
        auto newer = restoreBackupAsNewWorkspace(backup->directory, (root / "newer").string(), "song.db", opener);
        CHECK(!newer.ok() && newer.error().code == "ws.restore.schema" && !fs::exists(root / "newer"));
        fs::remove(mp);
        std::ofstream(mp, std::ios::binary) << manifestToJson(backup->manifest);
    }
    // Content a version refers to is damaged while the engine-level checks (scripted here) pass and the manifest still
    // matches: the decode of every version refuses it (ws.restore.content) and nothing is created.
    {
        auto rd = mem.read();
        const auto inv = rd.value()->inventory();
        CHECK(inv.ok() && !inv->revisions.empty());
        const auto rev = rd.value()->revision(inv->revisions.back());
        CHECK(rev.ok() && rev.value());
        const std::string envelope = rev.value()->envelopeHash;
        rd.value().reset();
        BackupRequest fresh = req;  // a backup that describes the memory workspace as it is now
        fresh.now = UtcTime{1764590500000};
        auto current = createBackup(live, fresh, opener);
        CHECK(current.ok());
        CHECK(mem.corruptBlobForTest(envelope, "not the envelope"));
        auto content = restoreBackupAsNewWorkspace(current->directory, (root / "content").string(), "song.db", opener);
        if (!content.ok()) std::fprintf(stderr, "content case: %s\n", content.error().code.c_str());
        CHECK(!content.ok() && content.error().code == "ws.restore.content" && !fs::exists(root / "content"));
    }
    // A copy that cannot be opened: refused, nothing left behind.
    openFails = true;
    auto broken = restoreBackupAsNewWorkspace(backup->directory, (root / "broken").string(), "song.db", opener);
    CHECK(!broken.ok() && !fs::exists(root / "broken") && noPath(broken.error()));
    CHECK(entries(root) == 3);  // backups, existing, restored
    fs::remove_all(root, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_restore_core_check) {
    if (run()) return 1;
    std::puts("workspace_restore_check: OK");
    return 0;
}
