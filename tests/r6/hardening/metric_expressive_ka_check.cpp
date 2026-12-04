// MG-658 (R6-251): core.r6_metric_expressive_known_answers, known-answer test of src/analysis/metric_expressive.cpp, the
// MG-268 expressive family (six descriptors). Every descriptor of the family is compared, per case of
// tests/fixtures/r6/hardening/expressive_known_answers.json, with the value derived independently from the documented
// formulas by tests/r6/hardening/derive_known_answers.py (raw value, tolerance 1e-9) or with its documented unknown
// reason. Qt-free, offline. Usage: r6_metric_expressive_ka_check <expressive_known_answers.json>
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "known_answer_fixture.h"
#include "midigenesis/analysis/metric_registry.h"

using namespace mg;

MG_TEST_MAIN_ARGS(r6_metric_expressive_ka_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_metric_expressive_ka_check <expressive_known_answers.json>\n");
        return 2;
    }
    std::vector<r6ka::Case> cases;
    std::string err;
    if (!r6ka::loadCases(argv[1], "expressive", cases, err)) {
        std::printf("r6_metric_expressive_ka_check: FAIL fixture: %s\n", err.c_str());
        return 1;
    }
    int checks = 0, unknowns = 0;
    for (const auto& k : cases) {
        const auto values = analysis::computeExpressiveDescriptors(k.composition);
        if (values.size() != 6 || k.expect.size() != 6) {
            std::printf("r6_metric_expressive_ka_check: FAIL %s: %zu values, %zu expectations (family has 6)\n", k.name.c_str(), values.size(),
                        k.expect.size());
            return 1;
        }
        for (const auto& e : k.expect) {
            const analysis::MetricValue* v = nullptr;
            for (const auto& x : values)
                if (x.id == e.metric) v = &x;
            if (!v) {
                std::printf("r6_metric_expressive_ka_check: FAIL %s %s: descriptor missing\n", k.name.c_str(), e.metric.c_str());
                return 1;
            }
            const std::string diff = r6ka::compare(k, e, v->unknown, v->raw, v->explanation);
            if (!diff.empty()) {
                std::printf("r6_metric_expressive_ka_check: FAIL %s\n", diff.c_str());
                return 1;
            }
            ++checks;
            unknowns += v->unknown ? 1 : 0;
        }
    }
    if (unknowns == 0 || checks == unknowns) {
        std::printf("r6_metric_expressive_ka_check: FAIL fixture needs known and unknown cases (checks=%d unknown=%d)\n", checks, unknowns);
        return 1;
    }
    std::printf("r6_metric_expressive_ka_check: OK cases=%zu checks=%d unknown=%d (independent derivation, tolerance 1e-9)\n", cases.size(), checks,
                unknowns);
    return 0;
}
