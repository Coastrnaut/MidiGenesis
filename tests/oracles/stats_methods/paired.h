// Paired exact methods of mg_oracle_stats_methods (MG-1047): Wilcoxon signed-rank, sign test, Hodges-Lehmann.
// Standard C++20 only; shares no code with the product (rule R2: separate methods, see PROTOCOL.md).
#pragma once

#include "out.h"

#include <vector>

namespace sm {

enum class ZeroRule { Wilcox, Pratt };
enum class WilcoxonAlgorithm { Auto, Polynomial };

constexpr int kEnumerationMax = 25;   // full 2^m enumeration up to here
constexpr int kNonZeroMax = 500;      // polynomial method up to here; refused above

// tiesOrdinal is the test-only planted defect (ordinal ranks for tied |d| in order of appearance).
Result wilcoxonSignedRankExact(const std::vector<double>& diffs, ZeroRule rule, WilcoxonAlgorithm algorithm,
                               bool tiesOrdinal);
// MG-1919: matched-pairs rank-biserial r = (W+ - W-) / (W+ + W-) over the non-zero differences (mid-ranks; Pratt:
// zeros ranked, then dropped); null with a reason when W+ + W- = 0 (Kerby 2014; Pratt 1959).
Result rankBiserial(const std::vector<double>& diffs, ZeroRule rule);
Result signTest(const std::vector<double>& diffs);
Result hodgesLehmann(const std::vector<double>& diffs);
Result hodgesLehmannCi(const std::vector<double>& diffs);

// The 97.5% standard normal quantile to double precision (cited constant, constants.txt).
constexpr double kZ975 = 1.959963984540054;

}  // namespace sm
