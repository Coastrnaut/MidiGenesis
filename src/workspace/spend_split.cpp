// MG-1314: the billed / booked / released split of a budget session's attempts (spend_split.h).
#include "midigenesis/workspace/spend_split.h"

namespace mg::ws {

std::string_view chargeBasisName(ChargeBasis b) {
    switch (b) {
        case ChargeBasis::Released: return "released";
        case ChargeBasis::Billed: return "billed";
        case ChargeBasis::Booked: return "booked";
    }
    return "booked";
}

ChargeBasis chargeBasis(const ProviderAttemptRecord& a) {
    // The same branches as attemptCharge (provider_budget.cpp): released attempts cost nothing; an attempt still open,
    // uncertain or cancelled after sending is charged at its reservation; a settled one at its reported cost when there is
    // one, else at its reservation.
    if (a.state == AttemptState::FailedUnsent || (a.state == AttemptState::Cancelled && !a.dispatched)) return ChargeBasis::Released;
    switch (a.state) {
        case AttemptState::Reserved:
        case AttemptState::Dispatched:
        case AttemptState::Uncertain:
        case AttemptState::Cancelled:
            return ChargeBasis::Booked;
        default:
            break;
    }
    // Settled without reported usage: booked (data-model.md ChargeBasis). The ledger keeps a cost only with reported usage,
    // so a cost here comes from an older row; it is still not billed (the amount stays the ledger's charge).
    if (!a.usageKnown) return ChargeBasis::Booked;
    if (a.costMicros) return ChargeBasis::Billed;          // attemptCharge takes the reported cost
    if (a.reservedCostMicros) return ChargeBasis::Booked;  // attemptCharge takes the reservation's cost
    return ChargeBasis::Billed;                            // reported usage, no cost known at all: billed, unknown cost
}

SpendSplit spendSplit(const std::vector<ProviderAttemptRecord>& attempts) {
    SpendSplit s;
    for (const auto& a : attempts) {
        const ChargeBasis b = chargeBasis(a);
        if (b == ChargeBasis::Released) {
            ++s.released;
            continue;
        }
        SpendGroup& g = b == ChargeBasis::Billed ? s.billed : s.booked;
        ++g.attempts;
        const auto c = attemptCharge(a);
        if (c.costMicros) g.knownCostMicros += *c.costMicros;
        else ++g.unknownCostAttempts;
    }
    return s;
}

}  // namespace mg::ws
