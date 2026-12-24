// MG-1336: the dated spend tariff (`mg.spend_tariff/1`) and its fixed-point pricing of one request's reported usage
// (specs/1336-mg-1336-privacy-provider-spend-ledger-operator-interact/contracts/spend-reconcile.md "Amounts"). The one
// owner of this pricing: MG-1337's cost records reuse it and add no second tariff parser. Qt-free, offline, never throws.
//
//   classes          = sum_c ceil(count_c * rate_c / 1e6)     c in input, cache_read, cache_write_5m, cache_write_1h, output
//   billed           = ceil(batch_factor * classes) + fees     (the batch factor applied once, fees after the discount)
//   uncached classes = sum_{c input side} ceil(count_c * rate_input / 1e6) + ceil(output * rate_output / 1e6)
//   uncached_equiv   = uncached classes + fees                 (no discount; the B_ue of MG-1153)
// Rates are integer micro-USD per million tokens; every addition and product is checked (spend.overflow).
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// The usage classes in file order, and the tier columns of the MG-1153 usage file.
const std::vector<std::string>& spendUsageClasses();
const std::vector<std::string>& spendTierColumns();

struct SpendTariff {
    std::string dated;                              // the tariff's date, e.g. 2026-12-01
    std::map<std::string, std::int64_t> rates;      // class -> micro-USD per million tokens (all five classes)
    std::map<std::string, std::map<std::string, Rational>> tiers;  // tier column -> priced value -> factor
    std::map<std::string, std::int64_t> fees;       // fee name -> micro-USD per unit
};

// Strict `mg.spend_tariff/1`: {schema, dated, rates: {five classes}, tiers: {column: {value: "n/d"}}, fees: {name:
// micros}}; no unknown key. Only batch_tier values may carry a factor other than 1/1 (any other tier factor would
// price a class silently). spend_tariff.invalid naming the field.
Result<SpendTariff> parseSpendTariff(std::string_view text);

// One request's reported usage: the five class counts, the four tier values and the fee items (name, count).
struct SpendUsage {
    std::map<std::string, std::int64_t> counts;
    std::map<std::string, std::string> tiers;
    std::vector<std::pair<std::string, std::int64_t>> fees;
};

// The priced parts of one request. `unpriced` names every tier value ("tier:<column>=<value>") or fee ("fee:<name>")
// the tariff does not price; when it is not empty the bill is unknown and must never be taken as 0.
struct SpendPricing {
    std::int64_t classesMicros = 0;          // before the batch factor
    std::int64_t uncachedClassesMicros = 0;  // every input-side token at the plain input rate, plus output
    std::int64_t feesMicros = 0;
    Rational batchFactor{1, 1};
    bool batchDiscounted = false;            // the request's batch tier carries a factor other than 1/1
    std::vector<std::string> unpriced;
};

// ceil(count * ratePerMillion / 1e6), checked (spend.overflow; spend.invalid for a negative input).
Result<std::int64_t> classMicros(std::int64_t count, std::int64_t ratePerMillion);
// The priced parts of `usage` under `tariff` (spend.overflow, spend.invalid).
Result<SpendPricing> priceUsage(const SpendTariff& tariff, const SpendUsage& usage);
// ceil(batchFactor * classes) + fees (spend.overflow; spend.unpriced when anything is unpriced).
Result<std::int64_t> billedMicros(const SpendPricing& pricing);
// uncached classes + fees (spend.overflow; spend.unpriced when a fee is unpriced).
Result<std::int64_t> uncachedEquivalentMicros(const SpendPricing& pricing);

}  // namespace mg::ai
