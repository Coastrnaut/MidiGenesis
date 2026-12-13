// MG-1541 backlog.cap_0180.ac07_cantus_backtracking_shows_rejects: harmonising a fixed cantus with the backtracking
// first-species search reports the chosen line next to the candidates it rejected and the rule each broke
// (specs/1541-mg-1541-generation-engines-musician-create-part-1-of-2-part-7).
// Checks on a C major cantus over seeds 1..8:
//   1. the traced line equals generateFirstSpecies' line for the same inputs, and passes the MG-029 checker;
//   2. at least one rejection is listed, each with a known rule, and the total is at least the listed count;
//   3. every rejection except dead-end is verified here independently (scale, consonance, perfect edge, leap 12,
//      or a pair rule the MG-029 checker reports for the two-note window);
//   4. the text lines put the chosen line first, then the rejected count, then one line per listed rejection;
//   5. an empty cantus gives counterpoint.empty for both forms.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: cantus_trace_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::theory;

namespace {

bool inCMajor(int p) {
    const int pc = ((p % 12) + 12) % 12;
    return pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11;
}

bool perfect(int interval) {
    const int i = std::abs(interval) % 12;
    return i == 0 || i == 7;
}

}  // namespace

MG_TEST_MAIN(cantus_trace_check) {
    const std::vector<int> cantus = {60, 62, 65, 64, 67, 65, 64, 62, 60};
    const KeySignature key{0, "major"};
    const CounterpointOptions opt;  // strict, above, 48-84
    const std::set<std::string> rules = {"out-of-scale", "dissonance", "perfect-start", "perfect-end", "leap",
                                         "voice-crossing", "range", "parallel-perfect", "dead-end"};
    bool anyRejected = false;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        RandomStream a(seed), b(seed);
        auto plain = generateFirstSpecies(cantus, key, opt, a);
        auto traced = generateFirstSpeciesTraced(cantus, key, opt, b);
        CHECK(plain.ok() && traced.ok());
        const CounterpointTrace& t = traced.value();
        // 1. same line, valid line.
        CHECK(t.chosen == plain.value());
        CHECK(checkFirstSpecies(cantus, t.chosen, opt).empty());
        // 2. rejections with known rules.
        CHECK(t.totalRejected >= t.rejected.size() && t.rejected.size() <= kCounterpointTraceLimit);
        if (!t.rejected.empty()) anyRejected = true;
        for (const auto& r : t.rejected) {
            CHECK(r.index < cantus.size());
            CHECK(rules.count(r.rule) == 1);
            CHECK((r.index == 0) == (r.previous < 0));
            // 3. independent verification.
            const int iv = r.pitch - cantus[r.index];
            if (r.rule == "out-of-scale") CHECK(!inCMajor(r.pitch));
            else if (r.rule == "dissonance") CHECK(inCMajor(r.pitch) && !isConsonant(iv));
            else if (r.rule == "perfect-start") CHECK(r.index == 0 && !perfect(iv));
            else if (r.rule == "perfect-end") CHECK(r.index + 1 == cantus.size() && !perfect(iv));
            else if (r.rule == "leap") CHECK(std::abs(r.pitch - r.previous) > 12);
            else if (r.rule != "dead-end") {
                const auto v = checkFirstSpecies({cantus[r.index - 1], cantus[r.index]}, {r.previous, r.pitch}, opt);
                CHECK(std::any_of(v.begin(), v.end(), [&](const CounterpointViolation& x) { return x.index == 1 && x.rule == r.rule; }));
            }
        }
        // 4. text form.
        const auto lines = counterpointTraceLines(t);
        CHECK(lines.size() == 2 + t.rejected.size());
        CHECK(lines[0].rfind("chosen:", 0) == 0 && lines[1].rfind("rejected: ", 0) == 0);
        for (std::size_t i = 2; i < lines.size(); ++i) CHECK(lines[i].rfind("position ", 0) == 0);
    }
    CHECK(anyRejected);  // the AC-7 failure: only the chosen line shown

    // 5. empty cantus.
    RandomStream e1(1), e2(1);
    auto ep = generateFirstSpecies({}, key, opt, e1);
    auto et = generateFirstSpeciesTraced({}, key, opt, e2);
    CHECK(!ep.ok() && !et.ok() && ep.error().code == "counterpoint.empty" && et.error().code == "counterpoint.empty");

    std::printf("cantus_trace_check: OK\n");
    return 0;
}
