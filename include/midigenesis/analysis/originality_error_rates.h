#pragma once
// MG-3807: how often the originality screen erred on planted synthetic pairs, per mode. The counts are published here
// with the versions they belong to; backlog.r8_360.ac05_false_hits_and_misses builds the pairs, screens them again and
// compares. They say nothing about real music. Qt-free. Contract:
// specs/3807-mg-3807-originality-screen-approved-references-error-rates/contracts/error-rates.md.
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/json.h"

namespace mg::analysis {

struct ScreenErrorCounts {
    int falseHits = 0;  // pairs without a copy that were a hit
    int noCopyPairs = 0;
    int misses = 0;  // pairs with a copy that were clear
    int copyPairs = 0;
    bool operator==(const ScreenErrorCounts&) const = default;
};

// Measured at the default threshold kScreenDefaultThreshold.
ScreenErrorCounts publishedErrorCounts(ScreenMode mode);

// The report's `error_rates` block; `threshold` is the one of the present run. MG-2634: with `uncertainty` each of
// false_hits and misses also gives rate (count / of) and its 95% Wilson score interval (low, high, level 0.95, rule
// "wilson"); without it the block is unchanged.
Json errorRatesJson(ScreenMode mode, double threshold, bool uncertainty = false);

// MG-2634: {count, of, rate, low, high, level 0.95, rule "wilson"}; z = 1.959963984540054. `of` must be at least 1.
Json wilsonIntervalJson(int count, int of);

}  // namespace mg::analysis
