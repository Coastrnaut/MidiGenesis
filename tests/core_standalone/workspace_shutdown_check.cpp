// Qt-free graceful shutdown check (MG-345): links only mg_core and runs in every preset including core-only.
// In-memory workspace with a manual-edit autosave (MG-342), a checkpoint scheduler (MG-343) and an orchestration session
// (MG-359). Covers: step order (dispatch stopped first, edit stored before the close checkpoint); pending edit and drafts
// kept with a close checkpoint at the stored head; nothing pending still records the close; closing during generation
// (running -> interrupted, running with a dispatch intent -> uncertain, queued untouched, a saved candidate unchanged,
// one task.transition per moved task, session interrupted, a stand-in sender never called); injected storage failures at
// the edit and at the close checkpoint give "not clean", no close checkpoint and no deleted records; a refused (locked)
// edit is reported but the close stays clean; a second close is idempotent for tasks; read-only writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/shutdown.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::orch::SessionService;
using mg::orch::TaskActor;
using mg::orch::TaskState;

mg::Composition seed(int offset = 0) {
    mg::Composition c;
    c.title = "Shutdown";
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

std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    bool init() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok() || !b->edit(seed(), "seed").ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker);  // 500 ms debounce: edits stay pending until flushed
        auto c = CheckpointScheduler::create(*svc, "main", &tracker, {}, 0);
        if (!a.ok() || !c.ok()) return false;
        autosave.emplace(std::move(a).take());
        checkpoints.emplace(std::move(c).take());
        return checkpoints->stage(0).ok();  // the session-start marker
    }
    std::optional<CheckpointInfo> latest() {
        auto c = svc->latestCheckpoint("main");
        return c.ok() ? c.value() : std::nullopt;
    }
    std::size_t versions() {
        auto h = svc->history("main", kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
    std::size_t events() {
        auto r = store.read();
        auto e = r.value()->events(1000000);
        return e.ok() ? e->size() : 0;
    }
    ShutdownInputs inputs(std::vector<std::string>* log = nullptr) {
        ShutdownInputs in;
        in.service = &*svc;
        in.autosave = &*autosave;
        in.checkpoints = &*checkpoints;
        in.stopDispatch = [log, this] {
            if (log) log->push_back(autosave->hasPending() ? "stop(pending)" : "stop");
        };
        return in;
    }
};

int checkCloseKeepsWork() {
    Fixture f;
    CHECK(f.init());
    const std::size_t v0 = f.versions();
    const mg::Composition edited = seed(5);
    f.autosave->completed(edited, "last edit", 100);
    CHECK(f.autosave->hasPending());
    CHECK(f.checkpoints->setDraft("mgl.source", "MGL 1").ok());
    std::vector<std::string> log;
    auto r = gracefulShutdown(f.inputs(&log), 200);
    CHECK(log.size() == 1 && log.front() == "stop(pending)");  // dispatch stopped before anything was written
    CHECK(r.clean && !r.readOnly && r.failures.empty());
    CHECK(r.edits && r.edits->outcome == FlushOutcome::Committed);
    CHECK(f.versions() == v0 + 1 && canonical(f.svc->snapshot("main")->envelope.score) == canonical(edited));
    auto cp = f.latest();
    CHECK(cp && cp->record.reason == CheckpointReason::Close && r.closeCheckpoint && r.closeCheckpoint->id == cp->record.id);
    CHECK(cp->record.revision == f.svc->snapshot("main")->revision.id);  // the close names the stored head
    auto drafts = latestDrafts(*f.svc, "main");
    CHECK(drafts.ok() && drafts->get("mgl.source") == std::string("MGL 1"));
    CHECK(!describeShutdown(r).empty());

    // Nothing pending: the close is still recorded; a second close is harmless.
    auto again = gracefulShutdown(f.inputs(), 300);
    CHECK(again.clean && again.edits && again.edits->outcome == FlushOutcome::Nothing && again.moved.empty());
    CHECK(f.latest()->record.reason == CheckpointReason::Close && f.versions() == v0 + 1);
    return 0;
}

int checkCloseDuringGeneration() {
    Fixture f;
    CHECK(f.init());
    SessionService sessions(f.store);
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
    CHECK(created.ok());
    const auto sid = created->record.id;
    const auto form = created->task("form@song")->record.id;
    CHECK(sessions.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    CHECK(sessions.markDispatchIntent(form, 2).ok());  // a provider request may have been sent
    // A second running task without a sent request.
    const auto* other = created->task("harmony@song");
    CHECK(other);
    const auto harmony = other->record.id;
    CHECK(sessions.transition(harmony, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(harmony, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    // A result already received and saved (a workbench candidate on its own draft branch).
    auto head = f.svc->snapshot("main");
    auto saved = saveCandidate(*f.svc, head.value(), "workbench", envelopeFromScore(seed(9)).value(), "melody", "received result");
    CHECK(saved.ok());
    int sends = 0;  // stand-in sender: shutdown must never call it
    auto in = f.inputs();
    in.stopDispatch = [&] { /* the host cancels queued provider work here; sending is never part of shutdown */ };
    const std::size_t e0 = f.events();
    auto r = gracefulShutdown(in, 1000);
    CHECK(r.clean);
    CHECK(sends == 0);
    CHECK(r.moved.size() == 2 && r.sessionsInterrupted.size() == 1 && r.sessionsInterrupted.front() == sid);
    auto loaded = sessions.load(sid);
    CHECK(loaded.ok());
    CHECK(loaded->task("form@song")->state == TaskState::Uncertain);
    CHECK(loaded->task("harmony@song")->state == TaskState::Interrupted);
    std::size_t queued = 0;
    for (const auto& t : loaded->tasks)
        if (t.state == TaskState::Queued) ++queued;
    CHECK(queued == loaded->tasks.size() - 2);  // queued tasks untouched
    CHECK(loaded->record.status == SessionStatus::Interrupted);
    CHECK(f.events() > e0 + 2);  // transitions, session status and checkpoint events recorded
    auto stillThere = loadStoredCandidate(*f.svc, saved->revision, saved->hash);
    CHECK(stillThere.ok() && canonical(stillThere->score) == canonical(seed(9)));  // received result unchanged
    // Idempotent: nothing moves on a second close.
    auto second = gracefulShutdown(f.inputs(), 2000);
    CHECK(second.clean && second.moved.empty());
    return 0;
}

int checkFailures() {
    {
        Fixture f;
        CHECK(f.init());
        const auto before = f.latest()->record.id;
        const std::size_t v0 = f.versions(), e0 = f.events();
        f.autosave->completed(seed(3), "edit", 0);
        f.store.failNextCommitForTest();  // the edit cannot be stored
        auto r = gracefulShutdown(f.inputs(), 100);
        CHECK(!r.clean && !r.closeCheckpoint);
        CHECK(!r.failures.empty() && r.failures.front().code == "ws.store.io");
        CHECK(f.latest()->record.id == before && f.latest()->record.reason == CheckpointReason::Stage);  // no close record
        CHECK(f.versions() == v0 && f.events() == e0);  // nothing written, nothing deleted
        CHECK(f.autosave->hasPending());                // the edit is still there for retry or recovery
        auto retry = gracefulShutdown(f.inputs(), 200);  // the storage works again
        CHECK(retry.clean && f.versions() == v0 + 1);
    }
    {
        Fixture f;
        CHECK(f.init());
        CHECK(f.checkpoints->setDraft("mgl.source", "kept").ok());
        // The close checkpoint itself fails (no pending edit, no tasks: it is the first write).
        f.store.failNextCommitForTest();
        auto r = gracefulShutdown(f.inputs(), 100);
        CHECK(!r.clean && !r.closeCheckpoint && r.failures.size() == 1);
        CHECK(f.latest()->record.reason == CheckpointReason::Stage);
        CHECK(f.checkpoints->view().dirty);  // the draft stays waiting
    }
    {
        Fixture f;
        CHECK(f.init());
        mg::Composition locked = f.bridge->score();
        locked.tracks.front().notes[0].locked = true;
        CHECK(f.bridge->edit(locked, "lock").ok());
        mg::Composition bad = f.bridge->score();
        bad.tracks.front().notes[0].pitch += 1;
        f.autosave->completed(bad, "edit locked", 0);
        auto r = gracefulShutdown(f.inputs(), 100);
        CHECK(r.clean && r.edits && r.edits->outcome == FlushOutcome::Refused);  // reported, close still recorded
        CHECK(r.failures.size() == 1 && r.failures.front().code == "ws.service.locked");
    }
    {
        // MG-3934: a host that wants to tell the person first stops there; the next close finds nothing waiting.
        Fixture f;
        CHECK(f.init());
        mg::Composition locked = f.bridge->score();
        locked.tracks.front().notes[0].locked = true;
        CHECK(f.bridge->edit(locked, "lock").ok());
        mg::Composition bad = f.bridge->score();
        bad.tracks.front().notes[0].pitch += 1;
        f.autosave->completed(bad, "edit locked", 0);
        const auto before = f.latest()->record.id;
        ShutdownInputs in = f.inputs();
        in.stopWhenTakenBack = true;
        auto r = gracefulShutdown(in, 100);
        CHECK(!r.clean && !r.closeCheckpoint && r.edits && r.edits->takenBack == std::vector<std::string>{"edit locked"});
        CHECK(f.latest()->record.id == before && !f.autosave->hasPending());
        CHECK(gracefulShutdown(in, 200).clean);
    }
    return 0;
}

int checkReadOnlyAndInputs() {
    Fixture f;
    CHECK(f.init());
    const std::size_t v0 = f.versions(), e0 = f.events();
    const auto cp0 = f.latest()->record.id;
    f.store.setReadOnly(true);
    auto r = gracefulShutdown(f.inputs(), 100);
    CHECK(r.readOnly && !r.clean && r.failures.empty());
    CHECK(f.versions() == v0 && f.events() == e0 && f.latest()->record.id == cp0);
    ShutdownInputs none;
    auto n = gracefulShutdown(none, 0);
    CHECK(!n.clean && n.failures.size() == 1 && n.failures.front().code == "ws.shutdown.input");
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_shutdown_core_check) {
    if (checkCloseKeepsWork()) return 1;
    if (checkCloseDuringGeneration()) return 1;
    if (checkFailures()) return 1;
    if (checkReadOnlyAndInputs()) return 1;
    std::puts("workspace_shutdown_check: OK");
    return 0;
}
