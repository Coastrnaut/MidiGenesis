// MG-1330 (CAP-0044): the uncached-equivalent counter and the worst case of a cached request. Planted usage only.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/ai/uncached_equivalent.h"

namespace {
using namespace mg::ai;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) std::printf("FAIL %s\n", what.c_str()), ++failures;
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

PriceTable prices(std::optional<double> write, std::optional<double> read) {
    PriceTable t;
    (void)t.set({"m", 3.0, 15.0, write, read, "USD"});
    return t;
}

// Answers with the usage given beforehand.
class Fixed : public ModelProvider {
public:
    explicit Fixed(TokenUsage u) { reply.ok = true, reply.model = "m", reply.usage = u; }
    std::string name() const override { return "fixed"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest&) override { return ++sent, reply; }
    StructuredResponse reply;
    int sent = 0;
};

StructuredRequest request(const std::string& model) {
    StructuredRequest r;
    r.model = model;
    r.system = "stable";
    r.turns = {{"user", "hi", {}, {}, {}}};
    r.maxTokens = 50;
    return r;
}
}  // namespace

MG_TEST_MAIN(uncached_equivalent_check) {
    // 100 new, 1000 written and 2000 read from the cache, 50 out, at 3 and 15 per million: (3100 * 3 + 50 * 15) / 1e6.
    TokenUsage u;
    u.inputTokens = 100, u.cacheCreationInputTokens = 1000, u.cacheReadInputTokens = 2000, u.outputTokens = 50, u.reported = true;
    const PriceTable full = prices(3.75, 0.30);
    {
        Fixed inner(u);
        BudgetedProvider budget(inner, {}, full);
        check(budget.send(request("m")).ok, "sent");
        const auto total = uncachedEquivalentOf(budget.ledger(), full);
        check(near(total.amount, 0.010050), "uncached equivalent of reported usage");
        check(total.currency == "USD" && total.notCounted == 0, "currency and nothing left out");
        check(near(budget.ledger().totals().knownCost, (100 * 3.0 + 1000 * 3.75 + 2000 * 0.30 + 50 * 15.0) / 1e6), "booked cost is the cached one");
    }
    // No reported usage: the same worst case the budget charged.
    {
        Fixed inner(TokenUsage{});
        BudgetedProvider budget(inner, {}, full);
        (void)budget.send(request("m"));
        const auto& a = budget.ledger().attempts().at(0);
        check(a.chargedInput > 0 && a.chargedOutput == 50, "worst case charged");
        check(near(uncachedEquivalentOf(budget.ledger(), full).amount, (double(a.chargedInput) * 3 + 50 * 15) / 1e6), "worst case counted");
    }
    // A model without a price is counted apart, never as 0.
    {
        Fixed inner(u);
        inner.reply.model = "other";
        BudgetedProvider budget(inner, {}, full);
        (void)budget.send(request("other"));
        const auto total = uncachedEquivalentOf(budget.ledger(), full);
        check(total.notCounted == 1 && total.amount == 0, "unpriced request counted apart");
    }
    // Worst case of a cached request: the dearer of input and cache-write price; unknown without both cache prices.
    auto cached = request("m");
    cached.cachePrefix = true;
    const double plain = preflightEstimate(request("m"), full, "m").cost.amount;
    const auto est = preflightEstimate(cached, full, "m");
    check(est.cost.known && near(est.cost.amount, (double(est.inputTokens) * 3.75 + 50 * 15) / 1e6) && est.cost.amount > plain, "dearer write price used");
    check(near(preflightEstimate(cached, prices(1.0, 0.30), "m").cost.amount, plain), "a cheaper write price does not lower the check");
    check(!preflightEstimate(cached, prices(std::nullopt, 0.30), "m").cost.known, "no write price: unknown");
    check(!preflightEstimate(cached, prices(3.75, std::nullopt), "m").cost.known, "no read price: unknown");
    check(preflightEstimate(request("m"), prices(std::nullopt, std::nullopt), "m").cost.known, "uncached request needs no cache price");
    {
        Fixed inner(u);
        BudgetLimits l;
        l.maxCost = 1;
        BudgetedProvider budget(inner, l, prices(std::nullopt, std::nullopt));
        check(!budget.send(cached).ok && inner.sent == 0, "a cost limit refuses a cached request whose cost is unknown");
    }
    if (failures != 0) return 1;
    std::printf("uncached_equivalent_check: OK\n");
    return 0;
}
