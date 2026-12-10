// One-way intraclass correlation ICC(1) of mg_oracle_stats_methods (MG-1048, FR-016). Shrout and Fleiss 1979 (Psychol
// Bull 86:420-428), case 1; McGraw and Wong 1996 for the average group size n0 with unequal groups.
#pragma once

#include "out.h"

#include <vector>

namespace sm {

// MSB = sum n_i (mean_i - grand)^2 / (k - 1); MSW = sum sum (x - mean_i)^2 / (N - k);
// n0 = (N - sum n_i^2 / N) / (k - 1); icc = (MSB - MSW) / (MSB + (n0 - 1) MSW), null with a reason when that
// denominator is 0. The caller refuses fewer than 2 groups, an empty group and N = k.
Result iccOneway(const std::vector<std::vector<double>>& groups);

}  // namespace sm
