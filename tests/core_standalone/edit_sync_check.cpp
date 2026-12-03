// Qt-free MG-366 manual edit synchronization check (mg_core only; every preset including core-only): a manual edit
// through the synchronized document runs a pass that stages a colliding candidate for review, and approving the stale
// candidate is refused while the manual edit stays.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/edit_sync.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(edit_sync_check) {
    using namespace mg;
    using namespace mg::orch;
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * 1920;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    SyncTask task{ws::processIdGenerator().next<ws::IdKind::Task>().take(), defaultReadSet("bass", ReadRegion::bars(1, 8)),
                  IngestScope::bars("bass_specialist", 1, 8, {"Bass"}), false};
    auto doc = SyncedDocument::attach(svc, "main", {task}, ws::processIdGenerator(), [] { return ws::UtcTime{1700000000000}; }).take();
    CHECK(doc.edit(c, "seed").ok());
    const auto head = svc.snapshot("main").take();
    NotePatch p;
    p.modify = {NoteModify{c.tracks[0].notes[2].id, 45, std::nullopt, std::nullopt, std::nullopt}};
    auto stored = storeIngestedCandidate(svc, ws::processIdGenerator(), task.task, CandidateProvenance{"bass_specialist", "offline", "native", false},
                                         head, checkNotePatch(head.envelope.score, task.scope, p), ws::UtcTime{1700000000000});
    CHECK(stored.ok());
    Composition edited = doc.bridge().score();
    edited.tracks[0].notes[2].pitch = 50;
    auto rep = doc.edit(edited, "manual");
    CHECK(rep.ok() && rep.value().ran && rep.value().conflicts.size() == 1);
    CHECK(!approveCandidate(doc.bridge(), stored.value().record, "stale").ok());
    CHECK(svc.snapshot("main").take().envelope.score.tracks[0].notes[2].pitch == 50);
    std::printf("edit_sync_check: OK\n");
    return 0;
}
