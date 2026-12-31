// Qt-free MG-461 provider handoff check: links only mg_core, runs in every preset including core-only. Over the MG-367
// session fixture (memory store): the preview classifies every task of a role (switch / done / in progress / unknown
// request / offline-only role / same profile), shows the exact MG-361 structured context of the first task that moves
// (built from the workspace, not from a conversation), requires consent for a provider target and checks the session
// budget (no budget, exhausted request limit, unknown costs named); applying is person-only, rechecks consent and
// budget at that moment, reassigns only switchable tasks through MG-494 (done tasks never move, so they are never sent
// again), and sends nothing (request journal unchanged; no provider exists in this test). MG-4854: a handoff is one commit; a store that
// fails on the way leaves every task and the approvals as they were, and a commit that was stored although it reported a failure counts.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/session_gate.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define PH_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

const HandoffTarget kClaude{"pp_00112233aabbccdd", "Claude-like test profile", "test-model"};
const HandoffTarget kQwen{"pp_aabbccddeeff0011", "local Qwen-like test profile", "test-27b"};

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    SessionId sid;
    std::string error;
    World() {
        song.emplace(WorkspaceService::create(store, "handoff", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(mgtest::modeSong(), "seed").ok()) error = "seed";
        sessions.emplace(store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(*sessions, SessionMode::Guided, "main");
        if (!s.ok()) error = s.error().code;
        else sid = s.value();
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a);
    }
    const SessionTaskView* task(const std::string& key) {
        view = sessions->load(sid).take();
        return view.task(key);
    }
    SessionView view;
};

// The bass tasks of the default plan (one per section) are a role that may consult a provider.
std::string roleOfBass(World& w) { return w.task("bass@s01")->record.role; }

std::string previewAndApply() {
    World w;
    PH_CHECK(w.error.empty());
    const std::string bass = roleOfBass(w);
    PH_CHECK(findRoleProfile(bass) && findRoleProfile(bass)->mayUseProvider);
    // bass@s01 done, bass@s02 running, bass@s03 queued.
    PH_CHECK(w.move("bass@s01", TaskState::Ready).ok() && w.move("bass@s01", TaskState::Running).ok() && w.move("bass@s01", TaskState::Succeeded).ok());
    PH_CHECK(w.move("bass@s02", TaskState::Ready).ok() && w.move("bass@s02", TaskState::Running).ok());
    ProviderBudgetLedger ledger(w.store, w.ids);
    BudgetLimitValues limits;
    limits.maxRequests = 5;
    PH_CHECK(ledger.openSession("song-1", limits).ok());

    HandoffScope scope{w.sid, bass, {}};
    auto p = previewHandoff(*w.song, *w.sessions, scope, kClaude, "song-1");
    PH_CHECK(p.ok());
    PH_CHECK(p->tasks.size() == 3 && p->switching == 1 && p->consentRequired);
    for (const auto& t : p->tasks) {
        if (t.key == "bass@s01") PH_CHECK(t.action == HandoffAction::KeepDone && t.reason.find("never sent again") != std::string::npos);
        if (t.key == "bass@s02") PH_CHECK(t.action == HandoffAction::KeepInProgress);
        if (t.key == "bass@s03") {
            PH_CHECK(t.action == HandoffAction::Switch && t.context.bytes > 0 && t.context.hash.size() == 64);
            PH_CHECK(t.context.baseRevision == w.task("bass@s03")->assignment.baseRevision.str());
        }
    }
    // The preview is the structured workspace context (schema mg.role.context/1), not a conversation.
    PH_CHECK(p->contextPreview.find(kRoleContextSchema) != std::string::npos);
    PH_CHECK(p->contextPreview.find("Modes") == std::string::npos);  // the song title is never in a role context
    PH_CHECK(p->budget.required && p->budget.exists && p->budget.sufficient && p->budget.remainingRequests == 5);

    const auto census = requestCensus(w.store).value();
    auto agent = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", true, TaskActor::agent(bass), w.ids);
    PH_CHECK(!agent.ok() && agent.error().code == "orch.handoff.not_permitted");
    auto noConsent = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", false, TaskActor::user(), w.ids);
    PH_CHECK(!noConsent.ok() && noConsent.error().code == "orch.handoff.consent");
    PH_CHECK(w.task("bass@s03")->assignment.providerProfile == kOfflineProfile);
    auto done = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", true, TaskActor::user(), w.ids);
    PH_CHECK(done.ok() && done->switched.size() == 1 && done->kept.size() == 2);
    PH_CHECK(w.task("bass@s03")->assignment.providerProfile == kClaude.profile);
    PH_CHECK(w.task("bass@s01")->assignment.providerProfile == kOfflineProfile);  // done task untouched
    PH_CHECK(w.task("bass@s02")->assignment.providerProfile == kOfflineProfile);  // in progress untouched
    PH_CHECK(w.task("bass@s01")->state == TaskState::Succeeded);
    PH_CHECK(requestCensus(w.store).value() == census);  // nothing sent
    // Same profile again: nothing to move.
    auto again = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", true, TaskActor::user(), w.ids);
    PH_CHECK(!again.ok() && again.error().code == "orch.handoff.nothing");
    // Back to offline: no consent and no budget needed.
    auto off = previewHandoff(*w.song, *w.sessions, scope, HandoffTarget{}, "");
    PH_CHECK(off.ok() && !off->consentRequired && off->budget.sufficient && off->switching == 1);
    auto offApplied = applyHandoff(*w.song, *w.sessions, scope, HandoffTarget{}, "", false, TaskActor::user(), w.ids);
    PH_CHECK(offApplied.ok() && w.task("bass@s03")->assignment.providerProfile == kOfflineProfile);
    return {};
}

std::string budgetAndUnresolved() {
    World w;
    PH_CHECK(w.error.empty());
    const std::string bass = roleOfBass(w);
    HandoffScope scope{w.sid, bass, {}};
    // No budget named / none existing: refused for a provider target.
    auto none = previewHandoff(*w.song, *w.sessions, scope, kQwen, "");
    PH_CHECK(none.ok() && !none->budget.sufficient);
    auto missing = previewHandoff(*w.song, *w.sessions, scope, kQwen, "nope");
    PH_CHECK(missing.ok() && !missing->budget.sufficient && missing->budget.text.find("nope") != std::string::npos);
    auto refused = applyHandoff(*w.song, *w.sessions, scope, kQwen, "nope", true, TaskActor::user(), w.ids);
    PH_CHECK(!refused.ok() && refused.error().code == "orch.handoff.budget");

    // A budget with 2 requests left but 3 tasks to move: insufficient; an attempt of unknown cost is named.
    ProviderBudgetLedger ledger(w.store, w.ids);
    BudgetLimitValues limits;
    limits.maxRequests = 3;
    PH_CHECK(ledger.openSession("song-2", limits).ok());
    ReservationRequest r;
    r.sessionLabel = "song-2";
    r.role = bass;
    r.providerProfile = kQwen.profile;
    r.model = "m";
    r.inputTokens = 10;
    r.outputTokens = 10;
    auto a = ledger.reserve(r);
    PH_CHECK(a.ok() && ledger.markDispatched(a->id).ok());
    PH_CHECK(ledger.settle(a->id, Settlement{SettleOutcome::Completed, true, 10, 10, std::nullopt, ""}).ok());
    auto tight = previewHandoff(*w.song, *w.sessions, scope, kQwen, "song-2");
    PH_CHECK(tight.ok() && tight->switching == 3 && tight->budget.remainingRequests == 2 && !tight->budget.sufficient);
    PH_CHECK(tight->budget.text.find("unknown cost") != std::string::npos);
    PH_CHECK(tight->budget.text.find("fewer than the 3 task(s)") != std::string::npos);
    // Narrowing the scope to two tasks fits the budget.
    HandoffScope two{w.sid, bass, {"bass@s01", "bass@s02"}};
    auto fits = previewHandoff(*w.song, *w.sessions, two, kQwen, "song-2");
    PH_CHECK(fits.ok() && fits->switching == 2 && fits->budget.sufficient);

    // A task with an unknown request outcome stays until the person decides it.
    PH_CHECK(w.move("bass@s01", TaskState::Ready).ok() && w.move("bass@s01", TaskState::Running).ok());
    RequestJournal journal(w.store, w.ids, mgtest::StepClock{});
    IntentInput in;
    in.task = w.task("bass@s01")->record.id;
    in.requestDigest = std::string(64, 'b');
    in.reserveMicros = 10;
    auto intent = journal.recordIntent(in);
    PH_CHECK(intent.ok() && journal.beginDispatch(intent->attempt).ok() && journal.recover().ok());
    PH_CHECK(w.sessions->recoverAfterRestart(w.sid).ok());  // running -> uncertain
    auto withUnknown = previewHandoff(*w.song, *w.sessions, two, kQwen, "song-2");
    PH_CHECK(withUnknown.ok());
    for (const auto& t : withUnknown->tasks)
        if (t.key == "bass@s01") PH_CHECK(t.action == HandoffAction::KeepInProgress || t.action == HandoffAction::KeepUnresolved);
    PH_CHECK(withUnknown->switching == 1);

    // An offline-only role is kept for a provider target; an invalid target is refused.
    std::string offlineRole;
    for (const auto& t : w.sessions->load(w.sid).value().tasks) {
        const auto* rp = findRoleProfile(t.record.role);
        if (rp && !rp->mayUseProvider) offlineRole = t.record.role;
    }
    PH_CHECK(offlineRole == w.task("review@song")->record.role);  // the plan's review task works offline only
    auto o = previewHandoff(*w.song, *w.sessions, HandoffScope{w.sid, offlineRole, {}}, kQwen, "song-2");
    PH_CHECK(o.ok() && o->switching == 0 && !o->tasks.empty());
    for (const auto& t : o->tasks) PH_CHECK(t.action == HandoffAction::KeepOfflineRole);
    auto bad = previewHandoff(*w.song, *w.sessions, scope, HandoffTarget{"sk-ant-fake-not-a-profile", "x", "y"}, "song-2");
    PH_CHECK(!bad.ok() && bad.error().code == "orch.handoff.target");
    return {};
}

std::string costLimitAndReadOnly() {
    World w;
    PH_CHECK(w.error.empty());
    const std::string bass = roleOfBass(w);
    HandoffScope scope{w.sid, bass, {}};
    ProviderBudgetLedger ledger(w.store, w.ids);
    BudgetLimitValues limits;
    limits.maxCostMicros = 100;
    PH_CHECK(ledger.openSession("song-3", limits).ok());
    ReservationRequest r;
    r.sessionLabel = "song-3";
    r.role = bass;
    r.providerProfile = kQwen.profile;
    r.model = "m";
    r.inputTokens = 10;
    r.outputTokens = 10;
    r.costMicros = 100;
    auto a = ledger.reserve(r);
    PH_CHECK(a.ok() && ledger.markDispatched(a->id).ok());
    PH_CHECK(ledger.settle(a->id, Settlement{SettleOutcome::Completed, true, 10, 10, 100, ""}).ok());
    auto p = previewHandoff(*w.song, *w.sessions, scope, kQwen, "song-3");
    PH_CHECK(p.ok() && !p->budget.sufficient && p->budget.text.find("reached") != std::string::npos);
    auto refused = applyHandoff(*w.song, *w.sessions, scope, kQwen, "song-3", true, TaskActor::user(), w.ids);
    PH_CHECK(!refused.ok() && refused.error().code == "orch.handoff.budget");
    PH_CHECK(w.task("bass@s01")->assignment.providerProfile == kOfflineProfile);

    // Read-only project: preview works, applying is refused and nothing changes.
    w.store.setReadOnly(true);
    auto off = previewHandoff(*w.song, *w.sessions, scope, HandoffTarget{}, "");
    PH_CHECK(off.ok());
    PH_CHECK(applyHandoff(*w.song, *w.sessions, scope, kQwen, "song-3", true, TaskActor::user(), w.ids).error().code == "ws.service.read_only");
    w.store.setReadOnly(false);
    PH_CHECK(w.task("bass@s01")->assignment.providerProfile == kOfflineProfile);
    return {};
}

// How many of the three bass tasks are with `profile`.
int bassTasksAt(World& w, std::string_view profile) {
    int n = 0;
    for (const char* key : {"bass@s01", "bass@s02", "bass@s03"})
        if (w.task(key)->assignment.providerProfile == profile) ++n;
    return n;
}

// MG-4854
std::string allOrNothing() {
    for (int letThrough = 0; letThrough < 4; ++letThrough) {  // the commit after so many fails: one per task and one for the approval in the past
        World w;
        PH_CHECK(w.error.empty());
        ProviderBudgetLedger ledger(w.store, w.ids);
        BudgetLimitValues limits;
        limits.maxRequests = 5;
        PH_CHECK(ledger.openSession("song-1", limits).ok());
        const HandoffScope scope{w.sid, roleOfBass(w), {}};
        const auto census = requestCensus(w.store).value();
        const auto commits = w.store.publishedCommitsForTest();
        w.store.failCommitAfterForTest(letThrough);
        auto done = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", true, TaskActor::user(), w.ids);
        w.store.failCommitAfterForTest(-1);
        const auto approvals = handoffApprovals(w.store, w.sid);
        PH_CHECK(approvals.ok());
        if (letThrough == 0) {
            PH_CHECK(!done.ok() && done.error().code == "ws.store.io");
            PH_CHECK(bassTasksAt(w, kOfflineProfile) == 3 && approvals->empty());
            // The failure has passed: the same handoff is stored whole.
            auto again = applyHandoff(*w.song, *w.sessions, scope, kClaude, "song-1", true, TaskActor::user(), w.ids);
            PH_CHECK(again.ok() && bassTasksAt(w, kClaude.profile) == 3);
        } else {
            PH_CHECK(done.ok() && done->switched.size() == 3);
            PH_CHECK(w.store.publishedCommitsForTest() == commits + 1);
            PH_CHECK(bassTasksAt(w, kClaude.profile) == 3 && approvals->size() == 1 && approvals->front().moved.size() == 3);
            PH_CHECK(done->approval && *done->approval == approvals->front());
        }
        PH_CHECK(requestCensus(w.store).value() == census);  // nothing sent
    }
    // The store reports a failure, but the handoff is stored: it counts as done.
    World v;
    BudgetLimitValues five;
    five.maxRequests = 5;
    PH_CHECK(ProviderBudgetLedger(v.store, v.ids).openSession("song-1", five).ok());
    v.store.reportNextCommitFailedForTest();
    auto kept = applyHandoff(*v.song, *v.sessions, HandoffScope{v.sid, roleOfBass(v), {}}, kClaude, "song-1", true, TaskActor::user(), v.ids);
    PH_CHECK(kept.ok() && kept->switched.size() == 3 && bassTasksAt(v, kClaude.profile) == 3);
    PH_CHECK(handoffApprovals(v.store, v.sid).value().size() == 1);
    return {};
}

// MG-4854: a task that changed after the check is refused inside the transaction, and what the transaction already holds is dropped.
std::string changedInBetween() {
    World w;
    PH_CHECK(w.error.empty());
    ResumeRouter router(w.store, w.ids);
    auto first = router.prepareSwitch(w.task("bass@s01")->record.id, kClaude.profile, true, ws::Actor::user());
    auto second = router.prepareSwitch(w.task("bass@s02")->record.id, kClaude.profile, true, ws::Actor::user());
    PH_CHECK(first.ok() && second.ok() && bassTasksAt(w, kOfflineProfile) == 3);  // nothing written
    PH_CHECK(router.switchProvider(second->task, kQwen.profile, true, ws::Actor::user()).ok());
    {
        auto tx = w.store.write().take();
        AssignmentService assignments(w.store, w.ids);
        PH_CHECK(assignments.reassignIn(*tx, first->task, first->expectedVersion, first->next, TaskActor::user(), first->reason).ok());
        auto stale = assignments.reassignIn(*tx, second->task, second->expectedVersion, second->next, TaskActor::user(), second->reason);
        PH_CHECK(!stale.ok() && stale.error().code == "orch.assign.stale");
    }
    PH_CHECK(bassTasksAt(w, kOfflineProfile) == 2 && bassTasksAt(w, kQwen.profile) == 1);
    return {};
}

}  // namespace

MG_TEST_MAIN(provider_handoff_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"preview and apply", previewAndApply},
        {"budget, unknown requests and offline roles", budgetAndUnresolved},
        {"cost limit and read-only project", costLimitAndReadOnly},
        {"all or nothing", allOrNothing},
        {"a task changed in between", changedInBetween},
    };
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        if (!err.empty()) {
            std::fprintf(stderr, "provider_handoff_check: %s: %s\n", c.name, err.c_str());
            return 1;
        }
        std::printf("provider_handoff_check: %s passed\n", c.name);
    }
    std::printf("provider_handoff_check: OK\n");
    return 0;
}
