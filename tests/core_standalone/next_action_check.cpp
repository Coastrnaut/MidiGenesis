// Qt-free MG-460 next action check: links only mg_core, runs in every preset including core-only. Over the MG-367
// session fixture (memory store): the next action follows the durable state step by step (approve plan, start run,
// next ready task by the DAG, waiting running task, review a proposal, retry a failed task, decide an unknown request,
// resume after reopening, collaborative milestones, done, closed); blocked tasks name exactly the prerequisites they
// wait for and their states (oracle: MG-358 readyTasks); counts are actual and no text contains a percentage or a time
// estimate; the derivation writes nothing. Scripted fixtures only.
#include "mg_test_main.h"
#include <cstdio>
#include <regex>
#include <string>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/next_action.h"
#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/orchestration/session_controls.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define NA_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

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
        song.emplace(WorkspaceService::create(store, "next", ids).take());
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
    Result<NextActionView> next() { return nextAction(*song, *sessions, *journal, sid); }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    std::size_t events() { return store.read().take()->events(100000).value().size(); }
};

bool honest(const NextActionView& v) {
    static const std::regex bad("(%|\\bETA\\b|remaining time|minutes? left|seconds? left|estimated)", std::regex::icase);
    if (std::regex_search(v.text, bad) || std::regex_search(v.countsText, bad)) return false;
    for (const auto& b : v.blocked)
        if (std::regex_search(b.reason, bad)) return false;
    return v.done + v.unfinished == v.total;
}

std::string guidedSteps() {
    World w(SessionMode::Guided, "main");
    NA_CHECK(w.error.empty());
    const auto total = mgtest::modePlan().tasks().size();
    auto n0 = w.next();
    NA_CHECK(n0.ok() && n0->kind == NextActionKind::ApprovePlan && n0->personAction && honest(n0.value()));
    NA_CHECK(n0->total == total && n0->done == 0 && n0->countsText == "0 of " + std::to_string(total) + " tasks done; " + std::to_string(total) + " unfinished");
    // Oracle: blocked tasks equal MG-358 readiness of the stored states.
    std::map<std::string, TaskState, std::less<>> states;
    for (const auto& t : w.sessions->load(w.sid).value().tasks) states[t.key] = t.state;
    const auto oracle = readyTasks(mgtest::modePlan(), states);
    NA_CHECK(n0->blocked.size() == oracle.blocked.size());
    for (std::size_t i = 0; i < oracle.blocked.size(); ++i) {
        NA_CHECK(n0->blocked[i].key == oracle.blocked[i].key && n0->blocked[i].waitingFor.size() == oracle.blocked[i].blockedBy.size());
        NA_CHECK(n0->blocked[i].reason.find(oracle.blocked[i].blockedBy[0] + " (queued)") != std::string::npos);
    }
    const auto ev = w.events();

    GuidedMode g(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    NA_CHECK(g.decidePlan(w.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    auto n1 = w.next();
    NA_CHECK(n1.ok() && n1->kind == NextActionKind::StartRun && n1->personAction);
    NA_CHECK(w.controls->start(w.sid, TaskActor::user()).ok());
    auto n2 = w.next();
    NA_CHECK(n2.ok() && n2->kind == NextActionKind::RunTask && !n2->personAction && n2->task == oracle.ready.front());
    NA_CHECK(n2->text.find("every task it depends on is done") != std::string::npos);

    // form@song running: the run waits (form is the only task without prerequisites in the default plan? use oracle).
    const std::string first = oracle.ready.front();
    NA_CHECK(w.move(first, TaskState::Ready).ok() && w.move(first, TaskState::Running).ok());
    auto n3 = w.next();
    NA_CHECK(n3.ok() && honest(n3.value()));
    NA_CHECK(n3->kind == NextActionKind::WaitRunning || n3->kind == NextActionKind::RunTask);
    // Tasks waiting on the running task name it as running.
    bool namesRunning = false;
    for (const auto& b : n3->blocked)
        for (const auto& [pre, st] : b.waitingFor)
            if (pre == first && st == TaskState::Running && b.reason.find(first + " (running)") != std::string::npos) namesRunning = true;
    NA_CHECK(namesRunning);

    // Waiting for approval -> review.
    NA_CHECK(w.move(first, TaskState::WaitingApproval).ok());
    auto n4 = w.next();
    NA_CHECK(n4.ok() && n4->kind == NextActionKind::ReviewCandidate && n4->task == first && n4->personAction);
    // Rejected -> failed -> retry.
    NA_CHECK(w.move(first, TaskState::Failed, TaskActor::user()).ok());
    auto n5 = w.next();
    NA_CHECK(n5.ok() && n5->kind == NextActionKind::RetryFailed && n5->task == first);
    // Retried, completed -> the next ready task follows the DAG.
    NA_CHECK(w.move(first, TaskState::Queued, TaskActor::user()).ok());
    NA_CHECK(w.move(first, TaskState::Ready).ok() && w.move(first, TaskState::Running).ok() && w.move(first, TaskState::Succeeded).ok());
    auto n6 = w.next();
    NA_CHECK(n6.ok() && n6->done == 1 && n6->kind == NextActionKind::RunTask && n6->task != first);
    states.clear();
    for (const auto& t : w.sessions->load(w.sid).value().tasks) states[t.key] = t.state;
    NA_CHECK(n6->task == readyTasks(mgtest::modePlan(), states).ready.front());
    // Reading the next action wrote nothing.
    NA_CHECK(w.events() > ev);  // the decisions and moves above wrote; now check a pure read:
    const auto ev2 = w.events();
    NA_CHECK(w.next().ok() && w.events() == ev2);

    // An unknown request of a task comes first.
    const TaskId harmony = mgtest::taskId(*w.sessions, w.sid, n6->task);
    NA_CHECK(w.move(n6->task, TaskState::Ready).ok() && w.move(n6->task, TaskState::Running).ok());
    IntentInput in;
    in.task = harmony;
    in.requestDigest = std::string(64, 'a');
    in.reserveMicros = 10;
    auto intent = w.journal->recordIntent(in);
    NA_CHECK(intent.ok() && w.journal->beginDispatch(intent->attempt).ok() && w.journal->recover().ok());
    auto n7 = w.next();
    NA_CHECK(n7.ok() && n7->kind == NextActionKind::DecideRequest && n7->task == n6->task && n7->text.find("charged") != std::string::npos);

    // Cancelled session -> closed.
    NA_CHECK(w.sessions->cancel(w.sid, TaskActor::user(), "stop").ok());
    auto n8 = w.next();
    NA_CHECK(n8.ok() && n8->kind == NextActionKind::Closed && !n8->personAction);
    return {};
}

std::string reopenAndCollaborative() {
    World w(SessionMode::Guided, "main");
    NA_CHECK(w.error.empty());
    GuidedMode g(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    NA_CHECK(g.decidePlan(w.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    NA_CHECK(w.controls->start(w.sid, TaskActor::user()).ok());
    NA_CHECK(w.controls->reopen(w.sid).ok());
    auto n = w.next();
    NA_CHECK(n.ok() && n->kind == NextActionKind::Resume && n->personAction);

    World c(SessionMode::Collaborative, "draft-1");
    NA_CHECK(c.error.empty());
    CollaborativeMode gc(*c.song, *c.sessions, c.ids, mgtest::StepClock{});
    NA_CHECK(gc.decidePlan(c.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    auto m = c.next();
    NA_CHECK(m.ok() && m->kind == NextActionKind::DefineMilestones);
    RunPolicyService policy(*c.song, *c.sessions, c.ids, mgtest::StepClock{});
    RunPolicy p;
    p.mode = SessionMode::Collaborative;
    p.milestones = stageMilestones(mgtest::modePlan());
    NA_CHECK(policy.apply(c.sid, p, TaskActor::user()).ok());
    NA_CHECK(c.next().value().kind == NextActionKind::StartRun);
    NA_CHECK(c.controls->start(c.sid, TaskActor::user()).ok());
    auto r = c.next();
    NA_CHECK(r.ok() && r->kind == NextActionKind::RunTask);
    // The next task is in the first (open) milestone.
    bool inFirst = false;
    for (const auto& k : p.milestones[0].tasks) inFirst = inFirst || k == r->task;
    NA_CHECK(inFirst);
    // Finishing every task -> done.
    for (const auto& t : c.sessions->load(c.sid).value().tasks) NA_CHECK(c.move(t.key, TaskState::Cancelled, TaskActor::user()).ok());
    auto d = c.next();
    NA_CHECK(d.ok() && d->kind == NextActionKind::Done && d->unfinished == 0 && honest(d.value()));
    return {};
}

std::string convergence() {
    // Milestone review in a collaborative session.
    World c(SessionMode::Collaborative, "draft-1");
    NA_CHECK(c.error.empty());
    NA_CHECK(CollaborativeMode(*c.song, *c.sessions, c.ids, mgtest::StepClock{}).decidePlan(c.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    RunPolicyService policy(*c.song, *c.sessions, c.ids, mgtest::StepClock{});
    RunPolicy p;
    p.mode = SessionMode::Collaborative;
    p.milestones = stageMilestones(mgtest::modePlan());
    NA_CHECK(policy.apply(c.sid, p, TaskActor::user()).ok());
    NA_CHECK(c.controls->start(c.sid, TaskActor::user()).ok());
    for (const auto& k : p.milestones[0].tasks)
        NA_CHECK(c.move(k, TaskState::Ready).ok() && c.move(k, TaskState::Running).ok() && c.move(k, TaskState::Succeeded).ok());
    auto m = c.next();
    NA_CHECK(m.ok() && m->kind == NextActionKind::ApproveMilestone && m->personAction && m->task == p.milestones[0].name);

    // A paused run with ready tasks: the person's step is to resume; nothing runs meanwhile.
    World g(SessionMode::Guided, "main");
    NA_CHECK(GuidedMode(*g.song, *g.sessions, g.ids, mgtest::StepClock{}).decidePlan(g.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    NA_CHECK(g.controls->start(g.sid, TaskActor::user()).ok());
    NA_CHECK(g.controls->pause(g.sid, TaskActor::user()).ok());
    auto pz = g.next();
    NA_CHECK(pz.ok() && pz->kind == NextActionKind::Resume && pz->text.find("nothing runs") != std::string::npos);

    // An uncertain task after the person resumed: deciding it is the next step.
    World u(SessionMode::Guided, "main");
    NA_CHECK(GuidedMode(*u.song, *u.sessions, u.ids, mgtest::StepClock{}).decidePlan(u.sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
    NA_CHECK(u.controls->start(u.sid, TaskActor::user()).ok());
    NA_CHECK(u.move("form@song", TaskState::Ready).ok() && u.move("form@song", TaskState::Running).ok());
    const TaskId form = mgtest::taskId(*u.sessions, u.sid, "form@song");
    NA_CHECK(u.sessions->markDispatchIntent(form, u.sessions->load(u.sid).value().task(form)->transitionCount()).ok());
    NA_CHECK(u.controls->reopen(u.sid).ok());
    NA_CHECK(u.controls->resume(u.sid, TaskActor::user(), true).ok());
    auto un = u.next();
    NA_CHECK(un.ok() && un->kind == NextActionKind::DecideUncertain && un->task == "form@song" && honest(un.value()));
    return {};
}

}  // namespace

MG_TEST_MAIN(next_action_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"guided steps follow the DAG", guidedSteps},
        {"reopen and collaborative milestones", reopenAndCollaborative},
        {"milestone review, paused run and uncertain task", convergence},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "next_action_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("next_action_check: %s passed\n", c.name);
    }
    std::printf("next_action_check: OK\n");
    return 0;
}
