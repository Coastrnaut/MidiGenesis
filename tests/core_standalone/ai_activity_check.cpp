// Qt-free MG-595 AI activity check: links only mg_core, runs in every preset including core-only. Over the 20-bar mode
// fixture (memory store): an empty song reads "idle"; a guided session with the plan approved, one task running, one
// finished and one candidate waiting approval gives exactly those rows and counts ("N of M tasks finished", never a
// percentage or an estimate), the approval equals the MG-454 inbox item, an uncertain provider attempt and a known and
// an unknown cost in the MG-485 ledger give a lower-bound estimate line that names the unknown, a contextual action
// without an outcome is listed, every row carries its link, closed sessions are not "now", and building writes nothing.
// Scripted records only: nothing is sent to any provider.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/ai_activity.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define AA_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    World() {
        song.emplace(WorkspaceService::create(store, "activity", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        (void)person.edit(mgtest::modeSong(), "seed");
        sessions.emplace(store, ids, mgtest::StepClock{});
    }
    std::size_t events() { return store.read().value()->events(100000).value().size(); }
};

bool noPercentOrEstimate(const std::string& s) {
    return s.find('%') == std::string::npos && s.find("remaining time") == std::string::npos && s.find("ETA") == std::string::npos &&
           s.find("minutes left") == std::string::npos;
}

std::string emptySong() {
    World w;
    auto a = buildAiActivity(*w.song, *w.sessions);
    AA_CHECK(a.ok());
    AA_CHECK(a.value().empty());
    AA_CHECK(a.value().summary() == "idle");
    AA_CHECK(a.value().text() == "No AI work is recorded for this song.");
    AA_CHECK(!a.value().cost.has_value());
    return {};
}

std::string sessionActivity() {
    World w;
    GuidedMode guided(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(*w.sessions, SessionMode::Guided, "main").take();
    AA_CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    auto move = [&](const std::string& key, TaskState to) {
        return mgtest::moveTask(*w.sessions, sid, key, to, TaskActor::systemActor(),
                                [&](const TaskId& t, TaskState from, std::uint32_t n, TaskState dest, const TaskActor& a) -> Status {
                                    auto r = guided.transition(t, from, n, dest, a, "fixture");
                                    return r.ok() ? okStatus() : Status(r.error());
                                });
    };
    // form@song finished, harmony@song running, bass@s02 running with a candidate held for approval.
    AA_CHECK(move("form@song", TaskState::Ready).ok() && move("form@song", TaskState::Running).ok() && move("form@song", TaskState::Succeeded).ok());
    AA_CHECK(move("harmony@song", TaskState::Ready).ok() && move("harmony@song", TaskState::Running).ok());
    AA_CHECK(move("bass@s02", TaskState::Ready).ok() && move("bass@s02", TaskState::Running).ok());
    auto cand = mgtest::produceCandidate(*w.song, *w.sessions, sid, "bass@s02", "main");
    AA_CHECK(cand.ok());
    ApprovalInboxActions inbox(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    AA_CHECK(inbox.stageResult(sid, cand.value().recordHash).ok());

    // Provider ledger: one completed attempt with a known cost, one with unknown cost, one uncertain.
    ProviderBudgetLedger ledger(w.store, w.ids);
    BudgetLimitValues limits;
    limits.maxRequests = 10;
    limits.currency = "USD";
    AA_CHECK(ledger.openSession("song", limits).ok());
    auto reserve = [&](std::optional<std::int64_t> cost) {
        ReservationRequest r;
        r.sessionLabel = "song";
        r.role = "harmony_specialist";
        r.providerProfile = "pp_0011223344556677";
        r.model = "mock-model";
        r.inputTokens = 100;
        r.outputTokens = 200;
        r.costMicros = cost;
        return ledger.reserve(r);
    };
    auto a1 = reserve(500);
    AA_CHECK(a1.ok() && ledger.markDispatched(a1->id).ok());
    AA_CHECK(ledger.settle(a1->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());
    auto a2 = reserve(std::nullopt);
    AA_CHECK(a2.ok() && ledger.markDispatched(a2->id).ok());
    AA_CHECK(ledger.settle(a2->id, Settlement{SettleOutcome::Completed, true, 50, 60, std::nullopt, ""}).ok());

    const std::size_t before = w.events();
    auto built = buildAiActivity(*w.song, *w.sessions, {"song"});
    AA_CHECK(built.ok());
    AA_CHECK(w.events() == before);  // building writes nothing
    const AiActivity& a = built.value();
    AA_CHECK(a.now.size() == 1);  // harmony@song runs; bass@s02 waits for approval
    for (const auto& t : a.now) {
        AA_CHECK(t.state == "running");
        AA_CHECK(t.link.kind == ActivityLinkKind::Task && !t.link.id.empty() && t.link.session == sid.str());
        AA_CHECK(!t.provider.empty() && !t.model.empty());
    }
    AA_CHECK(a.sessions.size() == 1);
    const auto& s = a.sessions[0];
    const std::size_t total = mgtest::modePlan().tasks().size();
    AA_CHECK(s.total == total);
    AA_CHECK(s.finished == 1 && s.running == 1 && s.waiting == 1 && s.queued == total - 3);
    AA_CHECK(s.progressText().rfind("1 of " + std::to_string(total) + " tasks finished", 0) == 0);
    AA_CHECK(noPercentOrEstimate(s.text()));
    AA_CHECK(s.waitingResults == 1);
    AA_CHECK(s.link.kind == ActivityLinkKind::Session && s.link.id == sid.str());
    auto direct = buildApprovalInbox(*w.song, *w.sessions).take();
    AA_CHECK(a.approvals.size() == direct.items.size());
    bool found = false;
    for (const auto& x : a.approvals)
        if (x.link.kind == ActivityLinkKind::Approval && x.link.id == cand.value().recordHash) found = true;
    AA_CHECK(found);
    AA_CHECK(a.cost.has_value());
    AA_CHECK(a.cost->label == "song" && a.cost->budgetExists && a.cost->attempts == 2 && a.cost->unknownCostAttempts == 1);
    AA_CHECK(a.cost->text().find("estimate") != std::string::npos);
    AA_CHECK(a.cost->text().find("lower bound") != std::string::npos);
    AA_CHECK(a.cost->link.kind == ActivityLinkKind::Cost && a.cost->link.id == "song");
    AA_CHECK(a.summary() == "1 working, 1 to approve");
    AA_CHECK(noPercentOrEstimate(a.text()));

    // An uncertain attempt (process died after dispatch) is counted, never shown as settled.
    auto a3 = reserve(400);
    AA_CHECK(a3.ok() && ledger.markDispatched(a3->id).ok());
    AA_CHECK(ledger.recoverInterrupted().ok());
    auto again = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
    AA_CHECK(again.cost && again.cost->uncertainAttempts == 1);
    AA_CHECK(again.cost->text().find("1 uncertain") != std::string::npos);

    // A second open session whose only task is finished is counted, not listed.
    {
        TaskGraph one;
        PlannedTask t;
        t.key = "form@song";
        t.kind = TaskKind::Form;
        t.region = TaskRegion::wholeSong();
        t.role = std::string(roleForTaskKind(TaskKind::Form));
        AA_CHECK(one.addTask(t).ok());
        DurableSessionConfig cfg;
        cfg.branch = "main";
        cfg.brief = "One finished task";
        auto s2 = w.sessions->create(cfg, one, TaskActor::user());
        AA_CHECK(s2.ok());
        const auto sid2 = s2.value().record.id;
        GuidedMode g2(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
        AA_CHECK(g2.decidePlan(sid2, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
        const auto tid = s2.value().tasks.front().record.id;
        AA_CHECK(g2.transition(tid, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "f").ok());
        AA_CHECK(g2.transition(tid, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "f").ok());
        AA_CHECK(g2.transition(tid, TaskState::Running, 2, TaskState::Succeeded, TaskActor::systemActor(), "f").ok());
        auto settled = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
        AA_CHECK(settled.sessions.size() == 1 && settled.settledSessions == 1);
        AA_CHECK(settled.text().find("1 other open session has every task finished") != std::string::npos);
    }

    // A cancelled session is no longer "now".
    AA_CHECK(w.sessions->cancel(sid, TaskActor::user(), "done for today").ok());
    auto closed = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
    AA_CHECK(closed.now.empty() && closed.sessions.empty());
    return {};
}

std::string actionsNeedingAttention() {
    World w;
    ContextActionService svc(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    ContextActionRequest r;
    r.action = ContextActionKind::Regenerate;
    r.target = ContextTargetKind::Track;
    r.context.activeTrack = w.song->snapshot("main").value().envelope.score.tracks[0].id;
    r.seed = 3;
    auto p = svc.preview("main", r, false).take();
    auto v = svc.create("main", r, p.digest, TaskActor::user());
    AA_CHECK(v.ok() && v.value().state == ContextActionState::Stored);
    // Stored actions need no attention (their candidate is an approval); an uncertain copy does.
    std::string payload;
    for (const auto& e : w.store.read().value()->events(100000).value())
        if (e.kind == kContextActionEvent) payload = e.payload;
    auto tx = w.store.write().take();
    const auto id = w.ids.next<IdKind::Event>().take();
    (void)tx->appendEvent(EventRecord{id, kContextActionEvent, w.song->info().id.str(), payload, UtcTime{1800000000000}});
    Json d = Json::object();
    d["schema"] = Json(kContextDispatchSchema);
    d["action"] = Json(id.str());
    d["payloadHash"] = Json(std::string(64, 'b'));
    (void)tx->appendEvent(EventRecord{w.ids.next<IdKind::Event>().take(), kContextDispatchEvent, w.song->info().id.str(), d.dump(), UtcTime{1800000001000}});
    (void)tx->commit();
    auto a = buildAiActivity(*w.song, *w.sessions).take();
    AA_CHECK(a.actions.size() == 1);
    AA_CHECK(a.actions[0].state == "uncertain" && a.actions[0].link.kind == ActivityLinkKind::Action && a.actions[0].link.id == id.str());
    AA_CHECK(a.actions[0].stateText.find("never resent") != std::string::npos);
    AA_CHECK(a.approvals.size() == 1);  // the stored action's candidate waits
    AA_CHECK(a.summary().find("1 to approve") != std::string::npos && a.summary().find("1 uncertain") != std::string::npos);
    return {};
}

}  // namespace

MG_TEST_MAIN(ai_activity_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"empty song", emptySong},
        {"session activity", sessionActivity},
        {"contextual actions needing attention", actionsNeedingAttention},
    };
    int failed = 0;
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        if (!err.empty()) ++failed;
    }
    if (failed) {
        std::printf("ai_activity_check: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("ai_activity_check: OK\n");
    return 0;
}
