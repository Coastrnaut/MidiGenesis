#pragma once
// MG-1330 (CAP-0044, AC-2): what requests would have cost with nothing cached. Every input token (new, cache write, cache
// read) counts at the input price and every output token at the output price (the B_ue definition of MG-1153). Computed
// from the budget ledger's attempts, so it cannot disagree with what was booked. Pure C++20, Qt-free, no I/O.
#include <cstdint>
#include <string>

#include "midigenesis/ai/budget.h"

namespace mg::ai {

struct UncachedEquivalent {
    double amount = 0;
    std::string currency;
    int notCounted = 0;  // requests without a known price; never counted as 0
};

CostEstimate uncachedEquivalentCost(std::int64_t inputTokens, std::int64_t outputTokens, const PriceTable& prices, const std::string& model);
void addUncachedEquivalent(UncachedEquivalent& total, const CostEstimate& cost);
UncachedEquivalent uncachedEquivalentOf(const BudgetLedger& ledger, const PriceTable& prices);

}  // namespace mg::ai
