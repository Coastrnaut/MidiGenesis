// MG-1888 AC-2: a richer synthetic calibration set lowers the number of degenerate bands in every calibrated style, and
// a band that is still degenerate stays flagged with the advisory fit. The check fails on an unflagged degenerate band
// (or a flagged band that is not degenerate) and when a style's count does not drop; it does not fail merely because
// some bands stay degenerate (a metric may be constant by construction).
// Contract: specs/1888-mg-1888-evaluation-metric-catalog-and-calibration-researcher-persist/contracts/calibration-v2.md
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/core/project.h"

using namespace mg;
namespace an = mg::analysis;

#define CD_CHECK(x) do { if (!(x)) { std::printf("calibration_degenerate_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Counts { int sufficient = 0, degenerate = 0; };

std::map<std::string, Counts> countsOf(const an::CalibrationProfile& p) {
    std::map<std::string, Counts> m;
    for (const auto& t : p.targets) {
        if (!t.sufficient) continue;
        ++m[t.style].sufficient;
        if (an::degenerateBand(t)) ++m[t.style].degenerate;
    }
    return m;
}

}  // namespace

MG_TEST_MAIN(calibration_degenerate_check) {
    // ---- the original set is unchanged (same report on every call) and the richer set starts with it ----
    const auto v1 = an::syntheticCalibrationSet();
    const auto rich = an::richCalibrationSet();
    CD_CHECK(v1.size() == 36);
    CD_CHECK(rich.size() == v1.size() * 6);
    std::set<std::string> ids;
    for (std::size_t i = 0; i < rich.size(); ++i) {
        CD_CHECK(ids.insert(rich[i].id).second);
        CD_CHECK(!rich[i].provenance.empty());
        if (i < v1.size()) CD_CHECK(rich[i].id == v1[i].id && projectText(rich[i].composition) == projectText(v1[i].composition));
    }
    for (std::size_t k = 0; k < v1.size(); ++k)
        for (int e = 0; e < 5; ++e) {
            const auto& r = rich[v1.size() + k * 5 + static_cast<std::size_t>(e)];
            CD_CHECK(r.id.rfind(v1[k].id + "_", 0) == 0 && r.style == v1[k].style && r.split == v1[k].split);
            CD_CHECK(projectText(r.composition) != projectText(v1[k].composition));
        }
    auto p1 = an::calibrateMetrics(v1);
    auto p1again = an::calibrateMetrics(an::syntheticCalibrationSet());
    CD_CHECK(p1.ok() && p1again.ok());
    CD_CHECK(an::calibrationReportJson(p1.value()) == an::calibrationReportJson(p1again.value()));
    auto p2 = an::calibrateMetrics(rich);
    CD_CHECK(p2.ok());
    CD_CHECK(p2.value().styles == p1.value().styles);

    // ---- US1: fewer degenerate bands in every style ----
    const auto c1 = countsOf(p1.value()), c2 = countsOf(p2.value());
    CD_CHECK(c1.size() == 3 && c2.size() == 3);
    // SC-003: the original set's report stays as it is. Pinned as degenerate and sufficient bands in each style (2026-12-29); the counts in
    // the spec (35 of 94, 43 of 95, 25 of 95) are of a smaller metric catalogue. A new metric changes these numbers on purpose.
    const std::map<std::string, std::pair<int, int>> pinned = {{"pop_rock", {51, 132}}, {"common_practice", {57, 127}}, {"electronic", {43, 133}}};
    for (const auto& [style, want] : pinned) CD_CHECK(c1.count(style) && c1.at(style).degenerate == want.first && c1.at(style).sufficient == want.second);
    for (const auto& [style, a] : c1) {
        const auto& b = c2.at(style);
        std::printf("%s: original set %d of %d degenerate; richer set %d of %d degenerate\n", style.c_str(), a.degenerate, a.sufficient,
                    b.degenerate, b.sufficient);
        CD_CHECK(b.degenerate < a.degenerate);
    }

    // ---- US2: every degenerate band is flagged with the advisory fit; no other band is flagged ----
    int flagged = 0, calibrated = 0;
    for (const auto& ref : rich) {
        if (ref.split != an::CalibrationSplit::HeldOut) continue;  // one song per held-out piece is enough to read every band
        for (const auto& v : an::computeSymbolicMetrics(ref.composition)) {
            const auto* t = an::findTarget(p2.value(), ref.style, v.id);
            const auto f = an::styleFit(v, p2.value(), ref.style);
            CD_CHECK(f.target == t);
            const bool degenerate = t && t->sufficient && t->high - t->low <= 2.0 * an::kCalibrationBandMargin + 1e-9;
            CD_CHECK(f.degenerate == degenerate);  // an unflagged degenerate band (or a flagged spread band) fails here
            if (degenerate) {
                CD_CHECK(!f.calibrated && f.fit == an::interpretMetric(v, ref.style));
                ++flagged;
            } else if (t && t->sufficient) {
                CD_CHECK(f.calibrated && f.fit == an::interpretCalibrated(v, p2.value(), ref.style));
                ++calibrated;
            } else {
                CD_CHECK(!f.calibrated);
            }
        }
    }
    CD_CHECK(calibrated > 0);
    std::printf("calibration_degenerate_check: OK (%d flagged degenerate readings, %d calibrated readings)\n", flagged, calibrated);
    return 0;
}
