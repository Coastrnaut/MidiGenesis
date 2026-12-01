#pragma once
// Shared seeded scenario for the MG-481 visualization integration (Qt-free): one guided session over the 20-bar mode
// fixture on main with several roles producing scripted stored candidates (form, harmony, bass, rhythm), a conflict
// recorded by the MG-365 rebase check (the person writes into the bar a bass candidate writes), a failed harmony task
// retried by the person (MG-478), a queue move and a skipped task (MG-478), a role configuration saved and applied
// through the MG-461 handoff (MG-479), and two tasks left running (one with a recorded dispatch intent). Scripted and
// mock results only: nothing is sent to any provider. History fingerprints and view mappings are read from durable
// records only.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_filters.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/queue_controls.h"
#include "midigenesis/orchestration/reviewer_dashboard.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

namespace mgviz {

using namespace mg;
using namespace mg::orch;

inline constexpr const char* kBudgetLabel = "viz-song";

inline ai::ProviderProfile localProfile() {
    ai::ProfileCapabilities caps;
    caps.toolUse = true;
    caps.structuredOutput = true;
    return ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "local-test-model", caps, "Local test server").take();
}

// Seeds the scenario on an empty store. Returns "" on success or the failing step.
inline std::string seed(ws::WorkspaceStore& store, ws::IdGenerator& ids, ws::SessionId& sid) {
    auto created = ws::WorkspaceService::create(store, "visualization", ids);
    if (!created.ok()) return "create: " + created.error().code;
    auto song = std::move(created).take();
    auto bridged = ws::DocumentBridge::attach(song);
    if (!bridged.ok()) return "bridge";
    auto person = std::move(bridged).take();
    if (!person.edit(mgtest::modeSong(), "seed").ok()) return "seed";
    SessionService sessions(store, ids, mgtest::StepClock{});
    auto s = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    if (!s.ok()) return "session: " + s.error().code;
    sid = s.value();
    auto move = [&](const char* key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a).ok(); };
    // Foundation: form succeeds with a scripted candidate; harmony fails; motif left running with a dispatch intent.
    for (auto to : {TaskState::Ready, TaskState::Running})
        if (!move("form@song", to, TaskActor::systemActor()) || !move("harmony@song", to, TaskActor::systemActor())) return "foundation";
    if (!mgtest::produceCandidate(song, sessions, sid, "form@song", "main", 41).ok()) return "form candidate";
    if (!move("form@song", TaskState::Succeeded, TaskActor::systemActor())) return "form done";
    if (!move("harmony@song", TaskState::Failed, TaskActor::systemActor())) return "harmony failed";
    // The person retries harmony (MG-478).
    QueueControls controls(store, sessions, ids, mgtest::StepClock{});
    {
        auto q = readQueue(sessions, sid);
        if (!q.ok()) return "queue";
        if (!controls.retry(sid, "harmony@song", q.value().version, TaskActor::user(), false, "try again").ok()) return "retry";
    }
    // Bass and rhythm in the intro and verse produce scripted candidates and wait for approval.
    for (const char* k : {"bass@s01", "bass@s02", "rhythm@s01"}) {
        if (!move(k, TaskState::Ready, TaskActor::systemActor())) return std::string("ready ") + k;
        const std::string role = sessions.load(sid).value().task(k)->record.role;
        if (!move(k, TaskState::Running, TaskActor::agent(role))) return std::string("running ") + k;
    }
    auto b1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43);
    auto b2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 45);
    auto r1 = mgtest::produceCandidate(song, sessions, sid, "rhythm@s01", "main", 47);
    if (!b1.ok() || !b2.ok() || !r1.ok()) return "section candidates";
    for (const char* k : {"bass@s01", "bass@s02", "rhythm@s01"}) {
        const std::string role = sessions.load(sid).value().task(k)->record.role;
        if (!move(k, TaskState::WaitingApproval, TaskActor::agent(role))) return std::string("waiting ") + k;
    }
    // The person writes into bar 5 (where the bass@s02 candidate writes): the rebase check records a conflict.
    {
        Composition c = person.score();
        Note n;
        n.id = c.allocateId();
        n.start = 4 * mgtest::kModeBar + mgtest::kModeBar / 2;
        n.duration = mgtest::kModeBar / 8;
        n.pitch = 50;
        c.tracks[0].notes.push_back(n);
        if (!person.edit(c, "manual edit in bar 5").ok()) return "manual edit";
        auto head = song.snapshot("main");
        if (!head.ok()) return "head";
        auto rb = rebaseCandidate(song, ids, mgtest::taskId(sessions, sid, "bass@s02"), defaultReadSet("bass", ReadRegion::bars(5, 12)),
                                  IngestScope::bars("bass_specialist", 5, 12, {"Bass"}), b2.value(), head.value(), ws::UtcTime{1700000500000});
        if (!rb.ok() || rb.value().kind != RebaseKind::Conflict) return "conflict";
    }
    // Queue move (chorus rhythm before verse rhythm) and a skip (the review, which nothing depends on).
    {
        auto q = readQueue(sessions, sid);
        if (!q.ok() || !controls.move(sid, "rhythm@s03", QueueMove::Earlier, q.value().version, TaskActor::user()).ok()) return "queue move";
        q = readQueue(sessions, sid);
        if (!q.ok() || !controls.skip(sid, "review@song", q.value().version, TaskActor::user(), "later").ok()) return "skip";
    }
    // Role configuration for the rhythm specialist (local server profile), applied through the MG-461 handoff.
    {
        ai::ProviderProfileRegistry reg;
        if (!reg.add(localProfile()).ok()) return "registry";
        ws::ProviderBudgetLedger ledger(store, ids);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 20;
        if (!ledger.openSession(kBudgetLabel, limits).ok()) return "budget";
        RoleConfigService rc(store, ids, mgtest::StepClock{});
        RoleConfiguration cfg{"rhythm_specialist", localProfile().id, "local-test-model", RoleTaskBudget{2, 1024}, RoleSettings{!roleToolNames("rhythm_specialist").empty()}};
        auto saved = rc.save(cfg, 0, TaskActor::user(), false, reg, ai::ConsentPolicy{}, "local rhythm");
        if (!saved.ok()) return "role config: " + saved.error().code;
        RoleConfigApplier applier(song, sessions, ids, mgtest::StepClock{});
        auto applied = applier.apply(sid, "rhythm_specialist", 1, TaskActor::user(), true, reg, ai::ConsentPolicy{}, kBudgetLabel);
        if (!applied.ok()) return "apply: " + applied.error().code;
    }
    // Two tasks left running at close: motif (dispatch intent recorded) and rhythm@s02.
    if (!move("motif@song", TaskState::Ready, TaskActor::systemActor()) || !move("motif@song", TaskState::Running, TaskActor::systemActor())) return "motif";
    {
        auto v = sessions.load(sid).value();
        if (!sessions.markDispatchIntent(v.task("motif@song")->record.id, v.task("motif@song")->transitionCount()).ok()) return "intent";
    }
    if (!move("rhythm@s02", TaskState::Ready, TaskActor::systemActor()) || !move("rhythm@s02", TaskState::Running, TaskActor::agent("rhythm_specialist")))
        return "rhythm running";
    return {};
}

// Ordered durable history: every event of every task, of the session and of the song (role configurations).
inline std::vector<std::string> history(ws::WorkspaceStore& store, SessionService& sessions, const ws::SessionId& sid) {
    std::vector<std::string> out;
    auto v = sessions.load(sid);
    if (!v.ok()) return {"unreadable: " + v.error().code};
    auto rd = store.read().take();
    std::vector<std::string> subjects{sid.str()};
    for (const auto& t : v.value().tasks) subjects.push_back(t.record.id.str());
    // Song-level records (role configurations, region instructions, plan revisions) use the workspace id as subject.
    subjects.push_back(rd->workspace().take()->id.str());
    for (const auto& s : subjects)
        for (const auto& e : rd->eventsFor(s).take()) out.push_back(s + " | " + e.kind + " | " + e.payload);
    return out;
}

// Durable (key -> state, provider) of the session.
inline std::map<std::string, std::pair<TaskState, std::string>> durableTasks(SessionService& sessions, const ws::SessionId& sid) {
    std::map<std::string, std::pair<TaskState, std::string>> m;
    for (const auto& t : sessions.load(sid).value().tasks) m[t.key] = {t.state, t.record.providerProfile};
    return m;
}

}  // namespace mgviz
