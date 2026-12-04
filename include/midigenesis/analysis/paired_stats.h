#pragma once
// MG-285 paired statistics for the preregistered round-2 analysis (docs/lab/engineering/protocol/preregistration-v1.json, details in
// draft v2): Wilcoxon signed-rank test on paired differences (zero differences dropped, mid-ranks for ties, exact
// two-sided p from the permutation distribution of the observed tied ranks; normal approximation with tie
// correction only above kExactLimit non-zero pairs), Holm step-down correction over a fixed family (cells that were
// not run count as p = 1), matched-pairs rank-biserial correlation r = (W+ - W-) / (W+ + W-) and a percentile
// bootstrap interval of r over resampled pairs. Reused by MG-286 (benchmark) and MG-287 (metric validity).
// Pure C++20, no Qt, no network; deterministic per seed.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mg::stats {

inline constexpr int kExactLimit = 300;   // exact null distribution up to this many non-zero pairs

struct SignedRank {
    int pairs = 0;          // differences given (finite values only)
    int zeros = 0;          // |d| == 0, dropped
    int n = 0;              // non-zero pairs used
    double wPlus = 0.0;     // sum of (mid-)ranks of positive differences
    double wMinus = 0.0;    // sum of (mid-)ranks of negative differences
    double pTwoSided = 1.0; // 1 when n == 0
    bool exact = true;      // false when the normal approximation was used
    bool ties = false;      // tied absolute differences present
    double minAttainableP = 1.0;  // smallest two-sided p the design can reach (exact only; 2 / 2^n without ties)
};

// Non-finite differences are ignored (not counted in pairs).
SignedRank wilcoxonSignedRank(const std::vector<double>& diffs);
// (W+ - W-) / (W+ + W-); 0 when n == 0.
double rankBiserial(const SignedRank& s);

struct FamilyCell {
    std::string id;               // e.g. "O6:A1 vs A0"
    std::optional<double> p;      // empty = not run (counts as p = 1)
};
struct HolmResult {
    std::string id;
    double p = 1.0;               // raw p used (1 for not-run cells)
    bool run = false;
    double adjustedP = 1.0;       // Holm-adjusted p (running maximum of min(1, (m - i + 1) p(i)))
    bool rejected = false;        // step-down decision at alpha
};
// Results in input order. Ties in p are ordered by input position.
std::vector<HolmResult> holm(const std::vector<FamilyCell>& cells, double alpha);

// Hyndman-Fan definition 7 sample quantile (linear interpolation at (n - 1) p); NaN for an empty vector.
double quantile7(std::vector<double> values, double p);

struct BootstrapInterval {
    double estimate = 0.0;        // r on the original pairs
    double low = 0.0, high = 0.0; // percentile interval
    double level = 0.95;
    int resamples = 0;
    int degenerate = 0;           // resamples without a non-zero difference (r = 0 by convention)
    std::uint64_t seed = 0;
};
// Resamples the n differences with replacement (n draws per resample) using RandomStream(seed).
BootstrapInterval bootstrapRankBiserial(const std::vector<double>& diffs, int resamples, std::uint64_t seed, double level = 0.95);

double mean(const std::vector<double>& v);    // NaN when empty
double median(const std::vector<double>& v);  // NaN when empty

}  // namespace mg::stats
