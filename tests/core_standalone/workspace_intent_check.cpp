// Qt-free request intent journal check (MG-340): links only mg_core, runs in every preset including core-only.
// On the memory reference store: an intent (attempt + journal entry + event) is committed before anything can be sent;
// the stand-in sender is called only with a permit from a committed dispatch mark and exactly once per attempt; every
// refusal (bad digest, negative reservation, missing task, read-only store, injected commit failure, failed save
// tracker, budget limit, non-intent attempt) leaves the sender uncalled; a sender failure after the mark leaves the
// attempt dispatched; budget usage follows the per-state counting rules.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

const std::string kDigest(64, 'a');

struct World {
    MemoryWorkspaceStore store;
    TaskId task;
    SessionId session;
};

void setup(World& w) {
    auto svc = WorkspaceService::create(w.store, "intent").value();
    auto head = svc.snapshot("main").value();
    IdGenerator& ids = processIdGenerator();
    auto tx = std::move(w.store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Autonomous, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{ids.next<IdKind::Task>().value(), s.id, "lead", "", head.revision.id, "[]", "[]", "claude-default", 1, 3,
                    TaskStatus::Queued, "", t, t};
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    (void)tx->commit();
    w.task = task.id;
    w.session = s.id;
}

IntentInput intent(const World& w, std::int64_t reserve = 1000) {
    IntentInput in;
    in.task = w.task;
    in.reserveMicros = reserve;
    in.requestDigest = kDigest;
    return in;
}

int checkIntentBeforeSend() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    int sends = 0;
    std::vector<std::string> sentDigests;
    auto sender = [&](const DispatchPermit& p) {
        ++sends;
        sentDigests.push_back(p.requestDigest());
        // At send time the dispatch mark is already committed and visible to any reader.
        auto a = w.store.read().value()->attempt(p.attempt()).value();
        if (!a || a->state != DispatchState::Dispatched) return mg::Status::fail("test.order", "sender ran before the mark committed");
        return mg::okStatus();
    };
    auto in = j.recordIntent(intent(w));
    CHECK(in.ok() && in->sessionCountedMicros == 1000);
    {
        auto rd = std::move(w.store.read()).take();
        auto a = rd->attempt(in->attempt).value();
        CHECK(a && a->state == DispatchState::Intent && a->reservedBudgetMicros == 1000 && a->task == w.task);
        auto e = rd->journalEntry(in->attempt).value();
        CHECK(e && e->billable && e->requestDigest == kDigest && !e->dispatchedAt && e->responseState == ResponseState::None);
        auto ev = rd->events(1).value();
        CHECK(ev.size() == 1 && ev[0].kind == "attempt.intent" && ev[0].subject == in->attempt.str());
    }
    CHECK(j.dispatch(in->attempt, sender).ok());
    CHECK(sends == 1 && sentDigests[0] == kDigest);
    {
        auto e = w.store.read().value()->journalEntry(in->attempt).value();
        CHECK(e && e->dispatchedAt);
    }
    // No duplicate dispatch of the same attempt.
    CHECK(CODE(j.dispatch(in->attempt, sender), "ws.journal.state"));
    CHECK(CODE(j.beginDispatch(in->attempt), "ws.journal.state"));
    CHECK(sends == 1);
    // Unknown attempt.
    CHECK(CODE(j.dispatch(processIdGenerator().next<IdKind::Attempt>().value(), sender), "ws.journal.not_found"));
    CHECK(sends == 1);
    // A sender failure after the mark leaves the attempt dispatched (outcome unknown).
    auto in2 = j.recordIntent(intent(w));
    CHECK(in2.ok());
    auto failing = [&](const DispatchPermit&) { return mg::Status::fail("provider.timeout", "no response"); };
    CHECK(CODE(j.dispatch(in2->attempt, failing), "provider.timeout"));
    CHECK(w.store.read().value()->attempt(in2->attempt).value()->state == DispatchState::Dispatched);
    return 0;
}

int checkRefusalsNeverSend() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    int sends = 0;
    auto sender = [&](const DispatchPermit&) { ++sends; return mg::okStatus(); };
    auto bad = intent(w);
    bad.requestDigest = "ABC";
    CHECK(CODE(j.recordIntent(bad), "ws.journal.invalid"));
    bad = intent(w);
    bad.requestDigest = std::string(64, 'G');
    CHECK(CODE(j.recordIntent(bad), "ws.journal.invalid"));
    CHECK(CODE(j.recordIntent(intent(w, -1)), "ws.journal.invalid"));
    auto missing = intent(w);
    missing.task = processIdGenerator().next<IdKind::Task>().value();
    CHECK(CODE(j.recordIntent(missing), "ws.journal.not_found"));
    auto selfRetry = intent(w);
    selfRetry.retryOf = processIdGenerator().next<IdKind::Attempt>().value();
    CHECK(CODE(j.recordIntent(selfRetry), "ws.journal.not_found"));
    w.store.setReadOnly(true);
    CHECK(CODE(j.recordIntent(intent(w)), "ws.service.read_only"));
    w.store.setReadOnly(false);
    w.store.failNextCommitForTest();
    CHECK(CODE(j.recordIntent(intent(w)), "ws.store.io"));
    CHECK(w.store.read().value()->attempts(std::nullopt, 100).value().empty());
    // Persistence failure pauses intents.
    SaveTracker tracker;
    j.setSaveTracker(&tracker);
    tracker.failed({"ws.store.disk_full", "disk full"});
    CHECK(CODE(j.recordIntent(intent(w)), "ws.journal.persistence"));
    tracker.committed();
    auto ok = j.recordIntent(intent(w));
    CHECK(ok.ok());
    j.setSaveTracker(nullptr);
    // An injected failure of the dispatch mark never reaches the sender.
    w.store.failNextCommitForTest();
    CHECK(CODE(j.dispatch(ok->attempt, sender), "ws.store.io"));
    CHECK(sends == 0);
    CHECK(w.store.read().value()->attempt(ok->attempt).value()->state == DispatchState::Intent);
    CHECK(j.dispatch(ok->attempt, sender).ok() && sends == 1);
    return 0;
}

int checkBudget() {
    World w;
    setup(w);
    RequestJournal j(w.store);
    auto noop = [](const DispatchPermit&) { return mg::okStatus(); };
    auto lim = [&](std::int64_t reserve) {
        auto in = intent(w, reserve);
        in.budgetLimitMicros = 10000;
        return j.recordIntent(in);
    };
    auto a = lim(4000);  // intent: counts 4000
    auto b = lim(3000);  // dispatched then completed with known cost 1000
    auto c = lim(2000);  // dispatched then recovered as uncertain: counts 2000
    CHECK(a.ok() && b.ok() && c.ok() && c->sessionCountedMicros == 9000);
    CHECK(CODE(lim(1500), "ws.journal.budget"));
    CHECK(j.dispatch(b->attempt, noop).ok() && j.dispatch(c->attempt, noop).ok());
    {
        auto tx = std::move(w.store.write()).take();
        CHECK(tx->transitionAttempt(b->attempt, DispatchState::Dispatched, DispatchState::Completed, Usage{true, 10, 20, 1000}, std::nullopt,
                                    utcNow())
                  .ok());
        CHECK(tx->commit().ok());
    }
    CHECK(j.recover().ok());
    auto u = j.budgetUsage(w.session);
    CHECK(u.ok() && u->attempts == 3 && u->countedMicros == 4000 + 1000 + 2000 && u->knownSpentMicros == 1000);
    CHECK(u->reservedOpenMicros == 4000 + 2000);
    CHECK(lim(3000).ok());          // 7000 + 3000 = 10000: allowed
    CHECK(CODE(lim(1), "ws.journal.budget"));
    // Pure counting rules.
    AttemptRecord r;
    r.reservedBudgetMicros = 500;
    JournalEntry never;
    JournalEntry sent;
    sent.dispatchedAt = utcNow();
    r.state = DispatchState::Cancelled;
    CHECK(countedMicros(r, never) == 0 && countedMicros(r, sent) == 500);
    r.state = DispatchState::Failed;
    CHECK(countedMicros(r, sent) == 500);
    r.usage = Usage{true, 1, 1, 70};
    CHECK(countedMicros(r, sent) == 70);
    r.state = DispatchState::Uncertain;
    CHECK(countedMicros(r, sent) == 500);
    CHECK(responseStateName(ResponseState::Incomplete) == "incomplete" && resolutionFromName("abandon") == Resolution::Abandon);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_intent_core_check) {
    try {
        if (checkIntentBeforeSend()) return 1;
        if (checkRefusalsNeverSend()) return 1;
        if (checkBudget()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "workspace_intent_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_intent_check: OK\n");
    return 0;
}
