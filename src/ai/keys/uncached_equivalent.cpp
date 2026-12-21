// MG-1330: uncached-equivalent counter (see uncached_equivalent.h).
#include "midigenesis/ai/uncached_equivalent.h"

namespace mg::ai {

CostEstimate uncachedEquivalentCost(std::int64_t inputTokens, std::int64_t outputTokens, const PriceTable& prices, const std::string& model) {
    TokenUsage u;
    u.inputTokens = inputTokens;
    u.outputTokens = outputTokens;
    return estimateCost(u, prices, model);
}

void addUncachedEquivalent(UncachedEquivalent& total, const CostEstimate& cost) {
    if (!cost.known) {
        ++total.notCounted;
        return;
    }
    total.amount += cost.amount;
    if (!cost.currency.empty()) total.currency = cost.currency;
}

UncachedEquivalent uncachedEquivalentOf(const BudgetLedger& ledger, const PriceTable& prices) {
    UncachedEquivalent total;
    for (const AttemptRecord& a : ledger.attempts()) {
        // The charged input already holds every input class; an attempt charged nothing (not sent, refused) adds nothing.
        if (a.chargedInput == 0 && a.chargedOutput == 0) continue;
        addUncachedEquivalent(total, uncachedEquivalentCost(a.chargedInput, a.chargedOutput, prices, a.model));
    }
    return total;
}

}  // namespace mg::ai
