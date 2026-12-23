// Qt-free check of the MG-2529 provider budget guards (links only mg_core). In-memory workspace store; mock profiles and
// planted rows only; nothing is sent anywhere.
//   ac01: retained context counts in every input check (concurrent racers admit exactly T/C), the per-call cost policy,
//         the session call breaker (failed-after-send and uncertain count, unsent refusals do not, a success restarts
//         the count, only a person resets it) and the old route with no guards.
//         100 racing runs per rule (retained context, cost policy, breaker with the K-th failure settled mid-race), each
//         with a planted check outside the transaction that the case must catch.
//   ac02: read-only multi-call eligibility (binding limit, calls that fit, plan bounds, reserves nothing, a byte-identical
//         ledger), the eligible-then-refused race and liveness (64 racers all return within 5 s).
//   ac03: the uncertainty view groups every attempt once (uncertain, retained, completed without a result, failed,
//         cancelled, open) with each group's charge and a mock label, and changes nothing.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

BudgetLimitValues limits(std::int64_t requests, std::int64_t in = 0, std::int64_t out = 0, std::int64_t cost = 0) {
    BudgetLimitValues l;
    l.maxRequests = requests;
    l.maxInputTokens = in;
    l.maxOutputTokens = out;
    l.maxCostMicros = cost;
    return l;
}

ReservationRequest request(std::string label, std::int64_t in = 100, std::int64_t out = 50, std::optional<std::int64_t> cost = 1000,
                           std::int64_t retained = 0, std::string profile = "mock:planted") {
    ReservationRequest r;
    r.sessionLabel = std::move(label);
    r.role = "melody";
    r.providerProfile = std::move(profile);
    r.model = "model-under-test";
    r.inputTokens = in;
    r.outputTokens = out;
    r.costMicros = cost;
    r.retainedContextTokens = retained;
    return r;
}

std::shared_ptr<MemoryWorkspaceStore> newStore() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    if (!WorkspaceService::create(*mem, "guards").ok()) return nullptr;
    return mem;
}

// A clock that moves 1 ms per reading, so settle and reset times are ordered.
ProviderBudgetLedger::Clock steppingClock() {
    auto t = std::make_shared<std::int64_t>(1765670400000);
    return [t] { return UtcTime{(*t)++}; };
}

Settlement done(SettleOutcome o) {
    Settlement s;
    s.outcome = o;
    s.usageKnown = o == SettleOutcome::Completed;
    s.inputTokens = 80;
    s.outputTokens = 40;
    s.costMicros = 900;
    if (o != SettleOutcome::Completed) s.failureCode = "mock.failure";
    return s;
}

// Every stored field of a session's attempts and budget, as text: equal text = an unchanged ledger.
std::string ledgerText(MemoryWorkspaceStore& mem, const std::string& label) {
    std::ostringstream o;
    auto rd = mem.read();
    if (!rd.ok()) return "read failed";
    auto b = rd.value()->sessionBudget(label);
    if (!b.ok() || !b.value()) return "no budget";
    const auto& r = *b.value();
    o << r.id.str() << '|' << r.limits.maxRequests << '|' << r.limits.maxInputTokens << '|' << r.limits.maxOutputTokens << '|'
      << r.limits.maxCostMicros << '|' << r.maxCallCostMicros.value_or(-1) << '|' << r.breakerThreshold.value_or(-1) << '\n';
    auto ev = rd.value()->eventsFor(r.id.str());
    o << "events " << (ev.ok() ? ev->size() : 99999) << '\n';
    rd.value().reset();
    auto atts = ProviderBudgetLedger(mem).attempts(label);
    if (!atts.ok()) return "attempts failed";
    for (const auto& a : atts.value())
        o << a.id.str() << '|' << a.role << '|' << a.providerProfile << '|' << a.model << '|' << static_cast<int>(a.state) << '|'
          << a.dispatched << '|' << a.reservedInputTokens << '|' << a.reservedOutputTokens << '|' << a.reservedCostMicros.value_or(-1)
          << '|' << a.usageKnown << '|' << a.inputTokens.value_or(-1) << '|' << a.outputTokens.value_or(-1) << '|'
          << a.costMicros.value_or(-1) << '|' << a.overrun << '|' << a.failureCode << '|' << a.createdAt.ms << '|'
          << a.updatedAt.ms << '|' << a.retainedContextTokens << '\n';
    return o.str();
}

// All threads wait here until `n` have arrived (the planted cases use it to make every racer read before any writes).
void arriveAndWait(std::atomic<int>& arrived, int n) {
    ++arrived;
    while (arrived.load() < n) std::this_thread::yield();
}

// One call through reserve, dispatch and settle. Returns the reserve error code ("" when admitted).
std::string call(ProviderBudgetLedger& l, const ReservationRequest& r, std::optional<SettleOutcome> outcome) {
    auto a = l.reserve(r);
    if (!a.ok()) return a.error().code;
    if (!outcome) return "";
    if (*outcome != SettleOutcome::FailedUnsent && *outcome != SettleOutcome::Cancelled) (void)l.markDispatched(a->id);
    if (!l.settle(a->id, done(*outcome)).ok()) return "settle_failed";
    return "";
}

int racedRetainedContext() {
    // Input limit T = 6000, each call C = 200 own + 400 retained = 600: exactly 10 of 40 racers are admitted.
    for (int run = 0; run < 100; ++run) {
        auto mem = newStore();
        CHECK(mem);
        CHECK(ProviderBudgetLedger(*mem).openSession("song", limits(0, 6000)).ok());
        auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
        CHECK(q.ok());
        QueuedBudgetPort port(*q.value());
        std::atomic<int> admitted{0}, exceeded{0}, other{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < 8; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 5; ++i) {
                    auto r = port.reserve(request("song", 200, 50, 1000, 400));
                    if (r.ok()) ++admitted;
                    else if (r.error().code == "ws.budget.exceeded") ++exceeded;
                    else ++other;
                }
            });
        for (auto& th : threads) th.join();
        q.value()->stop();
        CHECK(other == 0);
        CHECK(admitted == 10);
        CHECK(exceeded == 30);
        auto u = ProviderBudgetLedger(*mem).usage("song");
        CHECK(u.ok() && u->inputTokens == 6000);
        auto atts = ProviderBudgetLedger(*mem).attempts("song");
        CHECK(atts.ok() && atts->size() == 10 && atts->front().retainedContextTokens == 400);
    }
    // Retained context larger than the limit on its own: refused, never truncated.
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("song", limits(0, 1000)).ok());
    auto big = l.reserve(request("song", 10, 50, 1000, 1001));
    CHECK(!big.ok() && big.error().code == "ws.budget.exceeded");
    auto bad = l.reserve(request("song", 10, 50, 1000, -1));
    CHECK(!bad.ok() && bad.error().code == "ws.budget.reservation");
    return 0;
}

int costPolicy() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem, processIdGenerator(), steppingClock());
    CHECK(l.openSession("song", limits(0)).ok());
    // Only a person sets guards; values are checked.
    CHECK(l.setGuards("song", 5000, 0, Actor::agent("melody")).error().code == "ws.budget.not_permitted");
    CHECK(l.setGuards("song", -1, 0, Actor::user()).error().code == "ws.budget.limits");
    CHECK(l.setGuards("song", 0, -1, Actor::user()).error().code == "ws.budget.limits");
    CHECK(l.setGuards("song", 0, 1001, Actor::user()).error().code == "ws.budget.limits");
    CHECK(l.setGuards("nosuch", 0, 0, Actor::user()).error().code == "ws.budget.no_session");
    auto set = l.setGuards("song", 5000, 0, Actor::cli());
    CHECK(set.ok() && set->maxCallCostMicros == 5000);
    CHECK(call(l, request("song", 100, 50, 5000), SettleOutcome::Completed).empty());   // at the ceiling
    CHECK(call(l, request("song", 100, 50, 5001), std::nullopt) == "ws.budget.cost_policy");
    CHECK(call(l, request("song", 100, 50, std::nullopt), std::nullopt) == "ws.budget.cost_unknown");
    // Concurrent racers above the ceiling are all refused; at it all admitted.
    auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
    CHECK(q.ok());
    QueuedBudgetPort port(*q.value());
    std::atomic<int> admitted{0}, policy{0}, other{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 10; ++i) {
                auto r = port.reserve(request("song", 10, 10, t % 2 ? 6000 : 4000));
                if (r.ok()) ++admitted;
                else if (r.error().code == "ws.budget.cost_policy") ++policy;
                else ++other;
            }
        });
    for (auto& th : threads) th.join();
    q.value()->stop();
    CHECK(other == 0 && admitted == 40 && policy == 40);
    // 0 removes the policy (old route).
    CHECK(l.setGuards("song", 0, 0, Actor::user()).ok());
    CHECK(call(l, request("song", 100, 50, 999999), std::nullopt).empty());
    return 0;
}

int breaker() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem, processIdGenerator(), steppingClock());
    CHECK(l.openSession("song", limits(0)).ok());
    CHECK(l.setGuards("song", 0, 3, Actor::user()).ok());
    const auto r = request("song");
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    CHECK(call(l, r, SettleOutcome::FailedUnsent).empty());  // never sent: does not count
    CHECK(call(l, r, SettleOutcome::Completed).empty());     // a success restarts the count
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    // An interrupted call recovered as uncertain is the third consecutive failure.
    auto open = l.reserve(r);
    CHECK(open.ok() && l.markDispatched(open->id).ok());
    auto rec = l.recoverInterrupted();
    CHECK(rec.ok() && rec.value() == 1);
    CHECK(call(l, r, std::nullopt) == "ws.budget.breaker_open");
    auto el = l.eligibility(r, 1);
    CHECK(el.ok() && !el->eligible && el->bindingLimit == "breaker" && el->code == "ws.budget.breaker_open");
    // Only a person closes it, and only explicitly.
    CHECK(l.resetBreaker("song", Actor::agent("melody")).error().code == "ws.budget.not_permitted");
    CHECK(l.resetBreaker("song", Actor::system()).error().code == "ws.budget.not_permitted");
    CHECK(call(l, r, std::nullopt) == "ws.budget.breaker_open");
    CHECK(l.resetBreaker("song", Actor::user()).ok());
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());  // earlier failures no longer count
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    CHECK(call(l, r, SettleOutcome::FailedSent).empty());
    CHECK(call(l, r, std::nullopt) == "ws.budget.breaker_open");
    // The reset is an event on the session budget.
    auto rd = mem->read();
    CHECK(rd.ok());
    auto session = rd.value()->sessionBudget("song");
    CHECK(session.ok() && session.value());
    auto ev = rd.value()->eventsFor(session.value()->id.str());
    CHECK(ev.ok());
    int resets = 0;
    for (const auto& e : ev.value()) resets += e.kind == "budget.breaker_reset";
    CHECK(resets == 1);
    // Threshold 0: no breaker (old route).
    CHECK(l.setGuards("song", 0, 0, Actor::user()).ok());
    CHECK(call(l, r, std::nullopt).empty());
    return 0;
}

int oldRoute() {
    // No guards and no retained context: the same admissions as before the feature.
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("song", limits(3, 300, 0, 3000)).ok());
    auto rd = mem->read();
    CHECK(rd.ok());
    auto s = rd.value()->sessionBudget("song");
    CHECK(s.ok() && s.value() && !s.value()->maxCallCostMicros && !s.value()->breakerThreshold);
    rd.value().reset();
    for (int i = 0; i < 3; ++i) CHECK(call(l, request("song", 100, 10, 1000), SettleOutcome::FailedSent).empty());
    CHECK(call(l, request("song", 1, 1, 1), std::nullopt) == "ws.budget.exceeded");
    return 0;
}

// Planted: the input check runs on a read outside the write transaction (read usage, then write without the check).
// Every racer reads 0 used before any writes, so all 40 pass: the case's "exactly T/C admitted" rule must reject it.
int plantedOutsideTransaction() {
    auto mem = newStore();
    CHECK(mem);
    CHECK(ProviderBudgetLedger(*mem).openSession("song", limits(0, 6000)).ok());
    CHECK(ProviderBudgetLedger(*mem).openSession("free", limits(0)).ok());
    std::atomic<int> arrived{0}, admitted{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([&] {
            ProviderBudgetLedger mine(*mem);
            auto seen = mine.usage("song");
            arriveAndWait(arrived, 8);
            for (int i = 0; i < 5; ++i)
                if (seen.ok() && seen->inputTokens + 600 <= 6000 && mine.reserve(request("free", 200, 50, 1000, 400)).ok()) ++admitted;
        });
    for (auto& th : threads) th.join();
    CHECK(admitted != 10);  // the planted route breaks the rule the racing case checks
    return 0;
}

// 100 runs: racers above the per-call ceiling are all refused, at or under it all admitted.
int racedCostPolicy() {
    for (int run = 0; run < 100; ++run) {
        auto mem = newStore();
        CHECK(mem);
        ProviderBudgetLedger l(*mem);
        CHECK(l.openSession("song", limits(0)).ok());
        CHECK(l.setGuards("song", 5000, 0, Actor::user()).ok());
        auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
        CHECK(q.ok());
        QueuedBudgetPort port(*q.value());
        std::atomic<int> admitted{0}, policy{0}, other{0};
        std::vector<std::thread> threads;
        for (int t = 0; t < 8; ++t)
            threads.emplace_back([&, t] {
                for (int i = 0; i < 5; ++i) {
                    auto r = port.reserve(request("song", 10, 10, t % 2 ? 5001 : 5000));
                    if (r.ok()) ++admitted;
                    else if (r.error().code == "ws.budget.cost_policy") ++policy;
                    else ++other;
                }
            });
        for (auto& th : threads) th.join();
        q.value()->stop();
        CHECK(other == 0 && admitted == 20 && policy == 20);
        auto u = l.usage("song");
        CHECK(u.ok() && u->requests == 20);
    }
    return 0;
}

// One breaker race: K = 3, two failures settled, the third attempt open; 8 racers reserve while the main thread settles
// the third as failed-after-send. A reserve that starts after that settle returned must be refused; one that returned
// before the settle started must be admitted. `planted` checks the breaker on a read outside the transaction (every
// racer reads "closed" first, then writes after the settle without the check). Returns the rule violations (-1 = setup).
int breakerRace(bool planted) {
    auto mem = newStore();
    if (!mem) return -1;
    ProviderBudgetLedger l(*mem);
    if (!l.openSession("song", limits(0)).ok() || !l.openSession("free", limits(0)).ok()) return -1;
    if (!l.setGuards("song", 0, 3, Actor::user()).ok()) return -1;
    const auto r = request("song");
    if (!call(l, r, SettleOutcome::FailedSent).empty() || !call(l, r, SettleOutcome::FailedSent).empty()) return -1;
    auto third = l.reserve(r);
    if (!third.ok() || !l.markDispatched(third->id).ok()) return -1;
    std::atomic<bool> settleStarted{false}, settleDone{false};
    std::atomic<int> violations{0}, admitted{0}, refused{0}, other{0}, arrived{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([&] {
            ProviderBudgetLedger mine(*mem);
            if (planted) {
                auto seen = mine.eligibility(r, 1);
                const bool closed = seen.ok() && seen->eligible;
                arriveAndWait(arrived, 9);
                while (!settleDone.load()) std::this_thread::yield();
                const bool startedAfter = settleDone.load();
                if (closed && mine.reserve(request("free")).ok()) {
                    ++admitted;
                    if (startedAfter) ++violations;
                }
                return;
            }
            for (int i = 0; i < 4; ++i) {
                const bool startedAfter = settleDone.load();
                auto a = mine.reserve(r);
                const bool endedBefore = !settleStarted.load();
                if (a.ok()) {
                    ++admitted;
                    if (startedAfter) ++violations;
                } else if (a.error().code == "ws.budget.breaker_open") {
                    ++refused;
                    if (endedBefore) ++violations;
                } else {
                    ++other;
                }
            }
        });
    if (planted) arriveAndWait(arrived, 9);
    else std::this_thread::yield();
    settleStarted = true;
    const bool settled = l.settle(third->id, done(SettleOutcome::FailedSent)).ok();
    settleDone = true;
    for (auto& th : threads) th.join();
    if (!settled) return -1;
    if (planted) return violations.load();
    if (other != 0 || admitted + refused != 32) return violations.load() + 1000;
    // The stored attempts are exactly the 3 set-up calls and the admitted racers; the breaker stays open after the race.
    auto atts = l.attempts("song");
    if (!atts.ok() || static_cast<int>(atts->size()) != 3 + admitted.load()) return violations.load() + 1000;
    if (call(l, r, std::nullopt) != "ws.budget.breaker_open") return violations.load() + 1000;
    return violations.load();
}

int racedBreaker() {
    for (int run = 0; run < 100; ++run) CHECK(breakerRace(false) == 0);
    CHECK(breakerRace(true) > 0);  // planted: the check outside the transaction is caught
    return 0;
}

int ac01() {
    if (int rc = racedRetainedContext()) return rc;
    if (int rc = plantedOutsideTransaction()) return rc;
    if (int rc = racedCostPolicy()) return rc;
    if (int rc = racedBreaker()) return rc;
    if (int rc = costPolicy()) return rc;
    if (int rc = breaker()) return rc;
    return oldRoute();
}

int ac02() {
    auto mem = newStore();
    CHECK(mem);
    ProviderBudgetLedger l(*mem);
    CHECK(l.openSession("song", limits(6, 0, 0, 100000)).ok());
    CHECK(l.setRoleBudget("song", "melody", limits(0, 1000)).ok());
    const auto r = request("song", 100, 10, 1000, 100);  // 200 input per call: the role's 1000 binds at 5
    auto e = l.eligibility(r, 10);
    CHECK(e.ok() && !e->eligible && e->callsRequested == 10 && e->callsThatFit == 5);
    CHECK(e->bindingLimit == "input_tokens" && e->bindingBudget == "role" && e->code == "ws.budget.exceeded");
    // The checks above changed no stored byte.
    const std::string before = ledgerText(*mem, "song");
    for (int i = 0; i < 100; ++i) CHECK(l.eligibility(r, 1 + i % 10).ok());
    CHECK(ledgerText(*mem, "song") == before);
    auto fits = l.eligibility(r, 5);
    CHECK(fits.ok() && fits->eligible && fits->callsThatFit == 5 && fits->bindingLimit.empty());
    auto noRole = request("song", 100, 10, 1000);
    noRole.role = "drums";  // no role budget: the session's 6 requests bind
    auto s = l.eligibility(noRole, 10);
    CHECK(s.ok() && s->callsThatFit == 6 && s->bindingLimit == "requests" && s->bindingBudget == "session");
    CHECK(l.eligibility(r, 0).error().code == "ws.budget.plan");
    CHECK(l.eligibility(r, kMaxPlanCalls + 1).error().code == "ws.budget.plan");
    CHECK(l.eligibility(request("nosuch"), 1).error().code == "ws.budget.no_session");
    // Eligibility reserves nothing and never implies a later admission.
    auto u = l.usage("song");
    CHECK(u.ok() && u->attempts == 0 && u->requests == 0);
    for (int i = 0; i < 6; ++i) CHECK(call(l, noRole, std::nullopt).empty());
    auto after = l.eligibility(noRole, 1);
    CHECK(after.ok() && !after->eligible && after->callsThatFit == 0);
    CHECK(call(l, noRole, std::nullopt) == "ws.budget.exceeded");

    // Eligible, then refused: eligibility for one more call says yes, racers take the last room, the later reserve is refused.
    {
        auto race = newStore();
        CHECK(race);
        ProviderBudgetLedger rl(*race);
        CHECK(rl.openSession("song", limits(16)).ok());
        for (int i = 0; i < 15; ++i) CHECK(call(rl, request("song"), std::nullopt).empty());
        auto yes = rl.eligibility(request("song"), 1);
        CHECK(yes.ok() && yes->eligible && yes->callsThatFit == 1);
        std::atomic<int> won{0}, lost{0}, odd{0};
        std::vector<std::thread> racers;
        for (int t = 0; t < 8; ++t)
            racers.emplace_back([&] {
                auto a = ProviderBudgetLedger(*race).reserve(request("song"));
                if (a.ok()) ++won;
                else if (a.error().code == "ws.budget.exceeded") ++lost;
                else ++odd;
            });
        for (auto& th : racers) th.join();
        CHECK(won == 1 && lost == 7 && odd == 0);
        CHECK(call(rl, request("song"), std::nullopt) == "ws.budget.exceeded");  // the earlier "eligible" admitted nothing
    }
    // Liveness: 64 racers each get admitted or refused, all within 5 s.
    auto live = newStore();
    CHECK(live);
    CHECK(ProviderBudgetLedger(*live).openSession("song", limits(16)).ok());
    std::atomic<int> answered{0}, admitted{0};
    const auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> threads;
    for (int t = 0; t < 64; ++t)
        threads.emplace_back([&] {
            ProviderBudgetLedger mine(*live);
            auto a = mine.reserve(request("song"));
            ++answered;
            if (a.ok()) ++admitted;
        });
    for (auto& th : threads) th.join();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(answered == 64 && admitted <= 16 && ms < 5000);
    auto lu = ProviderBudgetLedger(*live).usage("song");
    CHECK(lu.ok() && lu->requests == admitted.load() && lu->requests <= 16);
    return 0;
}

int ac03() {
    auto mem = newStore();
    CHECK(mem);
    auto svc = WorkspaceService::open(*mem);
    CHECK(svc.ok());
    auto head = svc.value().snapshot("main");
    CHECK(head.ok());
    IdGenerator& g = processIdGenerator();
    TaskRecord task;
    {
        auto tx = std::move(mem->write()).take();
        const UtcTime t = utcNow();
        WorkspaceSessionRecord s{g.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                                 SessionStatus::Active, t, t};
        task.id = g.next<IdKind::Task>().value();
        task.session = s.id;
        task.role = "melody";
        task.baseRevision = head->revision.id;
        task.providerProfile = "mock:planted";
        task.createdAt = task.updatedAt = t;
        CHECK(tx->insertSession(s).ok());
        CHECK(tx->insertTask(task).ok());
        CHECK(tx->commit().ok());
    }
    ProviderBudgetLedger l(*mem);
    RequestJournal journal(*mem);
    CHECK(l.openSession("song", limits(0)).ok());
    // A completed attempt with a stored musical result: linked journal intent plus candidate.
    const auto retainedWith = [&](const ReservationRequest& r) -> int {
        auto a = l.reserve(r);
        CHECK(a.ok());
        IntentInput in;
        in.task = task.id;
        in.requestDigest = std::string(64, 'a');
        in.providerAttempt = a->id;
        auto intent = journal.recordIntent(in);
        CHECK(intent.ok());
        CHECK(l.markDispatched(a->id).ok());
        CHECK(l.settle(a->id, done(SettleOutcome::Completed)).ok());
        auto tx = std::move(mem->write()).take();
        auto blob = tx->writeBlobs().put(BlobKind::Candidate, "planted candidate " + a->id.str());
        CHECK(blob.ok());
        CandidateRecord c;
        c.id = g.next<IdKind::Candidate>().value();
        c.task = task.id;
        c.attempt = intent->attempt;
        c.baseRevision = head->revision.id;
        c.resultHash = blob->ref.hash;
        c.metrics = "{}";
        c.provenance = "{}";
        c.createdAt = utcNow();
        CHECK(tx->insertCandidate(c).ok());
        CHECK(tx->commit().ok());
        return 0;
    };
    const auto mockR = request("song", 100, 10, 1000);
    const auto realR = request("song", 100, 10, 1000, 0, "prof_claude_main");
    for (int i = 0; i < 3; ++i) CHECK(retainedWith(i == 0 ? realR : mockR) == 0);
    CHECK(call(l, mockR, SettleOutcome::Completed).empty());   // completed, no retained result
    CHECK(call(l, mockR, SettleOutcome::FailedSent).empty());
    CHECK(call(l, mockR, SettleOutcome::FailedUnsent).empty());
    CHECK(call(l, mockR, SettleOutcome::Cancelled).empty());
    for (int i = 0; i < 2; ++i) {
        auto a = l.reserve(mockR);
        CHECK(a.ok() && l.markDispatched(a->id).ok());
    }
    CHECK(l.recoverInterrupted().value() == 2);  // two uncertain
    auto stillOpen = l.reserve(mockR);
    CHECK(stillOpen.ok());

    auto before = l.attempts("song");
    CHECK(before.ok());
    auto v = l.uncertaintyView("song");
    CHECK(v.ok() && v->groups.size() == 6);
    const auto group = [&](const char* name) -> const UncertaintyGroup* {
        for (const auto& [n, gr] : v->groups)
            if (n == name) return &gr;
        return nullptr;
    };
    CHECK(group("uncertain") && group("uncertain")->attempts.size() == 2);
    CHECK(group("retained") && group("retained")->attempts.size() == 3);
    CHECK(group("completed_no_result") && group("completed_no_result")->attempts.size() == 1);
    CHECK(group("failed") && group("failed")->attempts.size() == 2);
    CHECK(group("cancelled") && group("cancelled")->attempts.size() == 1);
    CHECK(group("open") && group("open")->attempts.size() == 1);
    std::size_t total = 0;
    for (const auto& [n, gr] : v->groups) total += gr.attempts.size();
    CHECK(total == before->size());
    // Charges: uncertain at the reservation (2 x 100 input, 2 x 1000 cost); retained at the settled usage (3 x 900).
    CHECK(group("uncertain")->charge.inputTokens == 200 && group("uncertain")->charge.costMicros == 2000);
    CHECK(group("retained")->charge.requests == 3 && group("retained")->charge.costMicros == 2700);
    CHECK(group("cancelled")->charge.requests == 0);  // never sent: released
    // Mock labels: one real retained attempt, the rest mock.
    int mocks = 0;
    for (const auto& a : group("retained")->attempts) mocks += a.mock;
    CHECK(mocks == 2);
    // Reading changed nothing.
    auto after = l.attempts("song");
    CHECK(after.ok() && after->size() == before->size());
    for (std::size_t i = 0; i < after->size(); ++i) CHECK(after.value()[i].state == before.value()[i].state);
    CHECK(l.uncertaintyView("nosuch").error().code == "ws.budget.no_session");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(budget_guards_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    int rc = 0;
    if (part.empty() || part == "ac01") rc = rc ? rc : ac01();
    if (part.empty() || part == "ac02") rc = rc ? rc : ac02();
    if (part.empty() || part == "ac03") rc = rc ? rc : ac03();
    if (rc) return rc;
    std::printf("budget_guards_check: OK\n");
    return 0;
}
