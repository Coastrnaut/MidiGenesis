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

// The report's `error_rates` block; `threshold` is the one of the present run.
Json errorRatesJson(ScreenMode mode, double threshold);

}  // namespace mg::analysis
