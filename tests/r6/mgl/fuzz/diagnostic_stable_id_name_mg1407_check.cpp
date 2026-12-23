// MG-1407 (AC-2, specs/1407-mg-1407-mgl-plan-and-diagnostics-musician-persist-part-2) core.diagnostic.stable_id_and_name:
// every grammar fuzz finding gives a stable code (mgl.fuzz.<kind>) and the offending name apart from the case number.
// A parse fault planted on one production, run at two seeds, is found at different case numbers with the same
// (code, name) pairs; no code or name contains the case number; the report JSON carries both fields. Planted fault: an
// identity built from the case number gives different sets in the two runs and is caught. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/mgl/grammar_fuzz.h"

using namespace mg;
using namespace mg::mgl;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
    }
}

GrammarFuzzOptions base(std::uint64_t seed) {
    GrammarFuzzOptions o;
    o.seed = seed;
    o.k = 3;
    o.invalid = false;
    o.stability = false;
    return o;
}

// The planted report writer: the code built from the case number (the ledger's fail mode).
std::set<std::string> caseBuiltIdentities(const GrammarFuzzReport& r) {
    std::set<std::string> ids;
    for (const auto& f : r.findings) ids.insert("mgl.fuzz." + f.kind + ".case" + std::to_string(f.caseIndex) + "\t" + f.name);
    return ids;
}

}  // namespace

MG_TEST_MAIN(diagnostic_stable_id_name_mg1407_check) {
    const auto clean = runGrammarFuzz(base(11));
    expect(clean.findings.empty(), "the clean run has findings");
    expect(findingIdentities(clean).empty(), "the clean run has identities");
    // Plant a parse fault on every case derived from the first production that run A uses.
    expect(!clean.cases.empty(), "no cases");
    if (clean.cases.empty()) return 1;
    const std::string target = clean.cases.front().production;
    auto plant = [target](const FuzzCase& c) {
        if (c.production == target) throw std::runtime_error("planted parser fault");
    };
    auto oa = base(11), ob = base(29);
    oa.parseFaultHook = plant;
    ob.parseFaultHook = plant;
    const auto a = runGrammarFuzz(oa), b = runGrammarFuzz(ob);
    expect(!a.findings.empty() && !b.findings.empty(), "the planted fault was not found in both runs");
    const std::vector<std::string> want = {"mgl.fuzz.exception\t" + target};
    expect(findingIdentities(a) == want, "run A identities differ from {mgl.fuzz.exception, " + target + "}");
    expect(findingIdentities(b) == want, "run B identities differ from {mgl.fuzz.exception, " + target + "}");
    std::set<std::size_t> casesA, casesB;
    for (const auto& r : {&a, &b})
        for (const auto& f : r->findings) {
            expect(!f.code.empty() && !f.name.empty(), "a finding without code or name");
            expect(f.code == "mgl.fuzz." + f.kind, "code not built from the kind: " + f.code);
            (r == &a ? casesA : casesB).insert(f.caseIndex);
        }
    expect(casesA != casesB, "the two seeds found the fault at the same case numbers (the test cannot tell them apart)");
    // The report writes code and name as their own fields beside case.
    const Json j = a.reportJson();
    const Json& f0 = j["findings"].asArray().front();
    expect(f0["code"].asString() == "mgl.fuzz.exception" && f0["name"].asString() == target && f0["case"].isInt(),
           "report finding lacks code, name or case: " + f0.dump());
    expect(clean.reportJson()["findings"].asArray().empty(), "the clean report has findings");
    // Planted fault: an identity built from the case number differs between the runs, so the comparison catches it.
    const bool plantedCaught = caseBuiltIdentities(a) != caseBuiltIdentities(b);
    expect(plantedCaught, "planted fault not caught: case-built codes compare equal");
    if (g_failures) return 1;
    std::printf("diagnostic_stable_id_name_mg1407_check: OK (%s at %zu and %zu case numbers; planted case-built code caught)\n",
                target.c_str(), casesA.size(), casesB.size());
    return 0;
}
