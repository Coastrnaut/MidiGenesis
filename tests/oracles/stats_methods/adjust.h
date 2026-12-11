// Multiple-testing adjustments of mg_oracle_stats_methods (MG-1048): Holm 1979 step-down and Benjamini-Hochberg 1995
// step-up. Standard C++20 only; written from the papers' definitions, shares no code with the product (PROTOCOL.md).
#pragma once

#include "out.h"

#include <vector>

namespace sm {

// Adjusted p in input order and the number of hypotheses with adjusted p <= alpha (Holm) or <= q (BH).
// Ties in p keep the original order (stable sort by (p, index)). holmStep is the test-only planted defect: the
// multiplier of the i-th smallest p (1-based) becomes m - i instead of m - i + 1.
Result holm(const std::vector<double>& p, double alpha, bool holmStep);
Result bhFdr(const std::vector<double>& p, double q);

}  // namespace sm
