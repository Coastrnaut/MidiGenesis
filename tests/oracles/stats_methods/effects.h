// Effect rows of mg_oracle_stats_methods (MG-1083j): McNemar odds ratio, the unpaired Newcombe score difference, the
// design effect and the effective sample size. Standard C++20 only; written from the cited sources (PROTOCOL.md).
#pragma once

#include "out.h"

#include <cstdint>

namespace sm {

// Conditional exact odds ratio of a paired 2x2 table (Breslow and Day 1980; Agresti 2013 §11.1): estimate b / c and
// limits p / (1 - p) of the Clopper-Pearson limits of b of b + c at the level. An infinite value (c = 0, or an upper
// Clopper-Pearson limit of 1) and the undefined estimate at b = c = 0 are null with a reason.
Result mcnemarOddsRatio(std::int64_t b, std::int64_t c, double level);

// Newcombe 1998 (Stat Med 17:873-890) method 10: d = p1 - p2 with Wilson score limits (l_i, u_i) of each arm at z;
// low = d - sqrt((p1 - l1)^2 + (u2 - p2)^2), high = d + sqrt((u1 - p1)^2 + (p2 - l2)^2). Null with a reason when an arm
// is empty. z = 1.959963984540054 at level 0.95, else Phi^-1(1 - (1 - level) / 2).
Result newcombeUnpairedScore(std::int64_t k1, std::int64_t n1, std::int64_t k2, std::int64_t n2, double level);

// Kish 1965: design effect 1 + (m - 1) icc for clusters of size m.
Result designEffect(double clusterSize, double icc);

// Kish 1965: effective sample size units / (1 + (m - 1) icc).
Result effectiveN(double units, double clusterSize, double icc);

}  // namespace sm
