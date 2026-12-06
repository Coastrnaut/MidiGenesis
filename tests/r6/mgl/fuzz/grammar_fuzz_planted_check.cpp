// MG-726 (R6-167): core.r6_mgl_grammar_fuzz_planted. A fault planted in the guarded parse stage (an exception thrown for
// every case that derives the rarest alternative of the run) is found: an `exception` finding in stage `parse` naming
// such a case, and the run completes. Without the plant there is no exception finding. Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>

#include "midigenesis/mgl/grammar_fuzz.h"

using namespace mg;
using namespace mg::mgl;

#define GP_CHECK(x) do { if (!(x)) { std::printf("r6_mgl_grammar_fuzz_planted_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(r6_mgl_grammar_fuzz_planted_check) {
    GrammarFuzzOptions o;
    o.k = 10;
    o.invalid = false;
    o.stability = false;
    const auto clean = runGrammarFuzz(o);
    GP_CHECK(clean.findingsOfKind("exception") == 0);
    // The rarest alternative: smallest count, ties by table order.
    std::string rare;
    int least = 1 << 30;
    for (const auto& p : grammarProductions())
        for (const auto& id : grammarAlternativeIds(p)) {
            const int c = clean.alternativeCounts.at(id);
            if (c < least) {
                least = c;
                rare = id;
            }
        }
    GP_CHECK(!rare.empty() && least >= 1);
    std::printf("planted on the rarest alternative %s (%d of %zu cases)\n", rare.c_str(), least, clean.cases.size());

    o.parseFaultHook = [rare](const FuzzCase& c) {
        if (std::find(c.alternatives.begin(), c.alternatives.end(), rare) != c.alternatives.end()) throw std::runtime_error("planted parser fault");
    };
    const auto planted = runGrammarFuzz(o);
    std::size_t found = 0;
    for (const auto& f : planted.findings) {
        if (f.kind != "exception") continue;
        GP_CHECK(f.stage == "parse");
        GP_CHECK(f.detail == "planted parser fault");
        GP_CHECK(f.caseIndex < planted.cases.size());
        const auto& alts = planted.cases[f.caseIndex].alternatives;
        GP_CHECK(std::find(alts.begin(), alts.end(), rare) != alts.end());
        if (found == 0) std::printf("found: case %zu (%s): %s\n", f.caseIndex, planted.cases[f.caseIndex].production.c_str(), f.detail.c_str());
        ++found;
    }
    std::printf("planted findings %zu, cases %zu (same as the clean run: %d)\n", found, planted.cases.size(), planted.cases.size() == clean.cases.size() ? 1 : 0);
    GP_CHECK(found >= 1);
    std::size_t casesWithRare = 0;  // a case may use the alternative more than once
    for (const auto& c : clean.cases) casesWithRare += std::find(c.alternatives.begin(), c.alternatives.end(), rare) != c.alternatives.end() ? 1 : 0;
    GP_CHECK(found == casesWithRare);
    GP_CHECK(planted.cases.size() == clean.cases.size());

    std::printf("r6_mgl_grammar_fuzz_planted_check: OK\n");
    return 0;
}
