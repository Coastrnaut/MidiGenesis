// MG-1962: a theme with an upbeat (its PICKUP item, MG-1478) that fills whole bars after the upbeat gets no
// lint.theme.bar_sum and no lint.theme.barline_crossing finding; real bar-sum problems are still found, and a theme without
// an upbeat keeps its old message word for word (specs/1962-mg-1962-mgl-plan-and-diagnostics-system-create-part-2-of-2).
// Planted fault: the same notes without the theme PICKUP item (the upbeat counted in the bars) must still be warned.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

#define LP_CHECK(x) do { if (!(x)) { std::printf("lint_pickup_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const std::string kHead = "MGL 1\nPPQ 480\nPICKUP 1/4\nKEY C_MAJOR\nSECTION A 1 BARS\n";
const std::string kLead = "TRACK L { ROLE LEAD; THEME M }\n";

std::vector<mgl::LintFinding> findings(const std::string& theme, const char* rule) {
    std::vector<mgl::LintFinding> out;
    const auto parsed = mgl::parseText(kHead + theme + kLead);
    if (!parsed.document) {
        std::printf("lint_pickup_check: plan did not parse: %s\n", theme.c_str());
        out.push_back(mgl::LintFinding{"parse"});
        return out;
    }
    for (const auto& f : mgl::lintPlan(*parsed.document).findings)
        if (f.rule == rule && f.theme == "M") out.push_back(f);
    return out;
}

}  // namespace

MG_TEST_MAIN(lint_pickup_check) {
    const char* kSum = "lint.theme.bar_sum";
    const char* kLine = "lint.theme.barline_crossing";

    // ---- US1: an upbeat quarter, then one full 4/4 bar ----
    const std::string pickup = "THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6 }\n";
    const std::string rhythm = "THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6; RHYTHM 1/4 1/4 1/4 1/4 1/4 }\n";
    LP_CHECK(findings(pickup, kSum).empty());
    LP_CHECK(findings(pickup, kLine).empty());
    LP_CHECK(findings(rhythm, kSum).empty());
    LP_CHECK(findings(rhythm, kLine).empty());

    // ---- the printed-music form (last bar shortened by the upbeat) stays accepted ----
    LP_CHECK(findings("THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 }\n", kSum).empty());

    // ---- US2: after the upbeat only 2/4 is left: still warned, with the after-the-upbeat words ----
    const auto shortTheme = findings("THEME M { PICKUP 1/4; MOTIF G4 C5 E5 }\n", kSum);
    LP_CHECK(shortTheme.size() == 1);
    LP_CHECK(shortTheme[0].message == "THEME M lasts 1/2 whole notes after its 1/4 upbeat, which is not a whole number of 1-whole-note bars");
    LP_CHECK(shortTheme[0].hint == "add 1/2 (a rest or a longer last note) to fill 1 bar(s)");

    // ---- a theme without an upbeat keeps its old message and hint word for word ----
    const auto plain = findings("THEME M { MOTIF G4 C5 E5 G5 C6 }\n", kSum);
    LP_CHECK(plain.size() == 1);
    LP_CHECK(plain[0].message == "THEME M lasts 5/4 whole notes, which is not a whole number of 1-whole-note bars");
    LP_CHECK(plain[0].hint == "add 3/4 (a rest or a longer last note) to fill 2 bar(s), or shorten it to 1 bar(s)");

    // ---- planted fault: the upbeat counted in the bars is what the plain theme shows; the check above catches it ----
    LP_CHECK(findings("THEME M { MOTIF G4 C5 E5 G5 C6; RHYTHM 1/4 1/4 1/4 1/4 1/4 }\n", kSum).size() == 1);

    std::printf("lint_pickup_check: OK\n");
    return 0;
}
