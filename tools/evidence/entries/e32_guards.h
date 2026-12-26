// E32 non-finite guards (Round 8, branch round8/e32-nonfinite). RC1's E32 run of record ended not_run "analysis_error:
// RuntimeError" because the cross-fit threshold of fold A was k = +inf (no finite candidate kept the intended-reuse
// false-flag rate of the fold at or below REUSE_RATE; the analysis declares k = inf a valid candidate that flags nothing)
// and that inf reached the canonical JSON writer, which refuses a non-finite number. These helpers write every
// non-finite value of the E32 result as JSON null with a status (k_status infinite for an infinite threshold,
// not_estimable elsewhere) and a reason; the analysis keeps computing with the value itself (k = inf still flags
// nothing), so finite results are unchanged byte for byte.
#pragma once

#include "midigenesis/core/json.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::entries::e32guards {

// The number itself when finite, else JSON null.
mg::Json finiteOrNull(double x);

// The calibrated threshold `k` of `fold` as written under thresholds.<fold>.k (and primary.thresholds.<fold>): the
// number when finite; for k = +inf or -inf the object `o` gets k null, k_status "infinite" and k_reason (research ruling
// 2026-12-10 section 25); for a NaN k it gets k null, k_status "not_a_number" and k_reason.
void writeThreshold(mg::Json& o, double k, const std::string& fold, double reuseRate);

// RT-C18-1 (secondary.rt_c18_1): the Mann-Whitney AUC of the positive over the intended-reuse pair scores against
// `limit`. An empty group or a non-finite AUC gives auc null, upheld null, status not_estimable and a reason.
mg::Json rtAuc(const std::vector<double>& positive, const std::vector<double>& reuse, double limit);

// t_interval(): mean +/- t(df) sd / sqrt(n) as [lo, hi] and the SD. Fewer than two values, or a non-finite bound, give
// a null interval (the SD is then NaN when n < 2).
std::pair<mg::Json, double> tInterval(const std::vector<double>& vals, double level = 0.95);

// MG-5009: what one result of the screen says about a pair. Found: "hit" (the planted records of an old simulator say "flagged"; no
// product build writes that word here). NotFound: "clear". NotCompared: "not_all_compared", "not_compared" or "not_screened"; the pair
// counts as not found and is counted apart. Unknown: any other word, which stops the analysis.
enum class ScreenWord { Found, NotFound, NotCompared, Unknown };
ScreenWord screenWord(const mg::Json& outcome);

// MG-5009: `pairs_not_compared` {guard {planted, negative}, screen {planted, negative}} from the four counts in that order: pairs
// without a measured value, and pairs with a result NotCompared. Absent when all four are 0, so such a result keeps its bytes.
void countNotCompared(mg::Json& secondary, const std::array<std::int64_t, 4>& counts);

}  // namespace mgevidence::entries::e32guards
