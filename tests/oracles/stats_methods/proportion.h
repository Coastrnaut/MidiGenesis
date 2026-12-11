// Proportion methods of mg_oracle_stats_methods (MG-1047): Wilson, Clopper-Pearson, rule of three, exact binomial,
// exact McNemar, Fisher exact and the paired Newcombe score interval. Standard C++20 only; no product code.
#pragma once

#include "out.h"

#include <cstdint>
#include <string>

namespace sm {

// Wilson score limits (Wilson 1927) of k / n at z; k = 0 gives low = 0 and k = n gives high = 1 exactly. n > 0.
void wilsonLimits(std::int64_t k, std::int64_t n, double z, double& low, double& high);

Result wilsonCi(std::int64_t k, std::int64_t n, double z);
Result clopperPearsonCi(std::int64_t k, std::int64_t n, double level);
Result ruleOfThree(std::int64_t n);
Result exactBinomial(std::int64_t k, std::int64_t n, double p0);
Result exactMcnemar(std::int64_t b, std::int64_t c, const std::string& alternative);
Result fisherExact(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d);
// Newcombe 1998 paired score at 95%: method 10 (corrected phi; MG-1129) and method 8 (plain phi).
Result newcombePairedScore(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d);
Result newcombePairedScoreM8(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d);

}  // namespace sm
