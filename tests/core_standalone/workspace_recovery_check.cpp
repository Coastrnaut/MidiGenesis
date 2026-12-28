// Qt-free startup recovery check (MG-346): links only mg_core and runs in every preset including core-only.
// In-memory workspace with the MG-342..MG-345 pieces. A "simulated stop" means the close sequence (MG-345) is not run:
// the objects are simply abandoned, as after a crash. Covers: dirty classification with reasons (no close record,
// running tasks), clean after a normal close, interrupted after a close that interrupted tasks, versions stored after
// the close -> dirty, no checkpoint -> clean with a note; the scan writes nothing; head, drafts, pending proposal and next
// task are reported; recover marks the dispatched attempt uncertain and the running tasks interrupted/uncertain while
// keeping score, drafts and proposals, lists the pending decision and sends nothing; read-only: scan works, recover
// refused.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/shutdown.h"
#include "midigenesis/workspace/startup_recovery.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::orch::SessionService;
using mg::orch::TaskActor;
using mg::orch::TaskState;

mg::Composition seed(int offset = 0) {
    mg::Composition c;
    c.title = "Recovery";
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

struct Counts {
    std::size_t versions = 0, events = 0;
    std::string checkpoint;
    bool operator==(const Counts&) const = default;
};

struct World {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    int sends = 0;  // stand-in provider: recovery must never call it
    bool open() {
        if (!svc) {
            auto s = WorkspaceService::create(store, "song");
            if (!s.ok()) return false;
            svc.emplace(std::move(s).take());
        }
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.reset();
        autosave.reset();
        checkpoints.reset();
        bridge.emplace(std::move(b).take());
        autosave.emplace(EditAutosave::create(*bridge, tracker).value());
        checkpoints.emplace(CheckpointScheduler::create(*svc, "main", &tracker, {}, 0).value());
        return checkpoints->stage(0).ok();  // MG-343 session-start marker
    }
    Counts counts() {
        Counts c;
        auto h = svc->history("main", kMaxHistoryLimit);
        if (h.ok()) c.versions = h->size();
        auto e = store.read().value()->events(1000000);
        if (e.ok()) c.events = e->size();
        auto cp = svc->latestCheckpoint("main");
        if (cp.ok() && cp.value()) c.checkpoint = cp.value()->record.id.str();
        return c;
    }
    ShutdownReport close(std::int64_t now) {
        ShutdownInputs in;
        in.service = &*svc;
        in.autosave = &*autosave;
        in.checkpoints = &*checkpoints;
        return gracefulShutdown(in, now);
    }
};

int checkCleanAndInterrupted() {
    {
        World w;  // a brand-new workspace without any checkpoint
        auto s = WorkspaceService::create(w.store, "song");
        CHECK(s.ok());
        auto scan = scanRecovery(s.value());
        CHECK(scan.ok() && scan->condition == SessionCondition::Clean && !scan->needsAttention());
        CHECK(!scan->reasons.empty());  // the "no close record" note
    }
    World w;
    CHECK(w.open());
    w.autosave->completed(seed(), "seed", 0);
    CHECK(w.close(100).clean);
    auto clean = scanRecovery(*w.svc);
    CHECK(clean.ok() && clean->condition == SessionCondition::Clean && !clean->needsAttention());
    CHECK(sessionConditionName(clean->condition) == "clean");
    CHECK(clean->actions.size() == 3 && clean->actions.front() == RecoveryAction::Recover);

    // Versions stored after the close (e.g. by another tool): dirty.
    CHECK(w.bridge->edit(seed(2), "cli edit").ok());
    auto after = scanRecovery(*w.svc);
    CHECK(after.ok() && after->condition == SessionCondition::Dirty);

    // A normal close that interrupted a running task: interrupted, next task named.
    World v;
    CHECK(v.open());
    SessionService sessions(v.store);
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
    CHECK(created.ok());
    const auto form = created->task("form@song")->record.id;
    CHECK(sessions.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    CHECK(v.close(100).clean);
    auto inter = scanRecovery(*v.svc);
    CHECK(inter.ok() && inter->condition == SessionCondition::Interrupted);
    CHECK(inter->interruptedTasks.size() == 1 && inter->activeTasks.empty());
    CHECK(inter->nextTask && inter->nextTask->id == form);  // the interrupted task comes first in queue order
    return 0;
}

int checkCrashAndRecover() {
    World w;
    CHECK(w.open());
    const mg::Composition stored = seed(5);
    w.autosave->completed(stored, "edit", 0);
    CHECK(w.autosave->flush().outcome == FlushOutcome::Committed);
    CHECK(w.checkpoints->setDraft("mgl.source", "MGL 1").ok());
    CHECK(w.checkpoints->tick(10000).ok());  // the timer checkpoint holds the draft
    SessionService sessions(w.store);
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
    CHECK(created.ok());
    const auto sid = created->record.id;
    const auto form = created->task("form@song")->record.id;
    const auto harmony = created->task("harmony@song")->record.id;
    CHECK(sessions.transition(form, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(form, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    CHECK(sessions.markDispatchIntent(form, 2).ok());
    CHECK(sessions.transition(harmony, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
    CHECK(sessions.transition(harmony, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    // Request journal: one result received (a pending proposal), one request sent without a result.
    RequestJournal journal(w.store);
    // The journal's own task lives in a finished session (the request journal projects its task status itself).
    TaskId journalTask;
    {
        auto head = w.svc->snapshot("main").value();
        IdGenerator& ids = processIdGenerator();
        auto tx = std::move(w.store.write()).take();
        const UtcTime t = utcNow();
        WorkspaceSessionRecord js{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}",
                                  SessionStatus::Completed, t, t};
        TaskRecord jt{ids.next<IdKind::Task>().value(), js.id, "melody", "", head.revision.id, "[]", "[]", "local", 1, 1,
                      TaskStatus::Queued, "", t, t};
        CHECK(tx->insertSession(js).ok());
        CHECK(tx->insertTask(jt).ok());
        CHECK(tx->commit().ok());
        journalTask = jt.id;
    }
    IntentInput in;
    in.task = journalTask;
    in.reserveMicros = 1000;
    in.requestDigest = std::string(64, 'a');
    auto received = journal.recordIntent(in);
    CHECK(received.ok());
    CHECK(journal.dispatch(received->attempt, [&](DispatchPermit) { ++w.sends; return mg::okStatus(); }).ok());
    ReceiptInput rin;
    rin.attempt = received->attempt;
    rin.proposed = envelopeFromScore(seed(9)).value();
    auto receipt = journal.recordReceipt(rin);
    CHECK(receipt.ok());
    in.requestDigest = std::string(64, 'b');
    auto lost = journal.recordIntent(in);
    CHECK(lost.ok());
    CHECK(journal.dispatch(lost->attempt, [&](DispatchPermit) { ++w.sends; return mg::okStatus(); }).ok());
    const int sendsBefore = w.sends;
    // ---- simulated stop: no close sequence ----
    w.autosave.reset();
    w.checkpoints.reset();
    w.bridge.reset();

    const Counts before = w.counts();
    auto scan = scanRecovery(*w.svc);
    if (!scan.ok()) std::fprintf(stderr, "scan: %s %s\n", scan.error().code.c_str(), scan.error().message.c_str());
    CHECK(scan.ok());
    CHECK(w.counts() == before);  // the scan writes nothing
    CHECK(scan->condition == SessionCondition::Dirty && scan->needsAttention());
    CHECK(scan->reasons.size() >= 2);  // no normal close; tasks left running
    for (const auto& r : scan->reasons) CHECK(r.find(":\\") == std::string::npos && r.find("/Users/") == std::string::npos);
    CHECK(canonical(scan->head.envelope.score) == canonical(stored));
    CHECK(scan->checkpoint && scan->checkpoint->draft && scan->checkpoint->draft->find("MGL 1") != std::string::npos);
    CHECK(scan->activeTasks.size() == 2);
    CHECK(scan->pendingProposals.size() == 1 && scan->pendingProposals.front().id == receipt->proposal);
    CHECK(scan->nextTask && scan->nextTask->id == form);

    // The person's Recover.
    auto rec = recoverSession(*w.svc, journal);
    CHECK(rec.ok());
    CHECK(w.sends == sendsBefore);  // nothing sent by recovery
    auto loaded = sessions.load(sid);
    CHECK(loaded.ok());
    CHECK(loaded->task("form@song")->state == TaskState::Uncertain);
    CHECK(loaded->task("harmony@song")->state == TaskState::Interrupted);
    CHECK(rec->activeTasks.empty() && rec->interruptedTasks.size() == 2);
    CHECK(canonical(rec->head.envelope.score) == canonical(stored));          // same score
    CHECK(rec->pendingProposals.size() == 1);                                  // same proposal
    CHECK(rec->checkpoint && rec->checkpoint->record.id.str() == before.checkpoint);  // same drafts
    CHECK(rec->nextTask && rec->nextTask->id == form);                         // same next task
    bool listed = false;
    for (const auto& d : rec->pendingDecisions)
        if (d.attempt.id == lost->attempt) listed = true;
    CHECK(listed);  // the lost request waits for the person's explicit decision (MG-341)
    auto proposal = journal.proposal(receipt->proposal);
    CHECK(proposal.ok() && canonical(proposal->proposed.score) == canonical(seed(9)));
    CHECK(w.counts().versions == before.versions);  // recovery adds no versions

    // Read-only opener: scan works, recover refused, nothing written.
    w.store.setReadOnly(true);
    const Counts ro = w.counts();
    CHECK(scanRecovery(*w.svc).ok());
    auto refused = recoverSession(*w.svc, journal);
    CHECK(!refused.ok() && refused.error().code == "ws.service.read_only");
    CHECK(w.counts() == ro);
    CHECK(recoveryActionName(RecoveryAction::OpenReadOnly) == "open_read_only");
    return 0;
}

// MG-558 regression: a workspace written without studio checkpoints (CLI, MCP or agent writer) whose process died with
// a request in flight. Under the project lock nobody else can hold that request, so the scan must report the workspace
// dirty (the in-flight request is not a pending decision yet) and Recover must make it an uncertain request the person
// decides about; nothing is sent.
int checkInFlightWithoutCheckpoint() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    CHECK(svc.ok());
    auto head = svc->snapshot("main");
    CHECK(head.ok());
    IdGenerator& ids = processIdGenerator();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "melody", "bars 1-4", head->revision.id, "[]", "[]", "pp_0011223344556677", 9, 1,
                    TaskStatus::Running, "", t, t};
    {
        auto tx = store.write();
        CHECK(tx.ok());
        CHECK(tx.value()->insertSession(s).ok() && tx.value()->insertTask(task).ok() && tx.value()->commit().ok());
    }
    RequestJournal journal(store);
    IntentInput in;
    in.task = task.id;
    in.reserveMicros = 1000;
    in.requestDigest = std::string(64, 'e');
    auto intent = journal.recordIntent(in);
    CHECK(intent.ok());
    CHECK(journal.beginDispatch(intent->attempt).ok());  // the process dies here, before any answer
    const std::size_t eventsBefore = store.read().value()->events(100000).value().size();
    auto scan = scanRecovery(svc.value());
    CHECK(scan.ok());
    CHECK(scan->condition == SessionCondition::Dirty && scan->needsAttention());
    bool named = false;
    for (const auto& r : scan->reasons) named = named || r.find("in flight") != std::string::npos;
    CHECK(named);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);  // the scan writes nothing
    auto rec = recoverSession(svc.value(), journal);
    CHECK(rec.ok());
    CHECK(rec->pendingDecisions.size() == 1 && rec->pendingDecisions.front().outcome == Outcome::Unknown);
    auto again = scanRecovery(svc.value());
    CHECK(again.ok());
    for (const auto& r : again->reasons) CHECK(r.find("in flight") == std::string::npos);  // recovered: no longer in flight
    // MG-560 regression (finding F2): a plain request session (policy without the mg.session/1 schema; the MG-339..341
    // journal-only sessions) is not an orchestration session and must not be reported as unreadable.
    for (const auto& r : again->reasons) CHECK(r.find("could not be read") == std::string::npos);
    // A session that claims the orchestration schema but cannot be loaded is still reported (nothing hidden).
    {
        WorkspaceSessionRecord broken{ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt,
                                      "{\"schema\":\"mg.session/1\"}", SessionStatus::Active, t, t};
        auto tx = store.write();
        CHECK(tx.ok());
        CHECK(tx.value()->insertSession(broken).ok() && tx.value()->commit().ok());
    }
    auto withBroken = scanRecovery(svc.value());
    CHECK(withBroken.ok());
    bool reported = false;
    for (const auto& r : withBroken->reasons) reported = reported || r.find("could not be read") != std::string::npos;
    CHECK(reported);
    return 0;
}

// MG-551 follow-up (1M-note open): the open reads the head once and the recovery scan reuses it. The scan given the
// head the open already read and verified must not read the head again (proved by damaging the stored score after the
// read: the scan still answers with the known head, while a scan without it reports the damage), must give the same
// classification as a scan that reads, and must read the head again when the branch moved since (never a stale head).
int checkSharedHead() {
    World w;
    CHECK(w.open());
    w.autosave->completed(seed(3), "edit", 0);  // stored, no close: dirty
    const Snapshot known = w.bridge->head();
    auto plain = scanRecovery(*w.svc);
    CHECK(plain.ok());
    auto shared = scanRecovery(*w.svc, "main", &known);
    CHECK(shared.ok());
    CHECK(shared->condition == plain->condition && shared->reasons == plain->reasons);
    CHECK(shared->head.token == plain->head.token && canonical(shared->head.envelope.score) == canonical(plain->head.envelope.score));
    // Damage the stored score of the head: only a scan that reads the head again can notice it.
    auto enc = encodeEnvelope(known.envelope);
    CHECK(enc.ok());
    CHECK(w.store.corruptBlobForTest(enc->score.hash, "{\"damaged\":true}"));
    CHECK(!scanRecovery(*w.svc).ok());                  // reads the head: the damage is reported
    auto reused = scanRecovery(*w.svc, "main", &known);  // reuses the verified head: no second read
    CHECK(reused.ok() && reused->head.token == known.token && reused->condition == SessionCondition::Dirty);
    // The branch moved after the known head was read: the scan reads the new head (never reports a stale one).
    World v;
    CHECK(v.open());
    v.autosave->completed(seed(4), "edit", 0);
    const Snapshot old = v.bridge->head();
    CHECK(v.bridge->edit(seed(6), "another edit").ok());
    auto moved = scanRecovery(*v.svc, "main", &old);
    CHECK(moved.ok() && moved->head.token == v.bridge->head().token && !(moved->head.token == old.token));
    CHECK(canonical(moved->head.envelope.score) == canonical(v.bridge->score()));
    // recoverSession reuses the known head too (its marks never move the head).
    RequestJournal journal(v.store);
    const Snapshot now = v.bridge->head();
    auto rec = recoverSession(*v.svc, journal, "main", &now);
    CHECK(rec.ok() && rec->head.token == now.token);
    return 0;
}

// MG-4603 T014 (FR-004): a task left Running in a session that is neither Active nor Paused is moved on reopen to
// Interrupted: never left Running for ever and never started by itself, and nothing is sent. The service never writes this
// state by itself (an Interrupted session takes no task start, Completed needs every task finished, Cancelled cancels them),
// so the stored session status is set directly, as a store written by another program or version may hold it. An
// Interrupted session keeps its status, so the person's Resume (one action, MG-370) puts the task back in the queue.
// Planted fault: planted-4603-no-reopen-step.patch (the reopen step skips sessions that are not Active or Paused).
int checkRunningTaskInOtherSessions() {
    for (const SessionStatus status : {SessionStatus::Interrupted, SessionStatus::Completed, SessionStatus::Cancelled}) {
        World w;
        CHECK(w.open());
        SessionService sessions(w.store);
        mg::orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
        CHECK(created.ok());
        const auto sid = created->record.id;
        const auto harmony = created->task("harmony@song")->record.id;
        // An offline run: Running with no dispatch mark; the program is killed while it runs.
        CHECK(sessions.transition(harmony, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
        CHECK(sessions.transition(harmony, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
        {
            auto tx = std::move(w.store.write()).take();
            auto rec = tx->session(sid);
            CHECK(rec.ok() && rec.value());
            WorkspaceSessionRecord changed = *rec.value();
            changed.status = status;
            CHECK(tx->updateSession(changed).ok() && tx->commit().ok());
        }
        const int sendsBefore = w.sends;
        RequestJournal journal(w.store);
        auto rec = recoverSession(*w.svc, journal);
        CHECK(rec.ok());
        auto loaded = sessions.load(sid);
        CHECK(loaded.ok());
        CHECK(loaded->task("harmony@song")->state == TaskState::Interrupted);
        CHECK(loaded->record.status == status);  // the reopen step changes no session status here
        CHECK(w.sends == sendsBefore);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_recovery_core_check) {
    if (checkCleanAndInterrupted()) return 1;
    if (checkCrashAndRecover()) return 1;
    if (checkInFlightWithoutCheckpoint()) return 1;
    if (checkSharedHead()) return 1;
    if (checkRunningTaskInOtherSessions()) return 1;
    std::puts("workspace_recovery_check: OK");
    return 0;
}
