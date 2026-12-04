// MG-832 (R6-256): core.r6_cancel_is_per_request (RP-178 F5-01). One cancel stops one request: a scripted slow provider
// behind the budget layer (and behind a forwarding decorator, as in the studio chain) is cancelled while a request is in
// flight; the next request is sent and answered. A cancel issued while nothing is in flight is consumed by exactly one
// request (refused, nothing sent). The cancelled request is never resent. Qt-free, no network, 0 USD.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <thread>

#include "midigenesis/ai/budget.h"
#include "slow_provider.h"

using namespace mg;
using namespace mg::r6test;

#define CP_CHECK(x) do { if (!(x)) { std::printf("r6_cancel_is_per_request_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = "slow-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}

// Sends on a worker thread and cancels `top` once the request is in flight at the provider.
ai::StructuredResponse sendAndCancelInFlight(ai::ModelProvider& top, SlowScriptedProvider& slow) {
    ai::StructuredResponse r;
    std::thread worker([&] { r = top.send(slowRequest()); });
    const bool inFlight = slow.waitInFlight(10000);
    top.cancel();
    worker.join();
    if (!inFlight) r.failure.message = "never in flight";
    return r;
}
}  // namespace

MG_TEST_MAIN(r6_cancel_is_per_request_check) {
    // US1 scenarios 1, 2, 4: cancel in flight, then the next request is sent and answered.
    {
        SlowScriptedProvider slow(30000);
        ai::BudgetedProvider budget(slow, {}, prices());
        const auto t0 = std::chrono::steady_clock::now();
        const auto first = sendAndCancelInFlight(budget, slow);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CP_CHECK(!first.ok);
        CP_CHECK(first.failure.kind == ai::FailureKind::Cancelled);
        CP_CHECK(ms < 2000);
        CP_CHECK(slow.cancels() == 1);
        CP_CHECK(slow.sends() == 1);
        // the stopped request was sent: recorded as sent (outcome unknown, worst case charged), never resent
        CP_CHECK(budget.ledger().attempts().size() == 1);
        CP_CHECK(budget.ledger().attempts().back().sent);
        std::thread releaser([&] { if (slow.waitInFlight(10000)) slow.release(); });
        const auto second = budget.send(slowRequest());
        releaser.join();
        CP_CHECK(second.ok);
        CP_CHECK(slow.sends() == 2);  // two requests made, two sends: nothing resent
        CP_CHECK(budget.ledger().attempts().size() == 2);
        CP_CHECK(budget.ledger().attempts().back().sent && budget.ledger().attempts().back().cost.known);
    }
    // US1 scenario 3: a cancel with nothing in flight is consumed by exactly one request.
    {
        SlowScriptedProvider slow(30000);
        ai::BudgetedProvider budget(slow, {}, prices());
        budget.cancel();
        const auto refused = budget.send(slowRequest());
        CP_CHECK(!refused.ok && refused.failure.kind == ai::FailureKind::Cancelled);
        CP_CHECK(refused.failure.message.find("nothing was sent") != std::string::npos);
        CP_CHECK(slow.sends() == 0);
        CP_CHECK(!budget.ledger().attempts().back().sent);
        std::thread releaser([&] { if (slow.waitInFlight(10000)) slow.release(); });
        const auto next = budget.send(slowRequest());
        releaser.join();
        CP_CHECK(next.ok);
        CP_CHECK(slow.sends() == 1);
    }
    // Studio-like chain: forwarding decorator over the budget over another decorator over the adapter. The reset reaches
    // the adapter's own sticky flag, so the next request is not refused there either.
    {
        SlowScriptedProvider slow(30000);
        ForwardingDecorator inner(slow);
        ai::BudgetedProvider budget(inner, {}, prices());
        ForwardingDecorator top(budget);
        const auto first = sendAndCancelInFlight(top, slow);
        CP_CHECK(first.failure.kind == ai::FailureKind::Cancelled);
        CP_CHECK(!slow.cancelFlag());  // consumed with the request it stopped
        std::thread releaser([&] { if (slow.waitInFlight(10000)) slow.release(); });
        const auto second = top.send(slowRequest());
        releaser.join();
        CP_CHECK(second.ok);
        CP_CHECK(slow.sends() == 2);
        // a third request after an idle period needs no reset and goes through as well
        std::thread releaser2([&] { if (slow.waitInFlight(10000)) slow.release(); });
        const auto third = top.send(slowRequest());
        releaser2.join();
        CP_CHECK(third.ok && slow.sends() == 3);
    }
    // The scripted mock adapter itself (ScriptedModelProvider) clears its flag on reset as well.
    {
        ai::StructuredResponse ok;
        ok.ok = true;
        ok.text = "{}";
        ok.stopReason = ai::StopReason::EndTurn;
        ai::ScriptedModelProvider mock("scripted", slowCaps(), {ok});
        ai::BudgetedProvider budget(mock, {}, prices());
        budget.cancel();
        CP_CHECK(!budget.send(slowRequest()).ok);
        CP_CHECK(budget.send(slowRequest()).ok);
        CP_CHECK(mock.calls() == 1);
    }
    std::printf("r6_cancel_is_per_request_check: OK\n");
    return 0;
}
