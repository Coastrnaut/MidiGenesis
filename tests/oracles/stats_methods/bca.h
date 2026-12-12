// BCa interval of the mean paired difference in mg_oracle_stats_methods (MG-1048, FR-015). Efron 1987 (JASA
// 82:171-185); Efron and Tibshirani 1993 section 14.3: bias correction z0 from the share of resample means strictly
// below the estimate, acceleration from the jackknife leave-one-out means, adjusted levels through normal.h, bounds by
// the type 7 quantile of the same resamples. Percentile fallback below 20 non-zero differences or when z0 is undefined.
#pragma once

#include "out.h"

#include <vector>

namespace sm {

constexpr int kBcaMinNonZero = 20;

// means: the resample means of the same index matrix, in row order.
Result bcaCi(const std::vector<double>& diffs, const std::vector<double>& means, double level);

}  // namespace sm
