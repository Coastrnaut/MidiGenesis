// Qt-free provider budget ledger check (MG-485): links only mg_core, runs in every preset including core-only.
// In-memory workspace store + MG-324 writer queue: 8 threads racing 4x the allowed reservations admit exactly the
// limit; a role limit binds before the session limit; an unknown cost is refused under a cost limit; the charging
// table; overrun; double settlement; recovery of interrupted attempts; read-only and failed-commit refusals send
// nothing; the PersistentBudgetProvider decorator calls its (counting mock) provider only after a durable reservation.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <exception>
#include <thread>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

BudgetLimitValues limits(std::int64_t requests, std::int64_t in = 0, std::int64_t out = 0, std::int64_t cost = 0) {
    BudgetLimitValues l;
    l.maxRequests = requests;
    l.maxInputTokens = in;
    l.maxOutputTokens = out;
    l.maxCostMicros = cost;
    return l;
}

ReservationRequest request(std::string label, std::string role, std::int64_t in = 100, std::int64_t out = 50,
                           std::optional<std::int64_t> cost = 1000) {
    ReservationRequest r;
    r.sessionLabel = std::move(label);
    r.role = std::move(role);
    r.providerProfile = "prof_claude_main";
    r.model = "model-under-test";
    r.inputTokens = in;
    r.outputTokens = out;
    r.costMicros = cost;
    return r;
}

std::shared_ptr<MemoryWorkspaceStore> newStore() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    if (!WorkspaceService::create(*mem, "budget").ok()) return nullptr;
    return mem;
}

// FR-002/FR-003, SC-001: racing reservations through the writer queue never exceed the session limit.
int checkConcurrentSessionLimit() {
    auto mem = newStore();
    CHECK(mem);
    constexpr int kLimit = 25, kThreads = 8, kPerThread = kLimit * 4 / kThreads + 1;
    ProviderBudgetLedger setup(*mem);
    CHECK(setup.openSession("song-a", limits(kLimit)).ok());
    auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
    CHECK(q.ok());
    QueuedBudgetPort port(*q.value());
    std::atomic<int> admitted{0}, exceeded{0}, other{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < kPerThread; ++i) {
                auto r = port.reserve(request("song-a", t % 2 ? "melody" : "harmony"));
                if (r.ok()) {
                    ++admitted;
                    if (i % 3 == 0) (void)port.settle(r->id, Settlement{SettleOutcome::Completed, true, 80, 40, 900, ""});
                } else if (r.error().code == "ws.budget.exceeded") {
                    ++exceeded;
                } else {
                    ++other;
                }
            }
        });
    for (auto& th : threads) th.join();
    q.value()->stop();
    CHECK(other == 0);
    CHECK(admitted == kLimit);
    CHECK(exceeded == kThreads * kPerThread - kLimit);
    auto u = setup.usage("song-a");
    CHECK(u.ok());
    CHECK(u->requests == kLimit);
    CHECK(u->attempts == kLimit);  // refused reservations store nothing
    std::printf("concurrency: %d threads, %d tries, %d admitted (limit %d)\n", kThreads, kThreads * kPerThread, admitted.load(), kLimit);
    return 0;
}

// US1-2: the role limit binds; other roles keep using the session budget. Token and cost limits are inequalities over
// charges plus open reservations.
int checkRoleAndDimensions() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("s", limits(10, 1000, 0, 5000)).ok());
    CHECK(l.setRoleBudget("s", "arranger", limits(2)).ok());
    auto dup = l.setRoleBudget("s", "arranger", limits(3));
    CHECK(!dup.ok() && dup.error().code == "ws.budget.exists");
    CHECK(l.reserve(request("s", "arranger")).ok());
    CHECK(l.reserve(request("s", "arranger")).ok());
    auto third = l.reserve(request("s", "arranger"));
    CHECK(!third.ok() && third.error().code == "ws.budget.exceeded");
    CHECK(third.error().message.find("role") != std::string::npos);
    CHECK(l.reserve(request("s", "melody")).ok());  // other role: session still has room
    // Input tokens: 3 x 100 used; a 701-token reservation would cross 1000.
    auto big = l.reserve(request("s", "melody", 701));
    CHECK(!big.ok() && big.error().code == "ws.budget.exceeded" && big.error().message.find("input_tokens") != std::string::npos);
    CHECK(l.reserve(request("s", "melody", 700, 1, 1000)).ok());  // exactly at the limit is allowed
    // Cost: 4 x 1000 = 4000 reserved; 1001 more crosses 5000.
    auto pricey = l.reserve(request("s", "melody", 0, 1, 1001));
    CHECK(!pricey.ok() && pricey.error().message.find("cost") != std::string::npos);
    // Unknown cost under a cost limit is refused, never treated as zero.
    auto unknown = l.reserve(request("s", "melody", 0, 1, std::nullopt));
    CHECK(!unknown.ok() && unknown.error().code == "ws.budget.cost_unknown");
    auto ru = l.usage("s", "arranger");
    CHECK(ru.ok() && ru->requests == 2);
    // Without a cost limit an unknown cost is admitted and counted as unknown.
    CHECK(l.openSession("free", limits(0)).ok());
    CHECK(l.reserve(request("free", "melody", 10, 10, std::nullopt)).ok());
    auto fu = l.usage("free");
    CHECK(fu.ok() && fu->unknownCostAttempts == 1 && fu->knownCostMicros == 0);
    // Unknown session, bad limits, bad text.
    auto none = l.reserve(request("nope", "melody"));
    CHECK(!none.ok() && none.error().code == "ws.budget.no_session");
    auto neg = l.openSession("neg", limits(-1));
    CHECK(!neg.ok() && neg.error().code == "ws.budget.limits");
    auto mail = l.reserve(request("s", "someone@example.invalid"));
    CHECK(!mail.ok() && mail.error().code == "ws.budget.text");
    auto path = l.openSession("C:\\Users\\x", limits(1));
    CHECK(!path.ok() && path.error().code == "ws.budget.label");
    return 0;
}

// FR-005/FR-006, US3: charging table, overrun, double settlement.
int checkSettlement() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("s", limits(0, 1000, 0, 0)).ok());
    // Completed with usage below the reservation: actual charged, difference released.
    auto a = l.reserve(request("s", "r", 400, 50, 1000));
    CHECK(a.ok());
    CHECK(l.markDispatched(a->id).ok());
    auto settled = l.settle(a->id, Settlement{SettleOutcome::Completed, true, 120, 30, 300, ""});
    CHECK(settled.ok() && settled->state == AttemptState::Completed && !settled->overrun);
    auto again = l.settle(a->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "x"});
    CHECK(!again.ok() && again.error().code == "ws.budget.state");
    auto u = l.usage("s");
    CHECK(u.ok() && u->inputTokens == 120 && u->outputTokens == 30 && u->knownCostMicros == 300 && u->requests == 1);
    // Failed before sending: released entirely.
    auto b = l.reserve(request("s", "r", 400, 50, 1000));
    CHECK(b.ok());
    CHECK(l.settle(b->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "consent.denied"}).ok());
    u = l.usage("s");
    CHECK(u.ok() && u->requests == 1 && u->inputTokens == 120);
    // Failed after sending without usage: charged at the reservation.
    auto c = l.reserve(request("s", "r", 300, 50, 1000));
    CHECK(c.ok() && l.markDispatched(c->id).ok());
    CHECK(l.settle(c->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "net.timeout"}).ok());
    u = l.usage("s");
    CHECK(u.ok() && u->requests == 2 && u->inputTokens == 420 && u->knownCostMicros == 1300);
    // Cancelled before dispatch releases; after dispatch it stays charged.
    auto d = l.reserve(request("s", "r", 10, 10, 10));
    CHECK(d.ok() && l.settle(d->id, Settlement{SettleOutcome::Cancelled, false, 0, 0, std::nullopt, "cancelled"}).ok());
    auto e = l.reserve(request("s", "r", 10, 10, 10));
    CHECK(e.ok() && l.markDispatched(e->id).ok());
    CHECK(l.settle(e->id, Settlement{SettleOutcome::Cancelled, false, 0, 0, std::nullopt, "cancelled"}).ok());
    u = l.usage("s");
    CHECK(u.ok() && u->requests == 3 && u->inputTokens == 430);
    // Overrun: reported usage above the reservation is charged and flagged; the exhausted limit refuses the next one.
    auto f = l.reserve(request("s", "r", 100, 10, 10));
    CHECK(f.ok() && l.markDispatched(f->id).ok());
    auto over = l.settle(f->id, Settlement{SettleOutcome::Completed, true, 600, 10, 10, ""});
    CHECK(over.ok() && over->overrun);
    u = l.usage("s");
    CHECK(u.ok() && u->inputTokens == 1030 && u->overruns == 1);
    auto next = l.reserve(request("s", "r", 0, 1, 1));
    CHECK(!next.ok() && next.error().code == "ws.budget.exceeded");
    // Usage and state validation.
    auto g = l.reserve(request("s2-missing", "r"));
    CHECK(!g.ok());
    auto unknownAttempt = l.settle(ProviderAttemptId(processIdGenerator().next<IdKind::ProviderAttempt>().value()),
                                   Settlement{SettleOutcome::Completed, false, 0, 0, std::nullopt, ""});
    CHECK(!unknownAttempt.ok() && unknownAttempt.error().code == "ws.budget.attempt");
    return 0;
}

// FR-007: recovery marks open attempts uncertain and keeps them charged; sends nothing.
int checkRecovery() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("s", limits(3)).ok());
    auto a = l.reserve(request("s", "r"));
    auto b = l.reserve(request("s", "r"));
    CHECK(a.ok() && b.ok() && l.markDispatched(b->id).ok());
    auto n = l.recoverInterrupted();
    CHECK(n.ok() && n.value() == 2);
    auto u = l.usage("s");
    CHECK(u.ok() && u->uncertainAttempts == 2 && u->openAttempts == 0 && u->requests == 2 && u->inputTokens == 200);
    auto late = l.settle(a->id, Settlement{SettleOutcome::Completed, true, 1, 1, 1, ""});
    CHECK(!late.ok() && late.error().code == "ws.budget.state");
    auto again = l.recoverInterrupted();
    CHECK(again.ok() && again.value() == 0);
    return 0;
}

class CountingProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:counting"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        if (fail) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::ServerError, "http.500", "mock failure", 500));
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.providerName = name();
        r.isMock = true;
        r.usage.inputTokens = 20;
        r.usage.outputTokens = 10;
        r.usage.reported = report;
        return r;
    }
    int calls = 0;
    bool fail = false;
    bool report = true;
};

ai::StructuredRequest smallRequest() {
    ai::StructuredRequest r;
    r.model = "model-under-test";
    r.system = "system";
    r.turns.push_back(ai::ChatTurn{"user", "compose eight bars", {}, {}});
    r.maxTokens = 64;
    return r;
}

// MG-1134 FR-026: an answer with reported usage was sent, also when its failure looks like one from before the send.
int checkUsageBeforeNotSent() {
    class CutOff : public CountingProvider {
    public:
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            auto r = CountingProvider::send(req);
            r.ok = false;
            r.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "test.after_answer", "planted");
            return r;
        }
    };
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("u", limits(0)).ok());
    DirectBudgetPort port(*mem);
    CutOff inner;
    PersistentBudgetProvider p(inner, port, BudgetBinding{"u", "melody", "prof_test", ""});
    CHECK(!p.send(smallRequest()).ok);
    inner.report = false;
    CHECK(!p.send(smallRequest()).ok && inner.calls == 2);
    const auto rec = l.attempts("u");
    CHECK(rec.ok() && rec->size() == 2);
    CHECK(rec->front().state == AttemptState::FailedSent && rec->front().usageKnown && *rec->front().outputTokens == 10);
    CHECK(rec->back().state == AttemptState::FailedUnsent && !rec->back().usageKnown);
    return 0;
}

// SC-004 + FR-010: the decorator reserves before forwarding and sends nothing when refused or unstorable.
int checkDecorator() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("s", limits(2)).ok());
    DirectBudgetPort port(*mem);
    CountingProvider inner;
    PersistentBudgetProvider p(inner, port, BudgetBinding{"s", "melody", "prof_test", ""});
    auto r1 = p.send(smallRequest());
    CHECK(r1.ok && inner.calls == 1 && p.lastAttempt());
    auto rec = l.attempts("s");
    CHECK(rec.ok() && rec->size() == 1 && rec->front().state == AttemptState::Completed && rec->front().usageKnown &&
          *rec->front().inputTokens == 20);
    CHECK(rec->front().reservedOutputTokens == 64 && rec->front().reservedInputTokens >= 20);
    CHECK(!rec->front().reservedCostMicros);  // no user price: unknown, never zero
    inner.fail = true;
    auto r2 = p.send(smallRequest());
    CHECK(!r2.ok && inner.calls == 2);
    rec = l.attempts("s");
    CHECK(rec.ok() && rec->back().state == AttemptState::FailedSent && rec->back().failureCode == "http.500");
    // Limit reached: refused before the provider is called.
    auto r3 = p.send(smallRequest());
    CHECK(!r3.ok && r3.failure.code == "budget.persistent_refused" && r3.failure.kind == ai::FailureKind::LimitExceeded);
    CHECK(!r3.failure.retryable && inner.calls == 2);
    // Storage unavailable (read-only, failed commit): nothing is sent.
    CHECK(l.openSession("t", limits(0)).ok());
    PersistentBudgetProvider q(inner, port, BudgetBinding{"t", "melody", "prof_test", ""});
    mem->setReadOnly(true);
    auto r4 = q.send(smallRequest());
    CHECK(!r4.ok && r4.failure.code == "budget.persistent_unavailable" && inner.calls == 2);
    mem->setReadOnly(false);
    mem->failNextCommitForTest();
    auto r5 = q.send(smallRequest());
    CHECK(!r5.ok && r5.failure.code == "budget.persistent_unavailable" && inner.calls == 2);
    // Usage not reported: charged at the reservation (conservative).
    inner.fail = false;
    inner.report = false;
    auto r6 = q.send(smallRequest());
    CHECK(r6.ok && inner.calls == 3);
    auto tu = l.usage("t");
    CHECK(tu.ok() && tu->requests == 1 && tu->outputTokens == 64);
    // Priced: the reservation carries a worst-case cost rounded up to micro-units.
    ai::PriceTable prices;
    CHECK(prices.set(ai::ModelPrice{"model-under-test", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    PersistentBudgetProvider priced(inner, port, BudgetBinding{"t", "melody", "prof_test", ""}, prices);
    inner.report = true;
    CHECK(priced.send(smallRequest()).ok);
    auto ta = l.attempts("t");
    CHECK(ta.ok() && ta->back().reservedCostMicros && *ta->back().reservedCostMicros > 0 && ta->back().costMicros &&
          *ta->back().costMicros == 210);  // 20 x 3 + 10 x 15 = 210 micro-USD
    return 0;
}

// MG-1134 FR-030, FR-031: an answer whose cost cannot be recorded is kept; the next send waits for that record.
int checkUnsettledAttempt() {
    class NoSettle : public ProviderBudgetPort {
    public:
        explicit NoSettle(WorkspaceStore& s) : inner_(s) {}
        mg::Result<ProviderAttemptRecord> reserve(const ReservationRequest& r) override { return inner_.reserve(r); }
        mg::Result<ProviderAttemptRecord> markDispatched(const ProviderAttemptId& id) override { return inner_.markDispatched(id); }
        mg::Result<ProviderAttemptRecord> settle(const ProviderAttemptId& id, const Settlement& s) override {
            ++settles;
            if (lostReply) (void)inner_.settle(id, s);  // the record was written, only its confirmation is lost
            if (refuse) return mg::Result<ProviderAttemptRecord>::fail("ws.store.io", "planted settlement failure");
            return inner_.settle(id, s);
        }
        bool refuse = true;
        bool lostReply = false;
        int settles = 0;

    private:
        DirectBudgetPort inner_;
    };
    ai::PriceTable prices;
    CHECK(prices.set(ai::ModelPrice{"model-under-test", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("v", limits(0)).ok());
    NoSettle port(*mem);
    CountingProvider inner;
    const BudgetBinding binding{"v", "melody", "prof_test", ""};
    PersistentBudgetProvider p(inner, port, binding, prices);
    CHECK(!p.unsettledAttempt() && p.settlePending().ok() && port.settles == 0);
    const auto first = p.send(smallRequest());
    CHECK(first.ok && first.text == "{}" && inner.calls == 1);  // the answer is kept
    CHECK(p.lastAttempt() && p.unsettledAttempt() && p.unsettledAttempt()->id == *p.lastAttempt());
    CHECK(p.unsettledAttempt()->code == "ws.store.io");
    const std::string id = p.unsettledAttempt()->id.str();
    const auto worst = p.reservationFor(smallRequest()).costMicros;
    CHECK(worst && *worst > 210);
    auto u = l.usage("v");
    CHECK(u.ok() && u->requests == 1 && u->openAttempts == 1 && u->outputTokens == 64 && u->knownCostMicros == *worst);
    // Refused before anything is sent or reserved; the sentence names the attempt and the way out.
    const auto second = p.send(smallRequest());
    CHECK(!second.ok && second.failure.code == "budget.persistent_unsettled" && second.failure.kind == ai::FailureKind::PolicyRefused);
    CHECK(!second.failure.retryable && ai::failedBeforeSending(second.failure));
    CHECK(second.failure.message.find(id) != std::string::npos && second.failure.message.find("start again") != std::string::npos);
    CHECK(inner.calls == 1 && !p.lastAttempt() && l.attempts("v")->size() == 1);
    // A reservation handed over for the refused send is not marked as sent.
    auto handed = port.reserve(p.reservationFor(smallRequest()));
    CHECK(handed.ok() && p.adoptReservation(handed->id).ok());
    CHECK(p.send(smallRequest()).failure.code == "budget.persistent_unsettled" && inner.calls == 1);
    CHECK(l.attempts("v")->back().state == AttemptState::Reserved);
    port.refuse = false;
    CHECK(port.settle(handed->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "test.release"}).ok());
    // The workspace works again: the recording is repeated, then the next request goes out, once.
    CHECK(p.send(smallRequest()).ok && inner.calls == 2 && !p.unsettledAttempt());
    auto rows = l.attempts("v");
    CHECK(rows.ok() && rows->size() == 3 && rows->front().state == AttemptState::Completed && rows->front().costMicros &&
          *rows->front().costMicros == 210);
    u = l.usage("v");
    CHECK(u.ok() && u->requests == 2 && u->openAttempts == 0 && u->knownCostMicros == 420);
    // The record was written but its confirmation was lost: the repeat finds it settled and charges nothing twice.
    port.refuse = port.lostReply = true;
    CHECK(p.send(smallRequest()).ok && inner.calls == 3 && p.unsettledAttempt());
    port.refuse = port.lostReply = false;
    CHECK(p.settlePending().ok() && !p.unsettledAttempt() && inner.calls == 3);
    u = l.usage("v");
    CHECK(u.ok() && u->requests == 3 && u->knownCostMicros == 630);
    // After a restart a new layer knows nothing of the attempt; the workspace keeps it at its worst case.
    port.refuse = true;
    CHECK(p.send(smallRequest()).ok && inner.calls == 4 && p.unsettledAttempt());
    port.refuse = false;
    CHECK(l.recoverInterrupted().ok());
    PersistentBudgetProvider restarted(inner, port, binding, prices);
    CHECK(!restarted.unsettledAttempt());
    u = l.usage("v");
    CHECK(u.ok() && u->uncertainAttempts == 1 && u->requests == 4 && u->knownCostMicros == 630 + *worst && inner.calls == 4);
    // The old layer accepts the recovery as the attempt's record.
    CHECK(p.settlePending().ok() && !p.unsettledAttempt());
    CHECK(l.usage("v")->knownCostMicros == 630 + *worst);
    return 0;
}

// MG-4307 FR-006: a clock of the test; `during` runs inside a wait.
class WaitClock : public ai::BudgetClock {
public:
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        ++waits;
        if (during) during();
        if (cancel) return false;
        now += ms;
        return true;
    }
    std::int64_t now = 1000;
    int waits = 0;
    std::function<void()> during;
};
class WaitInner : public ai::ModelProvider {  // answers, or refuses with "too many requests"; nothing leaves the test
public:
    std::string name() const override { return "stand-in"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return {}; }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        ai::StructuredResponse r;
        r.ok = !refuse;
        if (refuse) {
            r.failure = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "slow down", 429);
            r.failure.retryable = true;
            r.failure.retryAfterMs = 2000;
        }
        return r;
    }
    int calls = 0;
    bool refuse = false;
};
ai::StructuredRequest waitRequest() {
    ai::StructuredRequest r;
    r.model = "m";
    r.turns = {{"user", "x"}};
    r.maxTokens = 10;
    return r;
}
ai::ProviderFailure localOnlyNow() { return ai::makeFailure(ai::FailureKind::PolicyRefused, "net.local_only", "the network mode is Local only"); }

// localOnlyDuringThePaceWait: the wait for the pace is ended by the cancel that follows "Local only": the answer names the mode.
int checkLocalOnlyDuringThePaceWait() {
    WaitClock clock;
    WaitInner inner;
    ai::BudgetLimits l;
    l.requestsPerMinute = 1;
    ai::BudgetedProvider p(inner, l, {}, {}, &clock);
    bool localOnly = false;
    p.setNetworkRefusal([&]() -> std::optional<ai::ProviderFailure> { return localOnly ? std::optional(localOnlyNow()) : std::nullopt; });
    CHECK(p.send(waitRequest()).ok && inner.calls == 1);
    clock.during = [&] {
        localOnly = true;
        p.cancel();
    };
    const auto r = p.send(waitRequest());
    CHECK(clock.waits == 1 && !r.ok);
    CHECK(r.failure.code == "net.local_only" && r.failure.httpStatus == 0);
    CHECK(r.failure.message == "the network mode is Local only; the program was waiting for the pace of requests; nothing was sent");
    CHECK(inner.calls == 1 && p.ledger().totals().requestsSent == 1);  // no request after the wait, and none is booked
    return 0;
}

// cancelDuringTheWaitStaysCancelled: with a mode that sends, and without the question, a cancel is a cancel, in both waits.
int checkCancelDuringTheWaitStaysCancelled() {
    for (const bool asked : {true, false}) {
        for (const bool retry : {false, true}) {
            WaitClock clock;
            WaitInner inner;
            ai::BudgetLimits l;
            l.requestsPerMinute = retry ? 0 : 1;
            l.maxRateLimitRetries = 1;
            ai::BudgetedProvider p(inner, l, {}, {}, &clock);
            if (asked) p.setNetworkRefusal([]() -> std::optional<ai::ProviderFailure> { return std::nullopt; });
            if (!retry) CHECK(p.send(waitRequest()).ok);
            inner.refuse = retry;
            clock.during = [&] { p.cancel(); };
            const auto r = p.send(waitRequest());
            CHECK(clock.waits == 1 && !r.ok && r.failure.code == "budget.cancelled" && r.failure.kind == ai::FailureKind::Cancelled);
            CHECK(r.failure.message == (retry ? "cancelled while waiting to retry a rate limit; nothing more was sent" : "cancelled while pacing; nothing was sent"));
            CHECK(inner.calls == 1);
        }
    }
    return 0;
}

int runAll() {
    if (checkUnsettledAttempt()) return 1;
    if (checkConcurrentSessionLimit()) return 1;
    if (checkRoleAndDimensions()) return 1;
    if (checkSettlement()) return 1;
    if (checkUsageBeforeNotSent()) return 1;
    if (checkRecovery()) return 1;
    if (checkDecorator()) return 1;
    if (checkLocalOnlyDuringThePaceWait()) return 1;
    if (checkCancelDuringTheWaitStaysCancelled()) return 1;
    return 0;
}

}  // namespace

MG_TEST_MAIN(provider_budget_core_check) {
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("provider_budget_check: OK\n");
    return 0;
}
