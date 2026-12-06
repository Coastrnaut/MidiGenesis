// MG-726 (R6-167): core.r6_mgl_grammar_fuzz. Invalid-by-construction cases in 10 grammar-level mutation classes, k = 50
// each, every case labelled with the expected diagnostic code (prefix) and line range and every label met; each
// class's expected code is listed in its host production's published codes or follow. Two runs with the same seed give
// byte-identical case lists and reports; every case records its input size and time. Qt-free, offline, deterministic.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/mgl/grammar_fuzz.h"

using namespace mg;
using namespace mg::mgl;

#define GF_CHECK(x) do { if (!(x)) { std::printf("r6_mgl_grammar_fuzz_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
const GrammarProduction* production(const std::string& name) {
    for (const auto& p : grammarProductions())
        if (p.name == name) return &p;
    return nullptr;
}
}  // namespace

MG_TEST_MAIN(r6_mgl_grammar_fuzz_check) {
    // Labels: every class with a host production names a code the published table lists for it.
    for (const auto& cls : grammarMutationClasses()) {
        const auto label = grammarMutationLabel(cls);
        GF_CHECK(!label.codes.empty());
        if (label.hostProduction.empty()) continue;
        const auto* p = production(label.hostProduction);
        GF_CHECK(p != nullptr);
        bool listed = false;
        for (const auto& code : label.codes) {
            listed = listed || std::find(p->codes.begin(), p->codes.end(), code) != p->codes.end() ||
                     std::find(p->follow.begin(), p->follow.end(), code) != p->follow.end();
        }
        std::printf("label %-21s host %-16s codes %s listed %d\n", cls.c_str(), label.hostProduction.c_str(), label.codes.front().c_str(), listed ? 1 : 0);
        GF_CHECK(listed);
    }

    // Invalid mode, k = 50 per class.
    GrammarFuzzOptions o;
    o.valid = false;
    const auto r = runGrammarFuzz(o);
    std::printf("invalid cases %zu, findings %zu\n", r.cases.size(), r.findings.size());
    for (std::size_t i = 0; i < r.findings.size() && i < 20; ++i)
        std::printf("  finding %s/%s case %zu: %s\n", r.findings[i].kind.c_str(), r.findings[i].stage.c_str(), r.findings[i].caseIndex, r.findings[i].detail.c_str());
    for (const auto& cls : grammarMutationClasses()) {
        const auto c = r.classCounts.count(cls) ? r.classCounts.at(cls) : 0;
        const auto h = r.labelHits.count(cls) ? r.labelHits.at(cls) : 0;
        std::printf("class %-21s cases %3d label hits %3d\n", cls.c_str(), c, h);
        GF_CHECK(c >= 50);
        GF_CHECK(h == c);
    }
    GF_CHECK(r.findings.empty());
    for (const auto& rec : r.records) {
        GF_CHECK(rec.bytes > 0);
        GF_CHECK(rec.seconds >= 0);
        GF_CHECK(!rec.expected.empty());
    }
    const auto timings = r.timingsJson();
    GF_CHECK(timings["cases"].size() == r.records.size());
    std::printf("max case %.4f s, slow %lld\n", timings["max_seconds"].asDouble(), static_cast<long long>(timings["slow"].asInt()));

    // Determinism: same seed, both modes, k = 5: byte-identical case list and report; a different seed differs.
    GrammarFuzzOptions d;
    d.k = 5;
    const auto a = runGrammarFuzz(d);
    const auto b = runGrammarFuzz(d);
    GF_CHECK(!a.records.empty());
    GF_CHECK(a.caseListText() == b.caseListText());
    GF_CHECK(a.reportJson().dump() == b.reportJson().dump());
    d.seed = 7;
    const auto c = runGrammarFuzz(d);
    GF_CHECK(c.caseListText() != a.caseListText());
    std::printf("determinism: %zu cases, case list %zu bytes, report %zu bytes, identical\n", a.records.size(), a.caseListText().size(),
                a.reportJson().dump().size());

    std::printf("r6_mgl_grammar_fuzz_check: OK\n");
    return 0;
}
