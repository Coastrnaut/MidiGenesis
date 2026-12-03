// Qt-free MG-563 check (mg_core only; every preset including core-only): a save whose commit was published but reported
// failed (uncertain outcome) never shows "saved" before it is confirmed; the next retry confirms it - saved, naming the
// stored head, no second version - while a head with different music (another writer) still follows the MG-342 stale
// refusal rule unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ws;

namespace {
mg::Composition song(int pitch) {
    mg::Composition c;
    c.title = "Uncertain";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = pitch + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }
std::size_t versions(WorkspaceService& s) { return s.history("main", kMaxHistoryLimit).value().size(); }
}  // namespace

MG_TEST_MAIN(fault_autosave_uncertain_core_check) {
    // 1. Uncertain commit, then a confirming retry.
    {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "song");
        CHECK(svc.ok());
        auto bridge = DocumentBridge::attach(svc.value());
        CHECK(bridge.ok() && bridge->edit(song(60), "seed").ok());
        SaveTracker tracker;
        auto autosave = EditAutosave::create(bridge.value(), tracker, AutosaveOptions{0, 0});
        CHECK(autosave.ok());
        const std::size_t before = versions(svc.value());
        store.reportNextCommitFailedForTest();
        const mg::Composition edited = song(64);
        auto first = autosave->completed(edited, "edit", 0);
        CHECK(first.outcome == FlushOutcome::Failed);
        CHECK(tracker.view().state == SaveState::Failed);
        CHECK(saveBadge(tracker.view()).retryOffered);
        CHECK(!tracker.criticalPersistenceAvailable());
        // The change is in fact stored (published before the error was reported).
        const auto stored = svc.value().snapshot("main").value();
        CHECK(canon(stored.envelope.score) == canon(edited));
        CHECK(versions(svc.value()) == before + 1);
        auto retry = autosave->retry();
        CHECK(retry.outcome == FlushOutcome::Committed);
        CHECK(retry.confirmed);
        CHECK(tracker.view().state == SaveState::Saved);
        CHECK(tracker.view().token.has_value() && tracker.view().token->str() == stored.token.str());
        CHECK(tracker.criticalPersistenceAvailable());
        CHECK(versions(svc.value()) == before + 1);  // no duplicate version
        CHECK(canon(autosave->working()) == canon(edited));
        CHECK(!autosave->hasPending());
    }
    // 2. Another writer stored different music: the stale rule is unchanged (refused, never "saved" by confirmation).
    {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "song");
        CHECK(svc.ok());
        auto bridge = DocumentBridge::attach(svc.value());
        CHECK(bridge.ok() && bridge->edit(song(60), "seed").ok());
        auto other = DocumentBridge::attach(svc.value());
        CHECK(other.ok());
        SaveTracker tracker;
        auto autosave = EditAutosave::create(bridge.value(), tracker, AutosaveOptions{0, 0});
        CHECK(autosave.ok());
        store.failNextCommitForTest();  // a plain failure: nothing stored
        CHECK(autosave->completed(song(64), "edit", 0).outcome == FlushOutcome::Failed);
        CHECK(other->edit(song(70), "other writer").ok());
        auto retry = autosave->retry();
        CHECK(retry.outcome == FlushOutcome::Refused);
        CHECK(!retry.confirmed);
        CHECK(retry.error && retry.error->code == "ws.service.stale");
        CHECK(tracker.view().state != SaveState::Saved);
        CHECK(canon(svc.value().snapshot("main").value().envelope.score) == canon(song(70)));
    }
    std::printf("fault_autosave_uncertain_check: OK\n");
    return 0;
}
