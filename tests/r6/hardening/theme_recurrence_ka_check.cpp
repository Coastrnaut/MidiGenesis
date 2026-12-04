// MG-658 (R6-251): core.theme_recurrence_known_answers, direct test of MG-615 FR-005 (theme recurrence is unknown, with a
// reason, with no motifs, no sections, or no note tagged with a recorded motif) and FR-006 (otherwise the share of
// sections containing a note of the main theme; main theme = motif in the most sections, ties to the first recorded;
// the explanation names it; a note counts in a section when its onset is at or after the section's first tick and
// before the next section's first tick). Hand-computed cases: tests/fixtures/r6/hardening/theme_recurrence.json.
// Qt-free, offline. Usage: r6_theme_recurrence_ka_check <theme_recurrence.json>
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "known_answer_fixture.h"
#include "midigenesis/analysis/analysis.h"

using namespace mg;

MG_TEST_MAIN_ARGS(r6_theme_recurrence_ka_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_theme_recurrence_ka_check <theme_recurrence.json>\n");
        return 2;
    }
    std::vector<r6ka::Case> cases;
    std::string err;
    if (!r6ka::loadCases(argv[1], "theme_recurrence", cases, err)) {
        std::printf("r6_theme_recurrence_ka_check: FAIL fixture: %s\n", err.c_str());
        return 1;
    }
    int checks = 0, unknowns = 0;
    for (const auto& k : cases) {
        const auto metrics = analysis::computeMetrics(k.composition);
        for (const auto& e : k.expect) {
            const auto m = analysis::findMetric(metrics, e.metric);
            if (!m) {
                std::printf("r6_theme_recurrence_ka_check: FAIL %s %s: metric missing\n", k.name.c_str(), e.metric.c_str());
                return 1;
            }
            const std::string diff = r6ka::compare(k, e, m->unknown, m->value, m->explanation);
            if (!diff.empty()) {
                std::printf("r6_theme_recurrence_ka_check: FAIL %s\n", diff.c_str());
                return 1;
            }
            ++checks;
            unknowns += m->unknown ? 1 : 0;
        }
    }
    if (cases.size() < 8 || unknowns < 3) {
        std::printf("r6_theme_recurrence_ka_check: FAIL fixture covers %zu cases and %d unknown cases (need 8 and 3)\n", cases.size(), unknowns);
        return 1;
    }
    std::printf("r6_theme_recurrence_ka_check: OK cases=%zu checks=%d unknown=%d (MG-615 FR-005/FR-006, hand-computed)\n", cases.size(), checks,
                unknowns);
    return 0;
}
