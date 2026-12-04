// MG-658 (R6-251): core.lead_rule_idempotent, direct test of MG-621 FR-020 ("The rule MUST be applied by one shared,
// deterministic core function over a plan, which reports what it added; applying it twice MUST add nothing the second
// time"). On tests/fixtures/r6/hardening/lead_rule.mgl: the first application adds chord_snap (>= 1 addition), the
// second adds nothing and leaves canonical-identical text; a second independent run (fresh parse) reports the same
// additions and text; both rewritten plans compile (seed 1) to MIDI with equal SHA-256. Qt-free, offline.
// Usage: r6_lead_rule_idempotent_check <lead_rule.mgl>
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "known_answer_fixture.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/authored_leads.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"

using namespace mg;

#define LR_CHECK(x) do { if (!(x)) { std::printf("r6_lead_rule_idempotent_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Run {
    bool ok = false;
    std::vector<std::string> first;   // additions of the first application, "track/section/engine"
    std::size_t secondAdds = 99;      // additions of the second application
    std::string textOnce, textTwice;  // canonical text after one and after two applications
    std::string midiSha;              // SHA-256 of the MIDI compiled from the rewritten plan (seed 1)
};

std::string key(const mgl::AuthoredLeadAddition& a) { return a.track + "/" + a.section + "/" + a.engine; }

Run runOnce(const std::string& source) {
    Run r;
    auto loaded = mgl::loadPlanSource(source);
    if (!loaded.document) return r;
    mgl::Document doc = *loaded.document;
    for (const auto& a : mgl::snapAuthoredLeads(doc)) r.first.push_back(key(a));
    auto once = mgl::formatText(doc);
    if (!once.ok()) return r;
    r.textOnce = *once.text;
    r.secondAdds = mgl::snapAuthoredLeads(doc).size();
    auto twice = mgl::formatText(doc);
    if (!twice.ok()) return r;
    r.textTwice = *twice.text;
    mgl::CompileOptions opt;
    opt.seed = 1;
    auto compiled = mgl::compile(doc, opt);
    if (!compiled.composition) return r;
    r.midiSha = sha256Hex(midi::writeSmf(midi::compositionToSmf(*compiled.composition)));
    r.ok = true;
    return r;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_lead_rule_idempotent_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_lead_rule_idempotent_check <lead_rule.mgl>\n");
        return 2;
    }
    const std::string source = r6ka::readFile(argv[1]);
    LR_CHECK(!source.empty());
    LR_CHECK(mgl::checkPlan(source).ok());
    LR_CHECK(source.find("chord_snap") == std::string::npos);  // the fixture leaves the rule something to add

    const Run a = runOnce(source);
    LR_CHECK(a.ok);
    LR_CHECK(!a.first.empty());                       // the first application adds chord_snap
    LR_CHECK(a.secondAdds == 0);                      // FR-020: applying it twice adds nothing the second time
    LR_CHECK(a.textTwice == a.textOnce);              // and leaves canonical-identical text
    LR_CHECK(a.textOnce.find("chord_snap = 1") != std::string::npos);
    LR_CHECK(mgl::checkPlan(a.textOnce).ok());        // still a valid plan

    // the rewritten plan, re-read and rewritten again, is still a fixed point
    const Run again = runOnce(a.textOnce);
    LR_CHECK(again.ok && again.first.empty() && again.textOnce == a.textOnce);

    // determinism: an independent second run reports the same additions, text and MIDI bytes
    const Run b = runOnce(source);
    LR_CHECK(b.ok);
    LR_CHECK(b.first == a.first);
    LR_CHECK(b.textOnce == a.textOnce && b.textTwice == a.textTwice);
    LR_CHECK(a.midiSha.size() == 64 && b.midiSha == a.midiSha);
    LR_CHECK(again.midiSha == a.midiSha);             // the fixed point compiles to the same bytes

    std::string adds;
    for (const auto& k : a.first) adds += (adds.empty() ? "" : ",") + k;
    std::printf("r6_lead_rule_idempotent_check: OK additions=%zu [%s] second=0 text-identical midi-sha256=%s (MG-621 FR-020)\n",
                a.first.size(), adds.c_str(), a.midiSha.substr(0, 16).c_str());
    return 0;
}
