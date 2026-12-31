#pragma once
// MG-1314: billed spend apart from booked reservations. Every attempt of a budget session is in exactly one of three groups,
// decided by the same rule that decides its charge (attemptCharge, MG-485): released (no charge: failed before sending or
// cancelled before sending), booked (charged at its worst-case reservation: reserved, dispatched, uncertain, cancelled after
// sending, settled without reported usage, or settled with reported tokens but no reported cost while a reservation cost
// exists) or billed (settled with reported usage and charged at that usage's cost, or with no cost known at all).
// Contract: specs/1314-mg-1314-privacy-provider-spend-ledger-musician-present/contracts/spend-split.md. Derived from stored
// attempt rows only (no stored field); pure and read-only. Part of mg_core: no Qt, no network, no writes.
#include <cstdint>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"

namespace mg::ws {

enum class ChargeBasis { Released, Billed, Booked };
std::string_view chargeBasisName(ChargeBasis b);  // released | billed | booked
ChargeBasis chargeBasis(const ProviderAttemptRecord& a);

struct SpendGroup {
    int attempts = 0;
    std::int64_t knownCostMicros = 0;  // sum of attemptCharge(a).costMicros where known; a lower bound when unknown > 0
    int unknownCostAttempts = 0;
};
// Invariants: billed.knownCostMicros + booked.knownCostMicros == sumUsage(..).knownCostMicros (released attempts cost 0);
// billed.unknownCostAttempts + booked.unknownCostAttempts == sumUsage(..).unknownCostAttempts;
// billed.attempts + booked.attempts + released == attempts.size().
struct SpendSplit {
    SpendGroup billed, booked;
    int released = 0;
};
SpendSplit spendSplit(const std::vector<ProviderAttemptRecord>& attempts);

}  // namespace mg::ws
