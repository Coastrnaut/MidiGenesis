// MG-1079 budget limit checks (Qt-free). One program, cases chosen by argv[1]:
//   deadline                     checkDeadline at the campaign end boundaries (end - 1 ms, end, a timeout that fits
//                                exactly, one that ends 1 ms late, a negative timeout)
//   provider_budget_concurrency  100 trials of two threads, each with its own ProviderBudgetLedger handle on one store,
//                                racing for room of exactly one worst case: exactly one reservation admitted each trial
//                                and the durable total never over the cost limit
//   provider_budget_crash        a reservation (and a dispatched one) left open by a "crash" (the ledger handle is
//                                dropped without settling) is recovered by a new handle as uncertain, stays charged at its
//                                worst case and is never settled again
// All values are fake. Nothing is read from disk and nothing is sent.
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

#include "midigenesis/ai/budget.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

namespace {

using namespace mg;
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}
std::string codeOf(const Status& s) { return s.ok() ? std::string("ok") : s.error().code; }

void deadlineCase() {
    const std::int64_t end = 1'800'000'000'000;  // a fake campaign end
    expect(codeOf(ai::checkDeadline(end, 0, end)) == "budget.campaign_ended", "now == end");
    expect(codeOf(ai::checkDeadline(end + 1, 0, end)) == "budget.campaign_ended", "now > end");
    expect(codeOf(ai::checkDeadline(end - 1, 0, end)) == "ok", "end - 1 ms, no timeout");
    expect(codeOf(ai::checkDeadline(end - 1, 1, end)) == "ok", "end - 1 ms, 1 ms fits exactly");
    expect(codeOf(ai::checkDeadline(end - 1, 2, end)) == "budget.deadline_after_end", "end - 1 ms, 2 ms late");
    expect(codeOf(ai::checkDeadline(end - 100'000, 300'000, end)) == "budget.deadline_after_end", "end - 100 s, 300 s timeout");
    expect(codeOf(ai::checkDeadline(end - 300'000, 300'000, end)) == "ok", "end - 300 s, 300 s timeout fits exactly");
    expect(codeOf(ai::checkDeadline(end - 10, -5, end)) == "ok", "negative timeout counts as 0");
}

ws::BudgetLimitValues costLimit(std::int64_t micros) {
    ws::BudgetLimitValues l;
    l.maxCostMicros = micros;
    return l;
}
ws::ReservationRequest worstCase(std::int64_t micros) {
    ws::ReservationRequest r;
    r.sessionLabel = "study";
    r.role = "composer";
    r.providerProfile = "pp_fake_profile";
    r.model = "fake-model";
    r.inputTokens = 100;
    r.outputTokens = 50;
    r.costMicros = micros;
    return r;
}

void concurrencyCase() {
    constexpr int kTrials = 100;
    constexpr std::int64_t kWorst = 2'400'000;  // 2.40 USD
    for (int t = 0; t < kTrials; ++t) {
        ws::MemoryWorkspaceStore store;
        if (!ws::WorkspaceService::create(store, "budget").ok()) {
            expect(false, "store");
            return;
        }
        // Room for exactly one worst case: 1 USD already charged under a 3.40 USD limit.
        ws::ProviderBudgetLedger setup(store);
        expect(setup.openSession("study", costLimit(kWorst + 1'000'000)).ok(), "open session");
        auto pre = setup.reserve(worstCase(1'000'000));
        expect(pre.ok() && setup.settle(pre->id, ws::Settlement{ws::SettleOutcome::Completed, true, 10, 10, 1'000'000, ""}).ok(), "pre charge");
        std::atomic<int> admitted{0}, refused{0}, other{0};
        auto racer = [&] {
            ws::ProviderBudgetLedger own(store);  // a separate ledger handle per thread
            auto r = own.reserve(worstCase(kWorst));
            if (r.ok()) ++admitted;
            else if (r.error().code == "ws.budget.exceeded") ++refused;
            else ++other;
        };
        std::thread a(racer), b(racer);
        a.join();
        b.join();
        expect(admitted == 1 && refused == 1 && other == 0, "trial " + std::to_string(t) + ": exactly one admitted");
        auto u = setup.usage("study");
        expect(u.ok() && u->knownCostMicros <= kWorst + 1'000'000, "trial " + std::to_string(t) + ": durable total within the limit");
        if (g_fail) return;
    }
    std::printf("provider_budget_concurrency: %d trials, one admission each\n", kTrials);
}

void crashCase() {
    ws::MemoryWorkspaceStore store;
    expect(ws::WorkspaceService::create(store, "budget").ok(), "store");
    ws::ProviderAttemptId reservedId, dispatchedId;
    {
        auto crashed = std::make_unique<ws::ProviderBudgetLedger>(store);
        expect(crashed->openSession("study", costLimit(10'000'000)).ok(), "open session");
        auto r1 = crashed->reserve(worstCase(2'000'000));
        auto r2 = crashed->reserve(worstCase(3'000'000));
        expect(r1.ok() && r2.ok(), "reservations written");
        if (!r1.ok() || !r2.ok()) return;
        reservedId = r1->id;
        dispatchedId = r2->id;
        expect(crashed->markDispatched(dispatchedId).ok(), "dispatched");
        // The process "dies" here: the handle is dropped with both attempts open.
    }
    ws::ProviderBudgetLedger restarted(store);
    auto n = restarted.recoverInterrupted();
    expect(n.ok() && n.value() == 2, "two open attempts recovered");
    auto u = restarted.usage("study");
    expect(u.ok() && u->uncertainAttempts == 2 && u->openAttempts == 0, "recovered as uncertain");
    expect(u.ok() && u->knownCostMicros == 5'000'000, "charged at the worst case");
    auto late = restarted.settle(dispatchedId, ws::Settlement{ws::SettleOutcome::Completed, true, 1, 1, 1, ""});
    expect(!late.ok() && late.error().code == "ws.budget.state", "an uncertain attempt is never settled again");
    // The room left is 5 USD: a 5.000001 USD worst case is refused, 5 USD fits.
    expect(!restarted.reserve(worstCase(5'000'001)).ok(), "room W-1 refused after recovery");
    expect(restarted.reserve(worstCase(5'000'000)).ok(), "exact room admitted after recovery");
}

}  // namespace

MG_TEST_MAIN_ARGS(budget_limits_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "deadline") deadlineCase();
    else if (which == "provider_budget_concurrency") concurrencyCase();
    else if (which == "provider_budget_crash") crashCase();
    else {
        std::printf("usage: budget_limits_check deadline|provider_budget_concurrency|provider_budget_crash\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("budget_limits_check: OK (%s)\n", which.c_str());
    return 0;
}
