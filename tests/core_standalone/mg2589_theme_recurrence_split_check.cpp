// MG-2589 (backlog.r8_316.ac01): the theme check separates within-section repeats from cross-section returns. Song A
// plays a five-note theme four times in the first of four sections; song B plays it once in each of the four sections.
// Both carry four statements; the report tells them apart (A: 3 repeats, 0 returns; B: 0 repeats, 3 returns). Planted
// failure: with MG-1270 behaviour (no split) the fields are absent and this check fails. Also: a one-note theme is not
// checkable (null values), a one-section song has no return share, the existing fields and the metric
// longform.theme_recurrence keep their values, and two runs give the same JSON. Qt-free (mg_core only), offline.
// Prints "mg2589_theme_recurrence_split_check: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/theme_check.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;
constexpr Tick BAR = 1920;
const std::vector<int> kTheme = {60, 64, 62, 67, 65};  // C major steps 0 2 1 4 3

bool near(double a, double b) { return std::fabs(a - b) <= 1e-12; }

// `sections` sections of four bars; `statements[s]` statements of the theme in section s (one per bar).
Composition song(int sections, const std::vector<int>& statements, std::vector<int> degrees = {0, 2, 1, 4, 3}) {
    Composition c;
    c.key = {0, "major"};
    c.motifs.push_back({"HOOK", degrees, std::vector<Tick>(degrees.size(), Q), "test"});
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int s = 0; s < sections; ++s) {
        Section section;
        section.label = std::string(1, static_cast<char>('A' + s));
        section.startBar = s * 4;
        section.bars = 4;
        c.sections.push_back(section);
        for (int k = 0; k < statements[static_cast<std::size_t>(s)]; ++k)
            for (std::size_t i = 0; i < kTheme.size(); ++i) {
                Note n;
                n.id = c.allocateId();
                n.start = (s * 4 + k) * BAR + static_cast<Tick>(i) * (Q / 2);  // eighths: one statement fits a bar
                n.duration = Q / 2;
                n.pitch = kTheme[i];
                n.velocity = 90;
                n.motifId = "HOOK";
                lead.notes.push_back(n);
            }
    }
    c.tracks.push_back(lead);
    return c;
}

double tagMetric(const Composition& c) {
    for (const auto& m : computeMetrics(c))
        if (m.id == "longform.theme_recurrence" && !m.unknown) return m.value;
    return -1.0;
}

}  // namespace

MG_TEST_MAIN(mg2589_theme_recurrence_split_check) {
    // Song A: the hook loops inside one section.
    const Composition a = song(4, {4, 0, 0, 0});
    const auto ra = themeCheck(a);
    CHECK(ra.checked && ra.themes.size() == 1);
    const auto& ta = ra.themes[0];
    CHECK(ta.withinSectionRepeats && *ta.withinSectionRepeats == 3);
    CHECK(ta.sectionsWithRepeats && *ta.sectionsWithRepeats == 1);
    CHECK(ta.crossSectionReturns && *ta.crossSectionReturns == 0);
    CHECK(ta.crossSectionReturnShare && near(*ta.crossSectionReturnShare, 0.0));
    CHECK(ta.sections.size() == 1 && ta.sections[0].statements == 4 && ta.sections[0].withinRepeats == 3);
    CHECK(ra.mainWithinSectionRepeats && *ra.mainWithinSectionRepeats == 3);
    CHECK(ra.mainCrossSectionReturns && *ra.mainCrossSectionReturns == 0);

    // Song B: the theme returns once in every section.
    const Composition b = song(4, {1, 1, 1, 1});
    const auto rb = themeCheck(b);
    const auto& tb = rb.themes[0];
    CHECK(tb.withinSectionRepeats && *tb.withinSectionRepeats == 0);
    CHECK(tb.sectionsWithRepeats && *tb.sectionsWithRepeats == 0);
    CHECK(tb.crossSectionReturns && *tb.crossSectionReturns == 3);
    CHECK(tb.crossSectionReturnShare && near(*tb.crossSectionReturnShare, 1.0));
    CHECK(rb.mainWithinSectionRepeats && *rb.mainWithinSectionRepeats == 0);
    CHECK(rb.mainCrossSectionReturns && *rb.mainCrossSectionReturns == 3);

    // Mixed: 2 + 0 + 3 + 1 statements: 3 repeats, 2 sections with repeats, 2 returns (share 2/3).
    const auto rm = themeCheck(song(4, {2, 0, 3, 1}));
    CHECK(*rm.themes[0].withinSectionRepeats == 3 && *rm.themes[0].sectionsWithRepeats == 2 && *rm.themes[0].crossSectionReturns == 2);
    CHECK(near(*rm.themes[0].crossSectionReturnShare, 2.0 / 3.0));

    // JSON: the fields at every level; existing fields keep their values.
    const Json ja = themeCheckJson(ra);
    CHECK(ja["schema"].asString() == std::string(kThemeCheckSchema));
    CHECK(ja["main_within_section_repeats"].asInt() == 3 && ja["main_cross_section_returns"].asInt() == 0);
    CHECK(ja["themes"].asArray()[0]["within_section_repeats"].asInt() == 3 && ja["themes"].asArray()[0]["cross_section_returns"].asInt() == 0);
    CHECK(ja["themes"].asArray()[0]["sections_with_repeats"].asInt() == 1);
    CHECK(ja["themes"].asArray()[0]["sections"].asArray()[0]["within_section_repeats"].asInt() == 3);
    CHECK(near(ja["tagged_recurrence"].asDouble(), 0.25) && near(ja["realised_recurrence"].asDouble(), 0.25));
    const Json jb = themeCheckJson(rb);
    CHECK(jb["main_cross_section_returns"].asInt() == 3 && near(jb["themes"].asArray()[0]["cross_section_return_share"].asDouble(), 1.0));
    CHECK(near(jb["tagged_recurrence"].asDouble(), 1.0) && near(jb["realised_recurrence"].asDouble(), 1.0));
    CHECK(themeCheckJson(themeCheck(a)).dump() == ja.dump());  // deterministic

    // The tag metric is unchanged by the split (it never reads it): A 1/4, B 4/4.
    CHECK(near(tagMetric(a), 0.25) && near(tagMetric(b), 1.0));

    // A one-note theme is not checkable: null values.
    const auto r1 = themeCheck(song(2, {1, 1}, {0}));
    CHECK(r1.checked && !r1.themes[0].checkable && !r1.themes[0].withinSectionRepeats && !r1.themes[0].crossSectionReturns);
    CHECK(!r1.mainWithinSectionRepeats && !r1.mainCrossSectionReturns);
    CHECK(themeCheckJson(r1)["themes"].asArray()[0]["cross_section_returns"].isNull());

    // A one-section song: two repeats, no returns, no share.
    const auto rs = themeCheck(song(1, {3}));
    CHECK(*rs.themes[0].withinSectionRepeats == 2 && *rs.themes[0].crossSectionReturns == 0 && !rs.themes[0].crossSectionReturnShare);
    CHECK(themeCheckJson(rs)["themes"].asArray()[0]["cross_section_return_share"].isNull());

    // Nothing checked: top-level values null.
    Composition none = song(2, {0, 0});
    const Json jn = themeCheckJson(themeCheck(none));
    CHECK(jn["main_within_section_repeats"].isNull() && jn["main_cross_section_returns"].isNull());

    std::printf("mg2589_theme_recurrence_split_check: OK\n");
    return 0;
}
