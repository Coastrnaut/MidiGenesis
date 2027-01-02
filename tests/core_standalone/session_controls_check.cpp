// Qt-free MG-459 session controls check: links only mg_core, runs in every preset including core-only. Over the MG-367
// session fixture (memory store): truthful state (actual task counts by state, availability with reasons), start only
// after plan approval (and milestones in collaborative mode; autonomous start records the MG-369 start with the current
// MG-458 policy limits), pause/resume (MG-370), cancel (MG-371), save & close (pause, checkpoint, record of open
// work), reopen after closing and after a crash (restart rule only: running tasks interrupted or uncertain, nothing
// dispatched, request journal unchanged), explicit resume required before any task may start, person-only controls and
// read-only refusals. Scripted fixtures only: no provider exists in this test.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/session_gate.h"
#include "session_mode_fixture.h"
#include "raw_checkpoint.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define SC_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<RequestJournal> journal;
    std::optional<SessionControls> controls;
    SessionId sid;
    std::string error;
    World(SessionMode mode, const std::string& branch) {
        song.emplace(WorkspaceService::create(store, "controls", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed";
        if (branch != "main" && !song->createBranch(branch, BranchKind::Draft, "main", Actor::user()).ok()) error = "branch";
        sessions.emplace(store, ids, mgtest::StepClock{});
        journal.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, mode, branch);
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
        controls.emplace(*song, *sessions, *journal, ids, mgtest::StepClock{});
    }
    Status approvePlan() {
        Result<ModeDecision> d = Error{"test.none", ""};
        if (sessions->load(sid).value().record.mode == SessionMode::Collaborative)
            d = CollaborativeMode(*song, *sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok");
        else
            d = GuidedMode(*song, *sessions, ids, mgtest::StepClock{}).decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok");
        if (!d.ok()) return d.error();
        return okStatus();
    }
    Status startTask(const std::string& key) {
        if (auto s = mgtest::moveTask(*sessions, sid, key, TaskState::Ready, TaskActor::systemActor()); !s.ok()) return s;
        return mgtest::moveTask(*sessions, sid, key, TaskState::Running, TaskActor::systemActor());
    }
};

// SC-003: every unavailable control carries a reason.
bool reasonsComplete(const SessionControlState& s) {
    if (s.controls.size() != kSessionControlCount) return false;
    for (const auto& c : s.controls)
        if (c.available == !c.reason.empty()) return false;
    return true;
}

std::string reasonsAndDefaultAutonomous() {
    World w(SessionMode::Guided, "main");
    SC_CHECK(w.error.empty());
    auto check = [&]() { return reasonsComplete(w.controls->state(w.sid).value()); };
    SC_CHECK(check());
    SC_CHECK(w.approvePlan().ok());
    SC_CHECK(check());
    SC_CHECK(w.controls->start(w.sid, TaskActor::user()).ok());
    SC_CHECK(check());
    SC_CHECK(w.startTask("form@song").ok());
    SC_CHECK(w.controls->pause(w.sid, TaskActor::user()).ok());
    SC_CHECK(check());
    SC_CHECK(w.controls->reopen(w.sid).ok());
    SC_CHECK(check());
    SC_CHECK(w.controls->resume(w.sid, TaskActor::user(), true).ok());
    SC_CHECK(check());
    w.store.setReadOnly(true);
    SC_CHECK(check());
    w.store.setReadOnly(false);
    SC_CHECK(w.controls->cancel(w.sid, TaskActor::user()).ok());
    SC_CHECK(check());

    // Autonomous start without a stored policy: version 0 limits (no provider request) are recorded.
    World a(SessionMode::Autonomous, "draft-1");
    SC_CHECK(a.error.empty());
    SC_CHECK(a.controls->start(a.sid, TaskActor::user()).ok());
    AutonomousMode am(*a.song, *a.sessions, *a.journal, a.ids, mgtest::StepClock{});
    auto st = am.status(a.sid);
    SC_CHECK(st.ok() && st->start.has_value() && st->start->limits.maxRequests == 0);
    bool versionZero = false;
    for (const auto& e : a.store.read().take()->eventsFor(a.sid.str()).value())
        if (e.kind == kRunStartedEvent && e.payload.find("\"policyVersion\":0") != std::string::npos) versionZero = true;
    SC_CHECK(versionZero);
    return {};
}

std::string guidedLifecycle() {
    World w(SessionMode::Guided, "main");
    SC_CHECK(w.error.empty());
    auto s0 = w.controls->state(w.sid);
    SC_CHECK(s0.ok());
    SC_CHECK(s0->count(TaskState::Queued) == mgtest::modePlan().tasks().size());
    SC_CHECK(taskCountsText(s0.value()).find("queued") != std::string::npos);
    SC_CHECK(taskCountsText(s0.value()).find('%') == std::string::npos);
    SC_CHECK(!s0->control(SessionControl::Start).available && s0->control(SessionControl::Start).reason == "approve the plan first");
    SC_CHECK(!s0->control(SessionControl::Pause).available && !s0->control(SessionControl::Resume).available);
    auto early = w.controls->start(w.sid, TaskActor::user());
    SC_CHECK(!early.ok() && early.error().code == "orch.controls.unavailable");
    const TaskId form = mgtest::taskId(*w.sessions, w.sid, "form@song");
    auto notStarted = w.controls->admitTask(form);
    SC_CHECK(!notStarted.ok() && notStarted.error().code == "orch.controls.not_started");

    SC_CHECK(w.approvePlan().ok());
    auto agent = w.controls->start(w.sid, TaskActor::agent("lead_composer"));
    SC_CHECK(!agent.ok() && agent.error().code == "orch.controls.not_permitted");
    auto started = w.controls->start(w.sid, TaskActor::user());
    SC_CHECK(started.ok() && started->started);
    SC_CHECK(!started->control(SessionControl::Start).available && started->control(SessionControl::Pause).available);
    SC_CHECK(w.controls->admitTask(form).ok());
    SC_CHECK(sessionStatusText(started.value()) .find("Running.") == 0);

    // A running task, then pause: pausing until it finishes its step.
    SC_CHECK(w.startTask("form@song").ok());
    auto paused = w.controls->pause(w.sid, TaskActor::user());
    SC_CHECK(paused.ok() && paused->phase == PausePhase::Pausing && paused->count(TaskState::Running) == 1);
    SC_CHECK(!w.controls->admitTask(mgtest::taskId(*w.sessions, w.sid, "harmony@song")).ok());
    SC_CHECK(paused->control(SessionControl::Resume).available);
    auto resumed = w.controls->resume(w.sid, TaskActor::user(), true);
    SC_CHECK(resumed.ok() && resumed->started && resumed->phase == PausePhase::Running);

    // Cancel: closed; every control but save & close unavailable with a reason.
    auto cancelled = w.controls->cancel(w.sid, TaskActor::user());
    SC_CHECK(cancelled.ok() && cancelled->status == SessionStatus::Cancelled);
    SC_CHECK(!cancelled->control(SessionControl::Start).available && !cancelled->control(SessionControl::Cancel).available);
    auto adm = w.controls->admitTask(form);
    SC_CHECK(!adm.ok() && adm.error().code == "orch.cancel.cancelled");
    return {};
}

std::string closeAndReopen() {
    World w(SessionMode::Guided, "main");
    SC_CHECK(w.error.empty());
    SC_CHECK(w.approvePlan().ok());
    SC_CHECK(w.controls->start(w.sid, TaskActor::user()).ok());
    SC_CHECK(w.startTask("form@song").ok());
    const TaskId form = mgtest::taskId(*w.sessions, w.sid, "form@song");
    SC_CHECK(w.sessions->markDispatchIntent(form, w.sessions->load(w.sid).value().task(form)->transitionCount()).ok());
    const auto census = requestCensus(w.store).value();
    SC_CHECK(mgtest::storeRawDraft(*w.song, "main", "typed text sk-ant-fake0123456789").ok());  // MG-5023: of an earlier version
    auto closed = w.controls->saveAndClose(w.sid, TaskActor::user());
    SC_CHECK(closed.ok() && closed->checkpoint.has_value());
    SC_CHECK(closed->running.size() == 1 && closed->running[0] == "form@song");
    // MG-4405: the program still runs, so this is no normal close, and the typed text stays in the newest checkpoint.
    const auto last = w.song->latestCheckpoint("main").value();
    SC_CHECK(last && last->record.reason == CheckpointReason::Stage && last->draft == std::string("typed text [secret]"));

    // Reopen in new service objects: restart rule only; nothing dispatched; resume required.
    auto song2 = WorkspaceService::open(w.store, w.ids).take();
    SessionService sessions2(w.store, w.ids, mgtest::StepClock{});
    RequestJournal journal2(w.store, w.ids, mgtest::StepClock{});
    SessionControls controls2(song2, sessions2, journal2, w.ids, mgtest::StepClock{});
    auto re = controls2.reopen(w.sid);
    SC_CHECK(re.ok());
    SC_CHECK(re->recovery.moved.size() == 1 && re->recovery.moved[0].second == TaskState::Uncertain);  // a request may have been sent
    SC_CHECK(requestCensus(w.store).value() == census);
    SC_CHECK(!re->state.started && re->state.control(SessionControl::Resume).available && !re->state.control(SessionControl::Start).available);
    auto adm = controls2.admitTask(mgtest::taskId(sessions2, w.sid, "harmony@song"));
    SC_CHECK(!adm.ok());
    // Reopening twice is harmless and still sends nothing.
    SC_CHECK(controls2.reopen(w.sid).ok());
    SC_CHECK(requestCensus(w.store).value() == census);
    auto res = controls2.resume(w.sid, TaskActor::user(), true);
    SC_CHECK(res.ok() && res->started && res->status == SessionStatus::Active);
    // The uncertain task is left for the person's decision; it was not re-sent.
    SC_CHECK(sessions2.load(w.sid).value().task(form)->state == TaskState::Uncertain);
    SC_CHECK(controls2.admitTask(mgtest::taskId(sessions2, w.sid, "harmony@song")).ok());
    SC_CHECK(requestCensus(w.store).value() == census);
    return {};
}

std::string crashReopen() {
    World w(SessionMode::Guided, "main");
    SC_CHECK(w.error.empty());
    SC_CHECK(w.approvePlan().ok());
    SC_CHECK(w.controls->start(w.sid, TaskActor::user()).ok());
    SC_CHECK(w.startTask("form@song").ok());
    // No save & close: the process "dies" with an active, started session and a running task (no dispatch intent).
    SessionService sessions2(w.store, w.ids, mgtest::StepClock{});
    RequestJournal journal2(w.store, w.ids, mgtest::StepClock{});
    auto song2 = WorkspaceService::open(w.store, w.ids).take();
    SessionControls controls2(song2, sessions2, journal2, w.ids, mgtest::StepClock{});
    auto re = controls2.reopen(w.sid);
    SC_CHECK(re.ok() && re->recovery.sessionInterrupted && re->recovery.moved[0].second == TaskState::Interrupted);
    SC_CHECK(re->state.status == SessionStatus::Interrupted && re->state.control(SessionControl::Resume).available);
    SC_CHECK(sessionStatusText(re->state).find("nothing runs until you resume") != std::string::npos);
    auto res = controls2.resume(w.sid, TaskActor::user(), true);
    SC_CHECK(res.ok() && res->count(TaskState::Queued) == mgtest::modePlan().tasks().size());  // interrupted task queued again

    // A started session with no running task reopened after a crash still needs the person's resume.
    World w2(SessionMode::Guided, "main");
    SC_CHECK(w2.approvePlan().ok());
    SC_CHECK(w2.controls->start(w2.sid, TaskActor::user()).ok());
    SessionControls again(*w2.song, *w2.sessions, *w2.journal, w2.ids, mgtest::StepClock{});
    auto re2 = again.reopen(w2.sid);
    SC_CHECK(re2.ok() && re2->recovery.moved.empty() && re2->state.status == SessionStatus::Active);
    SC_CHECK(!re2->state.started && re2->state.control(SessionControl::Resume).available);
    SC_CHECK(!again.admitTask(mgtest::taskId(*w2.sessions, w2.sid, "form@song")).ok());
    SC_CHECK(again.resume(w2.sid, TaskActor::user(), true).ok());
    SC_CHECK(again.admitTask(mgtest::taskId(*w2.sessions, w2.sid, "form@song")).ok());

    // Read-only project: state shown, controls refused.
    w2.store.setReadOnly(true);
    auto ro = again.state(w2.sid);
    SC_CHECK(ro.ok() && !ro->control(SessionControl::Pause).available && ro->control(SessionControl::Pause).reason.find("read-only") != std::string::npos);
    auto rp = again.pause(w2.sid, TaskActor::user());
    SC_CHECK(!rp.ok() && rp.error().code == "ws.service.read_only");
    return {};
}

std::string collaborativeAndAutonomousStart() {
    World c(SessionMode::Collaborative, "draft-1");
    SC_CHECK(c.error.empty());
    SC_CHECK(c.approvePlan().ok());
    auto s = c.controls->state(c.sid);
    SC_CHECK(s.ok() && s->control(SessionControl::Start).reason == "define the milestones first");
    RunPolicyService policy(*c.song, *c.sessions, c.ids, mgtest::StepClock{});
    RunPolicy p;
    p.mode = SessionMode::Collaborative;
    p.milestones = stageMilestones(mgtest::modePlan());
    SC_CHECK(policy.apply(c.sid, p, TaskActor::user()).ok());
    SC_CHECK(c.controls->start(c.sid, TaskActor::user()).ok());

    World a(SessionMode::Autonomous, "draft-1");
    SC_CHECK(a.error.empty());
    RunPolicyService ap(*a.song, *a.sessions, a.ids, mgtest::StepClock{});
    RunPolicy auto1;
    auto1.mode = SessionMode::Autonomous;
    auto1.limits = AutonomyLimits{7, 900, 0};
    SC_CHECK(ap.apply(a.sid, auto1, TaskActor::user()).ok());
    auto st = a.controls->state(a.sid);
    SC_CHECK(st.ok() && st->control(SessionControl::Start).available);  // autonomous needs no separate plan approval
    SC_CHECK(a.controls->start(a.sid, TaskActor::user()).ok());
    AutonomousMode am(*a.song, *a.sessions, *a.journal, a.ids, mgtest::StepClock{});
    auto status = am.status(a.sid);
    SC_CHECK(status.ok() && status->start.has_value() && status->start->limits == auto1.limits);
    return {};
}

}  // namespace

MG_TEST_MAIN(session_controls_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"guided lifecycle", guidedLifecycle},
        {"save, close and reopen", closeAndReopen},
        {"crash reopen and explicit resume", crashReopen},
        {"collaborative and autonomous start", collaborativeAndAutonomousStart},
        {"reasons for every unavailable control; autonomous start without a policy", reasonsAndDefaultAutonomous},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "session_controls_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("session_controls_check: %s passed\n", c.name);
    }
    std::printf("session_controls_check: OK\n");
    return 0;
}
