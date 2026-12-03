// Qt-free integration check: the MG-340/341 request journal drives orchestration task status only through the MG-357
// lifecycle of an MG-359 session. Links only mg_core and runs in every preset including core-only.
// Covers, on tasks of an ACTIVE SessionService session: intent -> dispatch (records task.dispatch_intent; a ready task
// is started by the system) -> receipt (running -> waiting_approval by the system) leaves the session loadable with the
// replayed status equal to tasks.status; a failed response (running -> failed); dispatch refused for a queued task and in
// a paused session (nothing sent); graceful shutdown (MG-345) with a request in flight is clean and marks the task
// uncertain, then the startup scan (MG-346) reads every session; a crash (no close) followed by recoverSession marks the
// task uncertain through mark_uncertain, the person's retry and abandon move it through retry_uncertain and cancel, and
// the session loads after every step. Tasks outside orchestration sessions keep the MG-339..341 projection.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/shutdown.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::orch::SessionService;
using mg::orch::SessionView;
using mg::orch::TaskActor;
using mg::orch::TaskState;

mg::Composition seed(int offset = 0) {
    mg::Composition c;
    c.title = "Journal lifecycle";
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

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    std::optional<CheckpointScheduler> checkpoints;
    std::optional<SessionService> sessions;
    std::optional<RequestJournal> journal;
    SessionId sid;
    TaskId form, harmony, melody;
    int sends = 0;
    bool init() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok() || !b->edit(seed(), "seed").ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker);
        auto c = CheckpointScheduler::create(*svc, "main", &tracker, {}, 0);
        if (!a.ok() || !c.ok()) return false;
        autosave.emplace(std::move(a).take());
        checkpoints.emplace(std::move(c).take());
        if (!checkpoints->stage(0).ok()) return false;
        sessions.emplace(store);
        journal.emplace(store);
        mg::orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto plan = mg::orch::planSongDag({{"a", 1, 8}});
        if (!plan.ok()) return false;
        auto created = sessions->create(cfg, plan.value(), TaskActor::user());
        if (!created.ok()) return false;
        sid = created->record.id;
        const auto* f = created->task("form@song");
        const auto* h = created->task("harmony@song");
        const auto* m = created->task("motif@song");
        if (!f || !h || !m) return false;
        form = f->record.id;
        harmony = h->record.id;
        melody = m->record.id;
        return true;
    }
    // queued -> ready -> running by the system (the scheduler's moves).
    bool start(const TaskId& t, bool run = true) {
        auto view = sessions->load(sid);
        if (!view.ok()) return false;
        const auto* tv = view->task(t);
        if (!sessions->transition(t, TaskState::Queued, tv->transitionCount(), TaskState::Ready, TaskActor::systemActor(), "").ok()) return false;
        return !run || sessions->transition(t, TaskState::Ready, tv->transitionCount() + 1, TaskState::Running, TaskActor::systemActor(), "").ok();
    }
    mg::Result<Intent> intent(const TaskId& t, char digest) {
        IntentInput in;
        in.task = t;
        in.reserveMicros = 1000;
        in.requestDigest = std::string(64, digest);
        return journal->recordIntent(in);
    }
    mg::Status send(const AttemptId& a) {
        return journal->dispatch(a, [&](DispatchPermit p) {
            if (!p.consume().ok()) return mg::Status::fail("test.permit", "spent");
            ++sends;
            return mg::okStatus();
        });
    }
    // The session loads (replay == tasks.status for every task) and `t` has state `s`.
    bool loadsWith(const TaskId& t, TaskState s) {
        auto view = sessions->load(sid);
        if (!view.ok()) {
            std::fprintf(stderr, "load: %s %s\n", view.error().code.c_str(), view.error().message.c_str());
            return false;
        }
        const auto* tv = view->task(t);
        return tv && tv->state == s;
    }
    std::string lastActor(const TaskId& t) {
        auto view = sessions->load(sid);
        if (!view.ok()) return {};
        const auto* tv = view->task(t);
        return tv && !tv->history.empty() ? tv->history.back().actor : std::string();
    }
    std::size_t eventsOfKind(const std::string& kind) {
        auto r = store.read();
        auto e = r.value()->events(1000000);
        std::size_t n = 0;
        if (e.ok())
            for (const auto& ev : e.value())
                if (ev.kind == kind) ++n;
        return n;
    }
};

int checkReceiptAndFailure() {
    Fixture f;
    CHECK(f.init());
    // Intent -> dispatch -> receipt on a running task.
    CHECK(f.start(f.form));
    auto in = f.intent(f.form, 'a');
    CHECK(in.ok());
    CHECK(f.loadsWith(f.form, TaskState::Running));  // an intent moves nothing
    CHECK(f.send(in->attempt).ok() && f.sends == 1);
    CHECK(f.loadsWith(f.form, TaskState::Running));
    CHECK(f.sessions->load(f.sid)->task(f.form)->dispatchIntent);  // the restart rule will see the possible send
    ReceiptInput rin;
    rin.attempt = in->attempt;
    rin.proposed = envelopeFromScore(seed(7)).value();
    auto receipt = f.journal->recordReceipt(rin);
    CHECK(receipt.ok());
    CHECK(f.loadsWith(f.form, TaskState::WaitingApproval));
    CHECK(f.lastActor(f.form) == "system");
    CHECK(f.store.read().value()->task(f.form).value()->status == TaskStatus::WaitingReview);

    // A ready task is started by the system at dispatch; a failed response moves it to failed.
    CHECK(f.start(f.harmony, false));
    auto in2 = f.intent(f.harmony, 'b');
    CHECK(in2.ok());
    CHECK(f.send(in2->attempt).ok() && f.sends == 2);
    CHECK(f.loadsWith(f.harmony, TaskState::Running));
    CHECK(f.journal->recordFailure(in2->attempt, "schema.invalid", {}).ok());
    CHECK(f.loadsWith(f.harmony, TaskState::Failed));
    // The person's retry of a failed request is not a journal decision (failed is final for the journal): no move.

    // Dispatch is refused for a queued task: nothing is sent and the attempt stays a never-sent intent.
    auto in3 = f.intent(f.melody, 'c');
    CHECK(in3.ok());
    auto refused = f.send(in3->attempt);
    CHECK(!refused.ok() && refused.error().code == "ws.journal.task_state" && f.sends == 2);
    CHECK(f.store.read().value()->attempt(in3->attempt).value()->state == DispatchState::Intent);
    CHECK(f.loadsWith(f.melody, TaskState::Queued));

    // Paused session: nothing is sent even for a running task.
    CHECK(f.start(f.melody));
    CHECK(f.sessions->pause(f.sid, TaskActor::user()).ok());
    auto paused = f.send(in3->attempt);
    CHECK(!paused.ok() && paused.error().code == "ws.journal.task_state" && f.sends == 2);
    CHECK(f.sessions->resume(f.sid, TaskActor::user()).ok());
    CHECK(f.loadsWith(f.melody, TaskState::Running));
    // The person abandons the never-sent request: running -> cancelled by the user.
    auto ab = f.journal->resolve(in3->attempt, Resolution::Abandon, Actor::user());
    CHECK(ab.ok());
    CHECK(f.loadsWith(f.melody, TaskState::Cancelled) && f.lastActor(f.melody) == "user");
    return 0;
}

int checkGracefulCloseWithRequestInFlight() {
    Fixture f;
    CHECK(f.init());
    CHECK(f.start(f.form));
    auto in = f.intent(f.form, 'a');
    CHECK(in.ok() && f.send(in->attempt).ok());
    ShutdownInputs si;
    si.service = &*f.svc;
    si.autosave = &*f.autosave;
    si.checkpoints = &*f.checkpoints;
    auto r = gracefulShutdown(si, 1000);
    CHECK(r.clean && r.failures.empty());
    CHECK(r.moved.size() == 1 && r.moved.front().first == f.form && r.moved.front().second == TaskState::Uncertain);
    CHECK(f.loadsWith(f.form, TaskState::Uncertain));
    const int before = f.sends;
    auto scan = scanRecovery(*f.svc);
    CHECK(scan.ok());
    for (const auto& reason : scan->reasons) CHECK(reason.find("could not be read") == std::string::npos);
    CHECK(scan->condition == SessionCondition::Interrupted);  // closed normally; one task waits for the person
    CHECK(scan->interruptedTasks.size() == 1 && scan->interruptedTasks.front().id == f.form);
    // Recover on the next start: the attempt becomes uncertain; the task already is (no second move).
    const std::size_t transitions = f.eventsOfKind("task.transition");
    auto rec = recoverSession(*f.svc, *f.journal);
    CHECK(rec.ok());
    for (const auto& reason : rec->reasons) CHECK(reason.find("could not be read") == std::string::npos);
    CHECK(f.eventsOfKind("task.transition") == transitions);
    CHECK(f.loadsWith(f.form, TaskState::Uncertain));
    CHECK(rec->pendingDecisions.size() == 1 && rec->pendingDecisions.front().attempt.id == in->attempt);
    CHECK(f.sends == before);  // nothing sent by close or recovery
    return 0;
}

int checkCrashRecoveryUncertain() {
    Fixture f;
    CHECK(f.init());
    CHECK(f.start(f.form));
    CHECK(f.start(f.harmony));
    auto a = f.intent(f.form, 'a');
    auto b = f.intent(f.harmony, 'b');
    CHECK(a.ok() && b.ok() && f.send(a->attempt).ok() && f.send(b->attempt).ok());
    // ---- simulated crash: no close sequence ----
    f.autosave.reset();
    f.checkpoints.reset();
    f.bridge.reset();
    auto scan = scanRecovery(*f.svc);
    CHECK(scan.ok() && scan->condition == SessionCondition::Dirty && scan->activeTasks.size() == 2);
    for (const auto& reason : scan->reasons) CHECK(reason.find("could not be read") == std::string::npos);
    const int before = f.sends;
    auto rec = recoverSession(*f.svc, *f.journal);
    CHECK(rec.ok());
    for (const auto& reason : rec->reasons) CHECK(reason.find("could not be read") == std::string::npos);
    CHECK(f.loadsWith(f.form, TaskState::Uncertain) && f.loadsWith(f.harmony, TaskState::Uncertain));
    CHECK(f.lastActor(f.form) == "system");
    CHECK(rec->activeTasks.empty() && rec->interruptedTasks.size() == 2 && rec->pendingDecisions.size() == 2);
    CHECK(f.journal->recover().ok() && f.loadsWith(f.form, TaskState::Uncertain));  // idempotent
    CHECK(f.sends == before);

    // The person's decisions: retry (uncertain -> queued, retry_uncertain) and abandon (uncertain -> cancelled).
    ResolveOptions ack;
    ack.acknowledgePossibleDuplicateCharge = true;
    auto retry = f.journal->resolve(a->attempt, Resolution::Retry, Actor::user(), ack);
    CHECK(retry.ok() && retry->retryAttempt);
    CHECK(f.loadsWith(f.form, TaskState::Queued) && f.lastActor(f.form) == "user");
    auto abandon = f.journal->resolve(b->attempt, Resolution::Abandon, Actor::user());
    CHECK(abandon.ok());
    CHECK(f.loadsWith(f.harmony, TaskState::Cancelled));
    // The retry intent is sent only after the scheduler starts the task again (resume the session first).
    CHECK(f.sessions->resume(f.sid, TaskActor::user()).ok() || f.sessions->load(f.sid)->record.status == SessionStatus::Active);
    CHECK(!f.send(*retry->retryAttempt).ok() && f.sends == before);
    CHECK(f.start(f.form));
    CHECK(f.send(*retry->retryAttempt).ok() && f.sends == before + 1);
    CHECK(f.loadsWith(f.form, TaskState::Running));
    return 0;
}

int checkLateReceiptHasNoLegalMove() {
    // A response that arrives after the person cancelled the running task: cancelled -> waiting_approval is not a legal
    // move, so the candidate is stored, the task is untouched and the journal event records the fact.
    Fixture f;
    CHECK(f.init());
    CHECK(f.start(f.form));
    auto a = f.intent(f.form, 'a');
    CHECK(a.ok() && f.send(a->attempt).ok());
    auto view = f.sessions->load(f.sid);
    CHECK(view.ok());
    const auto* tv = view->task(f.form);
    // The person cancels the running task while its request is still in flight.
    CHECK(f.sessions->transition(f.form, TaskState::Running, tv->transitionCount(), TaskState::Cancelled, TaskActor::user(), "stop").ok());
    ReceiptInput rin;
    rin.attempt = a->attempt;
    rin.proposed = envelopeFromScore(seed(3)).value();
    auto receipt = f.journal->recordReceipt(rin);
    CHECK(receipt.ok());  // the musical result is kept
    CHECK(f.loadsWith(f.form, TaskState::Cancelled));
    auto r = f.store.read();
    auto evs = r.value()->eventsFor(receipt->candidate.str());
    CHECK(evs.ok() && !evs->empty() && evs->back().payload.find("\"task_lifecycle\":\"no_legal_move\"") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_journal_lifecycle_core_check) {
    if (checkReceiptAndFailure()) return 1;
    if (checkGracefulCloseWithRequestInFlight()) return 1;
    if (checkCrashRecoveryUncertain()) return 1;
    if (checkLateReceiptHasNoLegalMove()) return 1;
    std::puts("workspace_journal_lifecycle_check: OK");
    return 0;
}
