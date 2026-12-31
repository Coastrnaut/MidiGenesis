// Qt-free MG-458 run policy check: links only mg_core, runs in every preset including core-only. Over the MG-367
// session fixture (memory store): explicit permission statements for each mode (main protection, locks, consent, write
// location, limits), refusal of collaborative/autonomous on main, person-only changes, milestones only before the run
// (plan approved, no task moved, partition), identical policy stores nothing, a change applies to future tasks only
// (a task running at the change keeps the guided rule and is held for review; a task started after it is staged on the
// draft; a kept task started again uses the new policy), and applying a policy sends nothing, moves no task and writes
// no song version. MG-4854: mode, milestones and policy are one commit; a failure leaves all three as they were. Scripted fixtures only.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/orchestration/session_gate.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define RP_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

bool hasText(const std::vector<PermissionStatement>& s, const std::string& needle, std::optional<bool> grants = std::nullopt) {
    for (const auto& x : s)
        if (x.text.find(needle) != std::string::npos && (!grants || x.grants == *grants)) return true;
    return false;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<RunPolicyService> policy;
    SessionId sid;
    std::string error;
    explicit World(const std::string& branch) {
        song.emplace(WorkspaceService::create(store, "policy", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed";
        if (branch != "main" && !song->createBranch(branch, BranchKind::Draft, "main", Actor::user()).ok()) error = "branch";
        sessions.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, branch);
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
        policy.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    Status approvePlan() {
        GuidedMode g(*song, *sessions, ids, mgtest::StepClock{});
        auto d = g.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok");
        if (!d.ok()) return d.error();
        return okStatus();
    }
    Status start(const std::string& key) {
        if (auto s = mgtest::moveTask(*sessions, sid, key, TaskState::Ready, TaskActor::systemActor()); !s.ok()) return s;
        return mgtest::moveTask(*sessions, sid, key, TaskState::Running, TaskActor::systemActor());
    }
    std::size_t eventCount() { return store.read().take()->events(100000).value().size(); }
};

std::string statements() {
    RunPolicy g;
    auto gm = permissionStatements(g, "main", BranchKind::Main);
    RP_CHECK(gm.size() >= 4);
    RP_CHECK(hasText(gm, "approval", false) && hasText(gm, "main") && hasText(gm, "lock") && hasText(gm, "consent"));
    RunPolicy c;
    c.mode = SessionMode::Collaborative;
    c.milestones = {{"Foundation", {"form@song"}}};
    auto cs = permissionStatements(c, "draft-1", BranchKind::Draft);
    RP_CHECK(cs.size() >= 4 && hasText(cs, "draft-1", true) && hasText(cs, "milestone") && hasText(cs, "merge"));
    RunPolicy a;
    a.mode = SessionMode::Autonomous;
    a.limits = AutonomyLimits{20, 3600, 500000};
    auto as = permissionStatements(a, "draft-1", BranchKind::Draft);
    RP_CHECK(as.size() >= 4 && hasText(as, "20 provider requests") && hasText(as, "3600 seconds") && hasText(as, "500000"));
    RP_CHECK(hasText(as, "promote", false) && hasText(as, "lock", false) && hasText(as, "fall back", false));
    a.limits.maxRequests = 0;
    RP_CHECK(hasText(permissionStatements(a, "draft-1", BranchKind::Draft), "no provider request"));
    a.acceptance = AcceptancePolicy::HoldAll;
    RP_CHECK(hasText(permissionStatements(a, "draft-1", BranchKind::Draft), "held for your review"));
    // Suggested stage milestones partition the default plan in stage order.
    auto ms = stageMilestones(mgtest::modePlan());
    RP_CHECK(ms.size() == 4 && ms[0].name == "Foundation" && ms[3].name == "Review");
    std::size_t total = 0;
    for (const auto& m : ms) total += m.tasks.size();
    RP_CHECK(total == mgtest::modePlan().tasks().size());
    return {};
}

std::string applyRules() {
    World mainWorld("main");
    RP_CHECK(mainWorld.error.empty());
    auto v0 = mainWorld.policy->current(mainWorld.sid);
    RP_CHECK(v0.ok() && v0->version == 0 && v0->policy.mode == SessionMode::Guided && !v0->statements.empty());
    RunPolicy collab;
    collab.mode = SessionMode::Collaborative;
    const auto before = mainWorld.eventCount();
    auto onMain = mainWorld.policy->apply(mainWorld.sid, collab, TaskActor::user());
    RP_CHECK(!onMain.ok() && onMain.error().code == "orch.policy.branch");
    RP_CHECK(!mainWorld.policy->preview(mainWorld.sid, collab).ok());
    RP_CHECK(mainWorld.eventCount() == before);

    World w("draft-1");
    RP_CHECK(w.error.empty());
    auto agent = w.policy->apply(w.sid, collab, TaskActor::agent("lead_composer"));
    RP_CHECK(!agent.ok() && agent.error().code == "orch.policy.not_permitted");
    auto sys = w.policy->apply(w.sid, collab, TaskActor::systemActor());
    RP_CHECK(!sys.ok() && sys.error().code == "orch.policy.not_permitted");
    RunPolicy badAuto;
    badAuto.mode = SessionMode::Autonomous;
    badAuto.limits.maxSeconds = 0;
    auto bad = w.policy->apply(w.sid, badAuto, TaskActor::user());
    RP_CHECK(!bad.ok() && bad.error().code == "orch.auto.limits");
    RunPolicy guidedWithMilestones;
    guidedWithMilestones.milestones = stageMilestones(mgtest::modePlan());
    auto gm = w.policy->apply(w.sid, guidedWithMilestones, TaskActor::user());
    RP_CHECK(!gm.ok() && gm.error().code == "orch.policy.milestones");

    // Milestones need the plan approved first; the mode stays unchanged when refused.
    RunPolicy withMs = collab;
    withMs.milestones = stageMilestones(mgtest::modePlan());
    auto pending = w.policy->apply(w.sid, withMs, TaskActor::user());
    RP_CHECK(!pending.ok() && pending.error().code == "orch.collab.plan_pending");
    RP_CHECK(w.sessions->load(w.sid).value().record.mode == SessionMode::Guided);
    RP_CHECK(w.policy->history(w.sid).value().empty());

    RP_CHECK(w.approvePlan().ok());
    const auto revBefore = w.song->snapshot("draft-1").value().revision.id;
    const auto fingerprintTasks = w.sessions->load(w.sid).value().tasks.size();
    auto census0 = requestCensus(w.store).value();
    auto previewed = w.policy->preview(w.sid, withMs);
    RP_CHECK(previewed.ok());
    auto applied = w.policy->apply(w.sid, withMs, TaskActor::user(), "split by stage");
    RP_CHECK(applied.ok() && applied->changed && applied->version.version == 1);
    RP_CHECK(applied->version.statements == previewed.value());
    RP_CHECK(applied->futureTasks == fingerprintTasks && applied->version.kept.empty());
    RP_CHECK(w.sessions->load(w.sid).value().record.mode == SessionMode::Collaborative);
    CollaborativeMode cm(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    auto cstat = cm.status(w.sid);
    RP_CHECK(cstat.ok() && cstat->milestones.size() == 4);
    // Identical policy: nothing new.
    const auto ev = w.eventCount();
    auto same = w.policy->apply(w.sid, withMs, TaskActor::user());
    RP_CHECK(same.ok() && !same->changed && same->version.version == 1 && w.eventCount() == ev);
    // No requests, no task moves, no song versions from applying.
    RP_CHECK(requestCensus(w.store).value() == census0);
    RP_CHECK(w.song->snapshot("draft-1").value().revision.id == revBefore);
    for (const auto& t : w.sessions->load(w.sid).value().tasks) RP_CHECK(t.transitionCount() == 0);

    // After a task moved, different milestones are refused and the stored ones stay.
    RP_CHECK(w.start("form@song").ok());
    RunPolicy other = withMs;
    other.milestones = {{"All", {}}};
    const auto plan = mgtest::modePlan();  // named: tasks() refers into it (a temporary would end before the loop)
    for (const auto& t : plan.tasks()) other.milestones[0].tasks.push_back(t.key);
    auto locked = w.policy->apply(w.sid, other, TaskActor::user());
    RP_CHECK(!locked.ok() && locked.error().code == "orch.collab.milestones_locked");
    RP_CHECK(cm.status(w.sid).value().milestones.size() == 4);

    // Reopen: identical current version.
    auto song2 = WorkspaceService::open(w.store, w.ids).take();
    SessionService sessions2(w.store, w.ids, mgtest::StepClock{});
    RunPolicyService policy2(song2, sessions2, w.ids, mgtest::StepClock{});
    auto cur = policy2.current(w.sid);
    RP_CHECK(cur.ok() && cur->version == 1 && cur->statements == previewed.value() && cur->policy == withMs);
    RP_CHECK(cur->rationale == "split by stage");

    // Closed and read-only sessions refuse.
    w.store.setReadOnly(true);
    RunPolicy back;
    auto ro = policy2.apply(w.sid, back, TaskActor::user());
    RP_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    w.store.setReadOnly(false);
    RP_CHECK(w.sessions->cancel(w.sid, TaskActor::user(), "done").ok());
    auto closed = policy2.apply(w.sid, back, TaskActor::user());
    RP_CHECK(!closed.ok() && closed.error().code == "orch.session.closed");
    return {};
}

std::string futureOnly() {
    World w("draft-1");
    RP_CHECK(w.error.empty());
    RP_CHECK(w.approvePlan().ok());
    // form@song starts under the implicit guided policy (version 0).
    RP_CHECK(w.start("form@song").ok());
    RunPolicy collab;
    collab.mode = SessionMode::Collaborative;
    auto change = w.policy->apply(w.sid, collab, TaskActor::user(), "more autonomy");
    RP_CHECK(change.ok() && change->changed && change->version.version == 1);
    RP_CHECK(change->version.kept.size() == 1 && change->version.kept[0].key == "form@song" && change->version.kept[0].version == 0);
    const TaskId form = mgtest::taskId(*w.sessions, w.sid, "form@song");
    auto eff = w.policy->effectiveFor(form);
    RP_CHECK(eff.ok() && eff->version == 0 && eff->policy.mode == SessionMode::Guided);

    // The kept task's result is held for review (guided rule) and the draft does not move.
    const auto draftBefore = w.song->snapshot("draft-1").value().revision.id;
    auto c1 = mgtest::produceCandidate(*w.song, *w.sessions, w.sid, "form@song", "draft-1", 43);
    RP_CHECK(c1.ok());
    auto held = w.policy->stage(w.sid, c1->recordHash);
    RP_CHECK(held.ok() && held->outcome == StagingOutcome::Held);
    RP_CHECK(w.song->snapshot("draft-1").value().revision.id == draftBefore);
    RP_CHECK(w.sessions->load(w.sid).value().task(form)->state == TaskState::WaitingApproval);

    // A task started after the change follows the new collaborative rule: staged on the draft.
    RP_CHECK(w.start("harmony@song").ok());
    const TaskId harmony = mgtest::taskId(*w.sessions, w.sid, "harmony@song");
    RP_CHECK(w.policy->effectiveFor(harmony).value().version == 1);
    auto c2 = mgtest::produceCandidate(*w.song, *w.sessions, w.sid, "harmony@song", "draft-1", 44);
    RP_CHECK(c2.ok());
    auto staged = w.policy->stage(w.sid, c2->recordHash);
    RP_CHECK(staged.ok() && staged->outcome == StagingOutcome::Staged);
    RP_CHECK(w.song->snapshot("draft-1").value().revision.id != draftBefore);

    // The kept task sent back and started again uses the policy current at its new start.
    RP_CHECK(mgtest::moveTask(*w.sessions, w.sid, "form@song", TaskState::Queued, TaskActor::user()).ok());
    RP_CHECK(w.policy->effectiveFor(form).value().version == 0);  // queued again, not started yet
    RP_CHECK(w.start("form@song").ok());
    RP_CHECK(w.policy->effectiveFor(form).value().version == 1);

    // A later change keeps a task that is still running under its own version.
    RP_CHECK(w.start("motif@song").ok());
    RunPolicy auto1;
    auto1.mode = SessionMode::Autonomous;
    auto1.limits = AutonomyLimits{5, 600, 0};
    auto1.acceptance = AcceptancePolicy::HoldAll;
    auto change2 = w.policy->apply(w.sid, auto1, TaskActor::user());
    RP_CHECK(change2.ok() && change2->version.version == 2);
    bool motifKept = false, formKept = false;
    for (const auto& k : change2->version.kept) {
        if (k.key == "motif@song") motifKept = k.version == 1;
        if (k.key == "form@song") formKept = k.version == 1;
    }
    RP_CHECK(motifKept && formKept);
    RP_CHECK(w.policy->history(w.sid).value().size() == 2);
    return {};
}

std::string rollback() {
    World w("draft-1");
    RP_CHECK(w.error.empty());
    RP_CHECK(w.approvePlan().ok());
    RunPolicy p;
    p.mode = SessionMode::Collaborative;
    p.milestones = {{"Only form", {"form@song"}}};  // not a partition of the plan
    auto r = w.policy->apply(w.sid, p, TaskActor::user());
    RP_CHECK(!r.ok() && r.error().code == "orch.collab.milestones");
    RP_CHECK(w.sessions->load(w.sid).value().record.mode == SessionMode::Guided);
    RP_CHECK(w.policy->history(w.sid).value().empty());
    int modeEvents = 0;
    for (const auto& e : w.store.read().take()->eventsFor(w.sid.str()).value())
        if (e.kind == "session.mode") ++modeEvents;
    RP_CHECK(modeEvents == 0);  // MG-4854: the mode was never changed
    return {};
}

// MG-4854
std::string allOrNothing() {
    auto planWaits = [](World& w) {
        auto inbox = buildApprovalInbox(*w.song, *w.sessions);
        if (!inbox.ok()) return false;
        for (const auto& i : inbox.value().items)
            if (i.kind == InboxItemKind::Plan && i.session == w.sid) return true;
        return false;
    };
    RunPolicy collab;
    collab.mode = SessionMode::Collaborative;
    collab.milestones = stageMilestones(mgtest::modePlan());
    RunPolicy autonomous;
    autonomous.mode = SessionMode::Autonomous;
    autonomous.limits = AutonomyLimits{12, 3600, 0};
    for (const bool withMilestones : {true, false})
        for (int letThrough = 0; letThrough < 3; ++letThrough) {  // in the past: the mode, the milestones, the policy
            World w("draft-1");
            RP_CHECK(w.error.empty());
            if (withMilestones) RP_CHECK(w.approvePlan().ok());
            RP_CHECK(planWaits(w) == !withMilestones);
            const RunPolicy& p = withMilestones ? collab : autonomous;
            const auto events = w.eventCount();
            const auto commits = w.store.publishedCommitsForTest();
            w.store.failCommitAfterForTest(letThrough);
            auto r = w.policy->apply(w.sid, p, TaskActor::user());
            w.store.failCommitAfterForTest(-1);
            const auto mode = w.sessions->load(w.sid).value().record.mode;
            if (letThrough == 0) {
                RP_CHECK(!r.ok() && r.error().code == "ws.store.io");
                RP_CHECK(mode == SessionMode::Guided && w.policy->history(w.sid).value().empty() && w.eventCount() == events);
                RP_CHECK(planWaits(w) == !withMilestones);
                RP_CHECK(w.policy->apply(w.sid, p, TaskActor::user()).ok());  // the failure has passed
            } else {
                RP_CHECK(r.ok() && r->changed && mode == p.mode && w.policy->history(w.sid).value().size() == 1);
                RP_CHECK(w.store.publishedCommitsForTest() == commits + 1);
            }
        }
    // The store reports a failure, but the change is stored: it counts as done.
    World w("draft-1");
    w.store.reportNextCommitFailedForTest();
    auto r = w.policy->apply(w.sid, autonomous, TaskActor::user());
    RP_CHECK(r.ok() && r->version.version == 1 && w.sessions->load(w.sid).value().record.mode == SessionMode::Autonomous);
    return {};
}

}  // namespace

MG_TEST_MAIN(run_policy_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"permission statements and stage milestones", statements},
        {"apply rules", applyRules},
        {"future tasks only", futureOnly},
        {"milestone refusal keeps the mode", rollback},
        {"all or nothing", allOrNothing},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "run_policy_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("run_policy_check: %s passed\n", c.name);
    }
    std::printf("run_policy_check: OK\n");
    return 0;
}
