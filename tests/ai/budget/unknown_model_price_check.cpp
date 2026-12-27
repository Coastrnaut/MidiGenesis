// MG-4969 FR-008: what a paid answer of another model costs in the two budget layers. A model that has a price here is booked at
// its own price. For a model without a price, or an answer that names none, the price can't be known: the worst case that was held
// for the request stays booked, and the record says so. A connection that never names its model (a local server, a mock) stays as it
// is. Red before the repair: the price of the model that was asked for was booked. Scripted provider, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "budget_mock.h"
#include "midigenesis/ai/spend_record.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::r6budget;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("unknown_model_price_check: FAIL %s\n", what.c_str());
}

ai::PriceTable twoPrices() {
    ai::PriceTable t = prices();  // mock-model: 3 and 15 per million tokens
    (void)t.set(ai::ModelPrice{"dear-model", 30.0, 150.0, std::nullopt, std::nullopt, "USD"});
    return t;
}

ai::StructuredResponse from(const std::string& model) {
    auto r = okReply(20, 50);
    r.model = model;
    return r;
}
constexpr double kAsked = 0.00081, kDear = 0.0081;  // 20 x 3 + 50 x 15 and 20 x 30 + 50 x 150 micro-USD

bool same(double a, double b) { return a > b - 1e-9 && a < b + 1e-9; }

void sessionLayer() {
    struct Case {
        const char* what;
        std::string served;
        bool named;  // the connection's answers must name their model
        double cost;  // 0: the worst case
    };
    const double worst = ai::preflightEstimate(request("critic", 1000), twoPrices(), "mock-model").cost.amount;
    check(worst > 0.015, "the worst case holds the whole answer");
    for (const Case& c : {Case{"the model asked for", "mock-model", true, kAsked}, Case{"a dearer model", "dear-model", true, kDear},
                          Case{"a model without a price", "strange-model", true, 0}, Case{"no name", "", true, 0},
                          Case{"no name, on a connection that never names one", "", false, kAsked}}) {
        ai::ScriptedModelProvider mock("mock", caps(), {from(c.served), okReply()});
        ai::BudgetLimits l;
        const double expected = c.cost > 0 ? c.cost : worst;
        l.maxCost = expected + worst * 0.5;  // a second request fits only when less than the worst case was booked
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, twoPrices(), {}, &clock);
        b.expectNamedModel(c.named);
        std::optional<ai::SpendRecord> spend;
        b.setSpendRecorder([&](const ai::SpendObservation& o) {
            auto s = ai::makeSpendRecord(o, {});
            check(s.ok(), std::string(c.what) + ": the cost record is made");
            if (s.ok()) spend = std::move(s).take();
            return okStatus();
        });
        check(b.send(request("critic", 1000)).ok, std::string(c.what) + ": the answer arrives");
        const auto t = b.ledger().totals();
        std::printf("%s: booked %.6f, expected %.6f\n", c.what, t.knownCost, expected);
        check(same(t.knownCost, expected), std::string(c.what) + ": the cost");
        check(t.unknownCostAttempts == 0, std::string(c.what) + ": counted against the limit, not left out");
        const std::string reason = b.ledger().attempts().back().cost.reason;
        check((reason.find("cost unknown") == 0) == (c.cost == 0), std::string(c.what) + ": the record says that the cost isn't known: " + reason);
        check(t.outputTokens == 50, std::string(c.what) + ": the tokens stay as reported");
        check(spend && (spend->outcome == ai::SpendOutcome::Unpriced) == (c.cost == 0), std::string(c.what) + ": the run's cost record");
        const auto second = b.send(request("critic", 1000));
        check(!second.ok && second.failure.code == "budget.cost" && mock.calls() == 1, std::string(c.what) + ": the limit counts it, nothing more is sent");
    }
    // A connection that has named its model once is expected to go on naming it.
    ai::ScriptedModelProvider mock("mock", caps(), {okReply(20, 50), from("")});
    FakeClock clock;
    ai::BudgetedProvider b(mock, {}, twoPrices(), {}, &clock);
    check(b.send(request("critic", 1000)).ok && b.send(request("critic", 1000)).ok, "two answers");
    check(same(b.ledger().totals().knownCost, kAsked + worst), "the second answer names no model any more: the worst case");
}

void songLayer() {
    struct Case {
        const char* what;
        std::string served;
        bool named;
        std::int64_t micros;  // 0: the reservation stays
    };
    for (const Case& c : {Case{"the model asked for", "mock-model", true, 810}, Case{"a dearer model", "dear-model", true, 8100},
                          Case{"a model without a price", "strange-model", true, 0}, Case{"no name", "", true, 0},
                          Case{"no name, on a connection that never names one", "", false, 810}}) {
        const std::string what = std::string("song: ") + c.what;
        ws::MemoryWorkspaceStore store;
        if (!ws::WorkspaceService::create(store, "price").ok()) return check(false, "an in-memory song");
        ws::ProviderBudgetLedger ledger(store);
        check(ledger.openSession("s", ws::BudgetLimitValues{}).ok(), "a session");
        ws::DirectBudgetPort port(store);
        ai::ScriptedModelProvider mock("mock", caps(), {from(c.served), okReply(20, 50), from("")});
        ws::PersistentBudgetProvider p(mock, port, ws::BudgetBinding{"s", "critic", "prof_test", ""}, twoPrices());
        p.expectNamedModel(c.named);
        check(p.send(request("critic", 1000)).ok, what + ": the answer arrives");
        const auto held = p.reservationFor(request("critic", 1000)).costMicros;
        auto a = ledger.attempts("s");
        if (!a.ok() || a->size() != 1 || !held) return check(false, what + ": one attempt with a reservation");
        check(a->back().usageKnown && *a->back().outputTokens == 50, what + ": the tokens stay as reported");
        check(c.micros > 0 ? a->back().costMicros == c.micros : !a->back().costMicros, what + ": the record's cost");
        const std::int64_t counted = c.micros > 0 ? c.micros : *held;
        std::printf("%s: counted %lld, expected %lld\n", what.c_str(), static_cast<long long>(ledger.usage("s")->knownCostMicros), static_cast<long long>(counted));
        check(ledger.usage("s")->knownCostMicros == counted, what + ": what the limit counts");
        check(p.send(request("critic", 1000)).ok && p.send(request("critic", 1000)).ok, what + ": two more answers");
        check(ledger.usage("s")->knownCostMicros == counted + 810 + *held, what + ": after a named answer, one without a name keeps its reservation");
    }
}
}  // namespace

MG_TEST_MAIN(unknown_model_price_check) {
    sessionLayer();
    songLayer();
    if (failures == 0) std::printf("unknown_model_price_check: OK\n");
    return failures == 0 ? 0 : 1;
}
