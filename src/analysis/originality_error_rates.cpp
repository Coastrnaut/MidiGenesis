// MG-3807: the published error counts of the originality screen (see originality_error_rates.h).
#include "midigenesis/analysis/originality_error_rates.h"

#include "midigenesis/analysis/originality_spans.h"
#include "midigenesis/analysis/similarity_representations.h"

#include <algorithm>
#include <cmath>

namespace mg::analysis {

// Measured by `mg_core_tests originality_error_rates_check measure`. Measure again after any change to a rule that
// decides an outcome.
ScreenErrorCounts publishedErrorCounts(ScreenMode mode) {
    switch (mode) {
        case ScreenMode::Top: return {10, 100, 100, 160};
        case ScreenMode::AllVoice: return {82, 100, 20, 160};
        case ScreenMode::Combined: return {9, 100, 20, 160};
    }
    return {};
}

Json wilsonIntervalJson(int count, int of) {
    const double z = 1.959963984540054, n = static_cast<double>(of), p = static_cast<double>(count) / n, z2 = z * z, d = 1.0 + z2 / n;
    const double centre = (p + z2 / (2.0 * n)) / d, half = z * std::sqrt(p * (1.0 - p) / n + z2 / (4.0 * n * n)) / d;
    Json j = Json::object();
    j["count"] = static_cast<std::int64_t>(count);
    j["of"] = static_cast<std::int64_t>(of);
    j["rate"] = p;
    j["low"] = std::clamp(centre - half, 0.0, p);   // rounding must not put the low end above the rate (0 of n)
    j["high"] = std::clamp(centre + half, p, 1.0);  // nor the high end below it (n of n)
    j["level"] = 0.95;
    j["rule"] = "wilson";
    return j;
}

Json errorRatesJson(ScreenMode mode, double threshold, bool uncertainty) {
    const ScreenErrorCounts counts = publishedErrorCounts(mode);
    const auto share = [uncertainty](int count, int of) {
        if (uncertainty && of > 0) return wilsonIntervalJson(count, of);  // MG-2634
        Json j = Json::object();
        j["count"] = static_cast<std::int64_t>(count);
        j["of"] = static_cast<std::int64_t>(of);
        return j;
    };
    Json r = Json::object();
    Json detector = Json::object();
    detector["name"] = kScreenDetectorName;
    detector["version"] = kScreenDetectorVersion;
    Json rules = Json::array();  // the rules that decide the outcome of this mode
    if (mode == ScreenMode::Combined) {
        rules.push(kSpanVersion);
    } else {
        rules.push(kScreenDetectorVersion);
        rules.push(kScreenRunVersion);
        if (mode == ScreenMode::AllVoice) rules.push(kSimilarityReprVersion);
    }
    detector["outcome_rules"] = std::move(rules);
    r["detector"] = std::move(detector);
    r["mode"] = screenModeName(mode);
    r["basis"] = "measured on planted synthetic pairs made for this test, songs of at most 100 notes; these are not error rates for real music, and a longer song has more hits by chance";
    r["threshold"] = kScreenDefaultThreshold;
    r["threshold_matches"] = threshold == kScreenDefaultThreshold;
    r["false_hits"] = share(counts.falseHits, counts.noCopyPairs);
    r["false_hits"]["meaning"] = "pairs without a copy that the screen called a hit, of all pairs without a copy";
    r["misses"] = share(counts.misses, counts.copyPairs);
    r["misses"]["meaning"] = "pairs with a copy that the screen called clear, of all pairs with a copy";
    r["adjudication"] =
        "known by construction: a pair has a copy when the song was built from a passage of the reference of at least 8 notes "
        "and 8 beats, at any transposition, in any voice or track, with any rhythm, with at most a quarter of the notes changed "
        "or added; every other pair has none";
    return r;
}

}  // namespace mg::analysis
