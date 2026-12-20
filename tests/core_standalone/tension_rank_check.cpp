// MG-1439 backlog.cap_0126.ac01_draw_target_tension_curve_bar (core part, Qt-free): candidates are ranked by the mean
// absolute distance between their per-bar tonal tension (MG-262) and a drawn curve, so the ranking follows the curve
// (CAP-0126 fails when the curve is drawn but the ranking is unchanged). Planted pair: "rising" plays a C major triad,
// then a seventh chord, then two chromatic clusters (tension rising bar by bar); "falling" plays the same bars reversed.
// Also: stable ties, an unranked candidate with no pitched notes, undefined correlations, the labels and the note.
// With a WORK argument it also writes rising.mgproj, falling.mgproj and silent.mgproj there for the CLI script.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/tension_rank.h"
#include "midigenesis/core/project.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBar = 1920;

const std::vector<std::vector<int>> kBars = {
    {60, 64, 67},                  // C major triad
    {60, 64, 67, 70},              // C7
    {61, 63, 66, 68, 70},          // black-key cluster
    {60, 61, 62, 63, 66, 68, 70},  // chromatic cluster
};

Composition song(const std::vector<int>& order) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "keys";
    for (std::size_t b = 0; b < order.size(); ++b)
        for (int p : kBars[order[b]]) t.notes.push_back({c.allocateId(), Tick(b) * kBar, kBar, p, 90});
    c.tracks.push_back(t);
    return c;
}

Composition silent() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "empty";
    c.tracks.push_back(t);
    return c;
}

std::string text(const TensionRanking& r) { return tensionRankJson(r).dump(); }

}  // namespace

MG_TEST_MAIN_ARGS(tension_rank_check, int argc, char** argv) {
    const Composition rising = song({0, 1, 2, 3}), falling = song({3, 2, 1, 0}), quiet = silent();
    const std::vector<std::pair<std::string, const Composition*>> both = {{"falling", &falling}, {"rising", &rising}};

    // The planted tension really rises in "rising" (sanity of the fixture, not of the ranking).
    const auto up = rankByTensionCurve({0.1, 0.3, 0.6, 0.9}, both);
    const TensionRankRow& r0 = up.rows[0].id == "rising" ? up.rows[0] : up.rows[1];
    CHECK(r0.tension.size() == 4 && r0.tension[0] && r0.tension[3]);
    std::fprintf(stderr, "rising tension: %.4f %.4f %.4f %.4f\n", *r0.tension[0], *r0.tension[1], *r0.tension[2], *r0.tension[3]);
    CHECK(*r0.tension[0] < *r0.tension[3]);

    // A rising curve ranks "rising" first; the falling curve ranks "falling" first: the ranking follows the curve.
    CHECK(up.rows.size() == 2 && up.rows[0].id == "rising" && up.rows[0].rank == 1 && up.rows[1].rank == 2);
    CHECK(*up.rows[0].distance < *up.rows[1].distance);
    CHECK(up.rows[0].barsUsed == 4 && up.rows[0].barsUnmeasured == 0);
    const auto down = rankByTensionCurve({0.9, 0.6, 0.3, 0.1}, both);
    CHECK(down.rows[0].id == "falling" && down.rows[1].id == "rising");

    // Labels and the no-improvement note.
    const std::string j = text(up);
    CHECK(j.find("\"schema\":\"midigenesis.tension_rank/1\"") != std::string::npos);
    CHECK(j.find("\"label\":\"not a quality measure\"") != std::string::npos);
    CHECK(j.find("\"pooled_tension_density_correlation\"") != std::string::npos);
    CHECK(j.find("claims no musical improvement") != std::string::npos);
    CHECK(up.pooledCorrelation.value.has_value());  // 8 bars with varying tension and density

    // Stable ties: two identical candidates keep their input order.
    const auto tie = rankByTensionCurve({0.5, 0.5, 0.5, 0.5}, {{"b", &rising}, {"a", &rising}});
    CHECK(tie.rows[0].id == "b" && tie.rows[1].id == "a" && tie.rows[1].rank == 2);

    // A candidate with no pitched notes is listed unranked at the end, with the reason; a longer curve counts the
    // missing bars as unmeasured.
    const auto withQuiet = rankByTensionCurve({0.1, 0.3, 0.6, 0.9, 0.5}, {{"silent", &quiet}, {"rising", &rising}});
    CHECK(withQuiet.rows[0].id == "rising" && withQuiet.rows[0].barsUnmeasured == 1);
    CHECK(withQuiet.rows[1].id == "silent" && withQuiet.rows[1].rank == 0 && !withQuiet.rows[1].distance);
    CHECK(withQuiet.rows[1].reason == "no bar of the curve has pitched notes");
    CHECK(text(withQuiet).find("\"rank\":null") != std::string::npos);

    // Undefined correlations: fewer than 3 bars; no variation.
    CHECK(!rankByTensionCurve({0.2, 0.4}, {{"rising", &rising}}).rows[0].densityCorrelation.value);
    CHECK(pearson({1, 1, 1}, {1, 2, 3}).reason == "no variation in tension or density");
    CHECK(pearson({1, 2}, {1, 2}).reason == "fewer than 3 bars");
    const Correlation perfect = pearson({1, 2, 3}, {2, 4, 6});
    CHECK(perfect.value && *perfect.value > 0.9999);
    // No candidate ranked: the pooled correlation is undefined.
    CHECK(!rankByTensionCurve({0.5}, {{"silent", &quiet}}).pooledCorrelation.value);

    if (argc > 1) {
        const std::string work = argv[1];
        CHECK(saveProject(work + "/rising.mgproj", rising).ok());
        CHECK(saveProject(work + "/falling.mgproj", falling).ok());
        CHECK(saveProject(work + "/silent.mgproj", quiet).ok());
    }
    std::printf("tension_rank_check: OK\n");
    return 0;
}
