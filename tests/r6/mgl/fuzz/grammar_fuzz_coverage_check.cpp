// MG-726 (R6-167): core.r6_mgl_grammar_fuzz_coverage. The default valid-by-construction run (seed 20261203, k = 50)
// derives every production and every alternative of the published MG-724 grammar at least 50 times, and every case
// passes the MG-166 bounded-failure check, parses (no grammar-parser disagreement) and keeps its diagnostic codes and
// relative locators under rerun and whitespace and comment perturbation. A table copy with an underivable production
// reports it uncovered. `--sample` prints the k = 2 report committed as tests/r6/mgl/fuzz/report-sample.json.
// Qt-free, offline, deterministic.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

#include "midigenesis/mgl/grammar_fuzz.h"

using namespace mg;
using namespace mg::mgl;

#define GC_CHECK(x) do { if (!(x)) { std::printf("r6_mgl_grammar_fuzz_coverage_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN_ARGS(r6_mgl_grammar_fuzz_coverage_check, int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--sample") == 0) {
        GrammarFuzzOptions o;
        o.k = 2;
        std::printf("%s\n", runGrammarFuzz(o).reportJson().dump(2).c_str());
        return 0;
    }

    GrammarFuzzOptions o;
    o.invalid = false;
    const auto r = runGrammarFuzz(o);
    const auto t = r.timingsJson();
    std::printf("seed %llu k %d mode %s: %zu valid cases, production coverage %.3f, alternative coverage %.3f (%zu productions, %zu alternatives)\n",
                static_cast<unsigned long long>(r.seed), r.k, r.mode.c_str(), r.cases.size(), r.productionCoverage(), r.alternativeCoverage(),
                r.productionCounts.size(), r.alternativeCounts.size());
    std::printf("max case %.4f s, slow (> %.1f s) %lld; findings %zu\n", t["max_seconds"].asDouble(), r.softSeconds,
                static_cast<long long>(t["slow"].asInt()), r.findings.size());
    for (std::size_t i = 0; i < r.findings.size() && i < 15; ++i)
        std::printf("  finding %s/%s case %zu: %s\n", r.findings[i].kind.c_str(), r.findings[i].stage.c_str(), r.findings[i].caseIndex, r.findings[i].detail.c_str());
    for (const char* show : {"document", "track", "harmony", "theme", "patch"}) {
        for (const auto& c : r.cases)
            if (c.production == show) {
                std::string flat;
                for (char ch : c.text) flat += ch == '\n' ? std::string(" | ") : std::string(1, ch);
                std::printf("  example %-8s %s\n", show, flat.c_str());
                break;
            }
    }
    for (const auto& u : r.uncovered()) std::printf("  uncovered %s\n", u.c_str());
    GC_CHECK(r.productionCounts.size() == grammarProductions().size());
    GC_CHECK(r.productionCoverage() == 1.0);
    GC_CHECK(r.alternativeCoverage() == 1.0);
    for (const auto& [n, c] : r.productionCounts) GC_CHECK(c >= 50);
    for (const auto& [n, c] : r.alternativeCounts) GC_CHECK(c >= 50);
    GC_CHECK(r.unreachable.empty());
    GC_CHECK(r.findings.empty());
    for (const auto& rec : r.records) GC_CHECK(rec.bytes > 0 && rec.seconds >= 0);
    GC_CHECK(r.reportJson()["schema"].asString() == kGrammarFuzzSchema);

    // Negative: a production that cannot be derived (its rhs names an undefined symbol) stays uncovered.
    {
        std::vector<GrammarProduction> table = grammarProductions();
        GrammarProduction orphan;
        orphan.name = "orphan";
        orphan.kind = "value";
        orphan.rhs = "undefined_symbol | other_undefined";
        orphan.context = "MGL 1\nTEMPO %s\n";
        orphan.sentences = {"1"};
        table.push_back(orphan);
        GrammarFuzzOptions n;
        n.k = 2;
        n.invalid = false;
        n.stability = false;
        n.productions = &table;
        const auto rn = runGrammarFuzz(n);
        std::printf("orphan table: production coverage %.3f, unreachable %zu\n", rn.productionCoverage(), rn.unreachable.size());
        GC_CHECK(rn.productionCoverage() < 1.0);
        GC_CHECK(rn.unreachable.size() == 1 && rn.unreachable.front() == "orphan");
        const auto un = rn.uncovered();
        GC_CHECK(std::find(un.begin(), un.end(), "orphan") != un.end());
        GC_CHECK(std::find(un.begin(), un.end(), "orphan#0") != un.end());
    }

    std::printf("r6_mgl_grammar_fuzz_coverage_check: OK\n");
    return 0;
}
