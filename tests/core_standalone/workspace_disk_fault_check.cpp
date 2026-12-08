// Qt-free disk failure handling check (MG-350): links only mg_core and runs in every preset including core-only.
// Covers: the classification table (disk full, permission, locked, I/O, corrupt, other; plain text without paths); a
// commit failure (memory store test hook) through the MG-342 autosave: the save status is failed and never saved, the
// stored head, versions and events are unchanged, paid work is paused, and an explicit retry stores the change once;
// recovery copies: a new project file that loads back equal, a numbered name when the same second is taken, the song's
// own folder refused, a missing folder refused, and the suggested folder never inside the song folder. The real engine
// faults (full, locked, read-only, simulated I/O) are tests/workspace_qt/test_workspace_disk_faults.cpp.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

mg::Composition seed(int offset) {
    mg::Composition c;
    c.title = "Fault: test/song";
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

std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }

int checkClassification() {
    struct Row {
        const char* code;
        DiskFaultKind kind;
    };
    for (const Row& r : {Row{"ws.store.disk_full", DiskFaultKind::DiskFull}, Row{"ws.health.low_space", DiskFaultKind::DiskFull},
                         Row{"ws.store.permission", DiskFaultKind::PermissionDenied}, Row{"ws.store.read_only", DiskFaultKind::PermissionDenied},
                         Row{"ws.store.busy", DiskFaultKind::Locked}, Row{"ws.store.io", DiskFaultKind::Io},
                         Row{"ws.store.corrupt", DiskFaultKind::Corrupt}, Row{"ws.store.sql", DiskFaultKind::Other}}) {
        const DiskFault f = classifyStoreFailure(mg::Error{r.code, "C:\\Users\\someone\\song\\workspace.sqlite: details"});
        CHECK(f.kind == r.kind && f.code == r.code);
        CHECK(!f.message.empty() && !f.action.empty());
        CHECK(f.message.find(":\\") == std::string::npos && f.action.find(":\\") == std::string::npos);
    }
    CHECK(diskFaultKindName(DiskFaultKind::Locked) == "locked");
    return 0;
}

int checkFailedCommitNeverSaved() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    CHECK(svc.ok());
    auto bridge = DocumentBridge::attach(svc.value());
    CHECK(bridge.ok() && bridge->edit(seed(0), "seed").ok());
    SaveTracker tracker;
    auto autosave = EditAutosave::create(bridge.value(), tracker, AutosaveOptions{0, 0});
    CHECK(autosave.ok());
    const auto head0 = svc->snapshot("main").value();
    const auto versions0 = svc->history("main", kMaxHistoryLimit).value().size();
    const auto events0 = store.read().value()->events(1000000).value().size();
    store.failNextCommitForTest();
    autosave->completed(seed(5), "edit", 0);
    const SaveView v = tracker.view();
    CHECK(v.state == SaveState::Failed);
    CHECK(!tracker.criticalPersistenceAvailable());  // paid work paused
    CHECK(svc->snapshot("main").value().revision.id == head0.revision.id);
    CHECK(svc->history("main", kMaxHistoryLimit).value().size() == versions0);
    CHECK(store.read().value()->events(1000000).value().size() == events0);
    CHECK(classifyStoreFailure(v.error ? *v.error : mg::Error{"x", ""}).kind == DiskFaultKind::Io);
    // Explicit retry: stored once, saved with the new head.
    auto retry = autosave->retry();
    (void)retry;
    CHECK(tracker.view().state == SaveState::Saved);
    CHECK(svc->history("main", kMaxHistoryLimit).value().size() == versions0 + 1);
    CHECK(canon(svc->snapshot("main").value().envelope.score) == canon(seed(5)));
    return 0;
}

int checkRecoveryCopy() {
    const fs::path root = fs::temp_directory_path() / "mg_disk_fault_check";
    const mgtest::TempGuard tempGuard(root);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "song");
    fs::create_directories(root / "elsewhere");
    const mg::Composition music = seed(7);
    const UtcTime t{1764590400000};  // 2025-12-01T12:00:00Z
    auto first = writeRecoveryCopy((root / "elsewhere").string(), music, t, (root / "song").string());
    CHECK(first.ok());
    CHECK(fs::path(first.value()).filename().string() == "Fault testsong-recovery-20251201T120000Z.mgproj");
    auto loaded = mg::loadProject(first.value());
    CHECK(loaded.ok() && canon(loaded.value()) == canon(music));
    auto second = writeRecoveryCopy((root / "elsewhere").string(), music, t, (root / "song").string());
    CHECK(second.ok() && second.value() != first.value() && fs::path(second.value()).filename().string().find("-2.mgproj") != std::string::npos);
    CHECK(mg::loadProject(first.value()).ok());  // the first copy was not overwritten
    auto own = writeRecoveryCopy((root / "song").string(), music, t, (root / "song").string());
    CHECK(!own.ok() && own.error().code == "ws.recovery.folder");
    auto missing = writeRecoveryCopy((root / "missing").string(), music, t);
    CHECK(!missing.ok() && missing.error().code == "ws.recovery.folder");
    CHECK(suggestRecoveryFolder((root / "docs").string(), (root / "song").string()) == (root / "docs" / "MidiGenesis Recovery").string());
    CHECK(suggestRecoveryFolder((root / "song").string(), (root / "song").string()) == (root / "song").string());
    fs::remove_all(root, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_disk_fault_core_check) {
    if (checkClassification()) return 1;
    if (checkFailedCommitNeverSaved()) return 1;
    if (checkRecoveryCopy()) return 1;
    std::puts("workspace_disk_fault_check: OK");
    return 0;
}
