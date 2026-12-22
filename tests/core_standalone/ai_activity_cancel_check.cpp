// MG-2583 backlog.r8_310.ac01 (mg_core only; scripted records, nothing is sent). Additions to the MG-595 AI activity
// (specs/2583-mg-2583-extends-mg-595-ai-activity-view-privacy-provider-consent-or): a cancelled running song stays in the
// view as cancelled with its cancel time and "no provider request was recorded after the cancel"; its task can no longer
// be marked as about to send; a request by its roles sent after the cancel is counted ("1 provider request by its roles
// was recorded"), one reserved but never sent is not; only the 5 newest cancelled sessions are listed and the rest are
// counted; after a restart an attempt whose usage and cost were never recorded is named unknown, never zero; building
// writes nothing; and the planted MG-595 behaviour (cancelled sessions dropped) fails the acceptance predicate.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/ai_activity.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/provider_budget.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define AC_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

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

bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

// The acceptance: the cancelled session is listed as cancelled and says what was sent after the cancel.
bool showsCancelled(const AiActivity& a, const std::string& session, std::size_t after) {
    for (const auto& c : a.cancelled)
        if (c.session == session && c.requestsAfter == after && has(c.text(), "cancelled at ") &&
            has(a.text(), after == 0 ? "no provider request was recorded after the cancel" : "recorded after the cancel"))
            return true;
    return false;
}

// The MG-595 behaviour before this feature: cancelled sessions are not shown.
AiActivity mg595(AiActivity a) {
    a.cancelled.clear();
    a.earlierCancelled = 0;
    return a;
}

Result<ProviderAttemptRecord> reserveAt(World& w, std::int64_t ms, const std::string& role, std::optional<std::int64_t> cost) {
    ProviderBudgetLedger ledger(w.store, w.ids, [ms] { return UtcTime{ms}; });
    ReservationRequest r;
    r.sessionLabel = "song";
    r.role = role;
    r.providerProfile = "pp_0011223344556677";
    r.model = "mock-model";
    r.inputTokens = 100;
    r.outputTokens = 200;
    r.costMicros = cost;
    return ledger.reserve(r);
}

std::string cancelledRunningSong() {
    World w;
    GuidedMode guided(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(*w.sessions, SessionMode::Guided, "main").take();
    AC_CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    auto move = [&](const std::string& key, TaskState to) {
        return mgtest::moveTask(*w.sessions, sid, key, to, TaskActor::systemActor(),
                                [&](const TaskId& t, TaskState from, std::uint32_t n, TaskState dest, const TaskActor& a) -> Status {
                                    auto r = guided.transition(t, from, n, dest, a, "fixture");
                                    return r.ok() ? okStatus() : Status(r.error());
                                });
    };
    AC_CHECK(move("harmony@song", TaskState::Ready).ok() && move("harmony@song", TaskState::Running).ok());
    const auto running = w.sessions->load(sid).value();
    const SessionTaskView* harmony = running.task("harmony@song");
    AC_CHECK(harmony && harmony->state == TaskState::Running);
    const std::string role = harmony->record.role;
    const TaskId tid = harmony->record.id;

    ProviderBudgetLedger ledger(w.store, w.ids, [] { return UtcTime{1600000000000}; });
    BudgetLimitValues limits;
    limits.maxRequests = 10;
    limits.currency = "USD";
    AC_CHECK(ledger.openSession("song", limits).ok());
    // A request sent before the cancel (counted in the cost, not "after the cancel").
    auto before = reserveAt(w, 1600000000000, role, 500);
    AC_CHECK(before.ok() && ledger.markDispatched(before->id).ok());
    AC_CHECK(ledger.settle(before->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());

    // The person cancels the running song.
    AC_CHECK(w.sessions->cancel(sid, TaskActor::user(), "stop this song").ok());
    // Its task cannot be marked as about to send afterwards.
    const auto after = w.sessions->load(sid).value();
    AC_CHECK(!w.sessions->markDispatchIntent(tid, after.task(tid)->transitionCount()).ok());
    // A reservation made after the cancel but never sent is not a request.
    auto unsent = reserveAt(w, 1900000000000, role, 400);
    AC_CHECK(unsent.ok());

    const std::size_t events = w.events();
    auto built = buildAiActivity(*w.song, *w.sessions, {"song"});
    AC_CHECK(built.ok());
    AC_CHECK(w.events() == events);  // building writes nothing
    const AiActivity& a = built.value();
    AC_CHECK(a.sessions.empty() && a.now.empty());
    AC_CHECK(a.cancelled.size() == 1 && a.earlierCancelled == 0);
    AC_CHECK(showsCancelled(a, sid.str(), 0));
    AC_CHECK(a.cancelled[0].link.kind == ActivityLinkKind::Session && a.cancelled[0].link.id == sid.str());
    AC_CHECK(has(a.cancelled[0].text(), "guided, cancelled at "));
    AC_CHECK(has(a.text(), "Recently cancelled:\n"));
    AC_CHECK(!a.empty());
    // Planted: the MG-595 behaviour hides the cancelled song, so the ask fails.
    AC_CHECK(!showsCancelled(mg595(a), sid.str(), 0));

    // A request by its roles sent after the cancel (planted record) is counted and said.
    auto late = reserveAt(w, 1900000000000, role, 400);
    AC_CHECK(late.ok() && ledger.markDispatched(late->id).ok());
    auto again = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
    AC_CHECK(showsCancelled(again, sid.str(), 1));
    AC_CHECK(has(again.text(), "1 provider request by its roles was recorded after the cancel"));
    AC_CHECK(!has(again.text(), "no provider request was recorded after the cancel"));
    return {};
}

std::string manyCancelled() {
    World w;
    std::vector<SessionId> ids;
    for (int i = 0; i < 7; ++i) {
        auto sid = mgtest::createModeSession(*w.sessions, SessionMode::Guided, "main");
        AC_CHECK(sid.ok());
        AC_CHECK(w.sessions->cancel(sid.value(), TaskActor::user(), "no").ok());
        ids.push_back(sid.value());
    }
    auto a = buildAiActivity(*w.song, *w.sessions).take();
    AC_CHECK(a.cancelled.size() == kMaxListedCancelled && a.earlierCancelled == 2);
    AC_CHECK(a.cancelled.front().session == ids.back().str());  // newest first
    AC_CHECK(has(a.text(), "  2 earlier cancelled sessions\n"));
    AC_CHECK(a.summary() == "nothing running");
    // No cancelled session: the section says none.
    World empty;
    (void)mgtest::createModeSession(*empty.sessions, SessionMode::Guided, "main").take();
    AC_CHECK(has(buildAiActivity(*empty.song, *empty.sessions).take().text(), "Recently cancelled:\n  none\n"));
    return {};
}

std::string unknownAfterRestart() {
    World w;
    ProviderBudgetLedger ledger(w.store, w.ids);
    BudgetLimitValues limits;
    limits.maxRequests = 10;
    limits.currency = "USD";
    AC_CHECK(ledger.openSession("song", limits).ok());
    auto a1 = reserveAt(w, 1700000000000, "harmony_specialist", std::nullopt);
    AC_CHECK(a1.ok() && ledger.markDispatched(a1->id).ok());
    // The program stopped here: usage and cost were never recorded. After the restart:
    AC_CHECK(ledger.recoverInterrupted().ok());
    auto a = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
    AC_CHECK(a.cost && a.cost->uncertainAttempts == 1);
    AC_CHECK(a.cost->unknownCostAttempts == 1 && a.cost->unknownUsageAttempts == 1 && a.cost->knownCostAttempts == 0);
    const std::string t = a.cost->text();
    AC_CHECK(has(t, "Unknown: cost of 1 attempt, token use of 1 attempt; they are not counted as zero."));
    AC_CHECK(has(t, "The cost is unknown."));
    // With a known cost beside it, the total stays a labelled lower bound and is not called unknown.
    auto a2 = reserveAt(w, 1700000001000, "harmony_specialist", 500);
    AC_CHECK(a2.ok() && ledger.markDispatched(a2->id).ok());
    AC_CHECK(ledger.settle(a2->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());
    auto b = buildAiActivity(*w.song, *w.sessions, {"song"}).take();
    AC_CHECK(b.cost && b.cost->knownCostAttempts == 1);
    AC_CHECK(has(b.cost->text(), "lower bound") && has(b.cost->text(), "Unknown: cost of 1 attempt") && !has(b.cost->text(), "The cost is unknown."));
    return {};
}

}  // namespace

MG_TEST_MAIN(ai_activity_cancel_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {
        {"cancelled running song", cancelledRunningSong},
        {"many cancelled sessions", manyCancelled},
        {"unknown after restart", unknownAfterRestart},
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
        std::printf("ai_activity_cancel_check: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("ai_activity_cancel_check: OK\n");
    return 0;
}
