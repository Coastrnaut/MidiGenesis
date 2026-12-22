// MG-1422 core.analysis.boundary_novelty_proposals (specs/1422-mg-1422-album-musician-present-part-2-of-2).
// Constructed songs (4/4, 480 ticks a beat, one piano line; no copied music): figure A = four quarter notes C4 E4 G4 C5,
// figure B = eighth-note pairs D4 F4 A4 D5.
//   three    sections A (bars 1-8, A), B (9-16, B), C (17-24, A): two declared boundaries, seam values equal the seam
//            report's, novelty equals the curve; no proposal next to them.
//   one      one section over 16 bars, A then B from bar 9: bar 9 is proposed.
//   select   every entry of both songs: the play range is bars b-2..b+1 (clamped at the song ends) and the excerpt holds
//            exactly the notes starting in the range, from time 0; a boundary at bar 2 is clamped; bad k and around refused.
//   edge     no sections (no declared entry), a 3-bar song (no curve, null novelty, nothing proposed).
//   plateau  a run of equal novelty values is one peak at its first bar (planted curves; 8 bars A, one fill bar, 8 bars B
//            give exactly one proposal at the fill); analysed_bars is the last bar the curve reads (16 for 16 bars).
//   planted  a report with no proposal, a report with proposals only at declared bars, and an excerpt from bar 1 are rejected.
// Prints "boundary_report_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/boundary_report.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/seam_metrics.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480;
constexpr Tick kBar = 4 * kBeat;

void note(Track& t, Tick start, Tick dur, int pitch) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    t.notes.push_back(n);
}

void figA(Track& t, int bar) {
    const int p[4] = {60, 64, 67, 72};
    for (int i = 0; i < 4; ++i) note(t, bar * kBar + i * kBeat, kBeat, p[i]);
}
void figB(Track& t, int bar) {
    const int p[4] = {62, 65, 69, 74};
    for (int i = 0; i < 8; ++i) note(t, bar * kBar + i * (kBeat / 2), kBeat / 2, p[i / 2]);
}

Section sec(const char* label, int startBar, int bars) {
    Section s;
    s.label = label;
    s.type = "custom";
    s.startBar = startBar;
    s.bars = bars;
    return s;
}

Composition base() {
    Composition c;
    c.key.tonic = 0;
    c.key.scale = "major";
    Track t;
    t.id = 1;
    t.name = "piano";
    c.tracks.push_back(t);
    return c;
}

Composition threeSections() {
    Composition c = base();
    for (int b = 0; b < 24; ++b) (b >= 8 && b < 16) ? figB(c.tracks[0], b) : figA(c.tracks[0], b);
    c.sections = {sec("A", 0, 8), sec("B", 8, 8), sec("C", 16, 8)};
    return c;
}

Composition oneSection() {
    Composition c = base();
    for (int b = 0; b < 16; ++b) b < 8 ? figA(c.tracks[0], b) : figB(c.tracks[0], b);
    c.sections = {sec("A", 0, 16)};
    return c;
}

// 8 bars of A, one fill bar (half A's pitches, half B's, in eighths), 8 bars of B, as one section.
Composition fillSong() {
    Composition c = base();
    for (int b = 0; b < 17; ++b) {
        if (b < 8) figA(c.tracks[0], b);
        else if (b == 8) {
            const int p[4] = {60, 62, 67, 69};
            for (int i = 0; i < 8; ++i) note(c.tracks[0], b * kBar + i * (kBeat / 2), kBeat / 2, p[i / 2]);
        } else figB(c.tracks[0], b);
    }
    c.sections = {sec("A", 0, 17)};
    return c;
}

// The rule before the review fix (strict maxima only), kept to show the plateau case fails it.
std::vector<int> strictPeaks(const std::vector<std::pair<int, double>>& c) {
    std::vector<int> out;
    for (std::size_t k = 0; k < c.size(); ++k) {
        if (c[k].second < kBoundaryProposalThreshold) continue;
        if (k > 0 && !(c[k].second > c[k - 1].second)) continue;
        if (k + 1 < c.size() && !(c[k].second > c[k + 1].second)) continue;
        out.push_back(c[k].first);
    }
    return out;
}

// "" when a peak rule gives exactly the plateau answers.
std::string plateauVerdict(const std::function<std::vector<int>(const std::vector<std::pair<int, double>>&)>& rule) {
    using C = std::vector<std::pair<int, double>>;
    if (rule(C{{3, 0.1}, {4, 0.6}, {5, 0.6}, {6, 0.1}}) != std::vector<int>{4}) return "a two-bar plateau is not one peak at its first bar";
    if (rule(C{{3, 0.1}, {4, 0.6}, {5, 0.6 + 1e-12}, {6, 0.6}, {7, 0.2}}) != std::vector<int>{4}) return "a plateau within the tolerance is not one peak";
    if (rule(C{{3, 0.6}, {4, 0.6}, {5, 0.1}}) != std::vector<int>{3}) return "a plateau at the curve start is not one peak";
    if (rule(C{{3, 0.1}, {4, 0.6}, {5, 0.6}, {6, 0.9}, {7, 0.1}}) != std::vector<int>{6}) return "a rising plateau is taken for a peak";
    if (rule(C{{3, 0.1}, {4, 0.2}, {5, 0.2}, {6, 0.1}}) != std::vector<int>{}) return "a plateau under the threshold is proposed";
    if (rule(C{{3, 0.1}, {4, 0.7}, {5, 0.2}, {6, 0.8}, {7, 0.3}}) != std::vector<int>{4, 6}) return "strict peaks are lost";
    return "";
}

// "" when analysed_bars is the last bar the curve reads and never past the song.
std::string analysedVerdict(const Composition& song, const BoundaryReport& r) {
    if (r.curve.empty()) return r.analysedBars == 0 ? "" : "analysed_bars without a curve";
    if (r.analysedBars != r.curve.back().first + 1) return "analysed_bars is not the last curve bar + 1";
    if (r.analysedBars > song.totalBars()) return "analysed_bars lies past the song";
    return "";
}

// The checks a report must pass on the "one" song and the "three" song. Returns "" or the first failure.
std::string reportVerdict(const BoundaryReport& one, const BoundaryReport& three) {
    bool proposedNine = false;
    for (const auto& e : one.boundaries)
        if (e.kind == "proposed" && e.bar == 9) proposedNine = true;
    if (!proposedNine) return "no boundary proposed at the change inside one section";
    for (const auto* r : {&one, &three}) {
        std::vector<int> declared;
        for (const auto& e : r->boundaries)
            if (e.kind == "declared") declared.push_back(e.bar);
        for (const auto& e : r->boundaries)
            if (e.kind == "proposed")
                for (int d : declared)
                    if (std::abs(e.bar - d) < kBoundaryProposalMinDistance) return "a proposal lies at or next to a declared boundary";
    }
    return "";
}

// "" when the excerpt is exactly the notes of the range from time 0.
std::string excerptVerdict(const Composition& song, const BoundaryPlayRange& p, const Composition& ex) {
    const Tick from = song.timeMap.barToTick(p.region.contextFromBar - 1), to = song.timeMap.barToTick(p.region.contextToBar);
    std::vector<std::pair<Tick, int>> want, got;
    for (const auto& n : song.tracks[0].notes)
        if (n.start >= from && n.start < to) want.push_back({n.start - from, n.pitch});
    for (const auto& n : ex.tracks[0].notes) got.push_back({n.start, n.pitch});
    if (want != got) return "the excerpt is not the notes of bars " + std::to_string(p.region.contextFromBar) + "-" + std::to_string(p.region.contextToBar);
    return "";
}

int run() {
    const Composition three = threeSections(), one = oneSection();
    const BoundaryReport r3 = boundaryReport(three), r1 = boundaryReport(one);

    // three: two declared boundaries with the seam report's values and the curve's novelty.
    CHECK(r3.declared == 2);
    const SeamReport seams = seamReport(three);
    CHECK(seams.boundaries.size() == 2);
    std::vector<std::pair<int, double>> curve;
    for (const auto& [i, n] : formNoveltyCurve(three)) curve.push_back({i + 1, n});
    CHECK(r3.curve == curve);
    int seen = 0;
    for (const auto& e : r3.boundaries) {
        if (e.kind != "declared") continue;
        const auto& s = seams.boundaries[std::size_t(seen++)];
        CHECK(e.bar == s.bar && e.sectionBefore == s.sectionBefore && e.sectionAfter == s.sectionAfter);
        CHECK(e.seamValues.size() == s.values.size() && e.seamUnknown.size() == s.unknown.size());
        for (const auto& [id, v] : e.seamValues) CHECK(s.values.at(id) == v);
        CHECK(e.cadenceSubtype == s.cadenceSubtype);
        CHECK(e.novelty && *e.novelty > 0.5);  // a clear change of material at the declared bar
        for (const auto& [bar, n] : curve)
            if (bar == e.bar) CHECK(*e.novelty == n);
    }
    CHECK(r3.boundaries.size() == 2 && r3.boundaries[0].bar == 9 && r3.boundaries[1].bar == 17);

    // one: bar 9 proposed, novelty measured at every curve bar (not only declared ones).
    CHECK(r1.declared == 0 && r1.proposed == 1 && r1.boundaries.size() == 1);
    CHECK(r1.boundaries[0].kind == "proposed" && r1.boundaries[0].bar == 9 && !r1.boundaries[0].nearestDeclared);
    CHECK(static_cast<int>(r1.curve.size()) == 16 - 3);
    CHECK(reportVerdict(r1, r3).empty());

    // select: every entry.
    for (const auto* pair : {&r3, &r1}) {
        const Composition& song = pair == &r3 ? three : one;
        for (const auto& e : pair->boundaries) {
            auto p = boundaryPlayRange(song, *pair, e.index);
            CHECK(p.ok());
            CHECK(p->region.contextFromBar == std::max(1, e.bar - 2) && p->region.contextToBar == std::min(song.totalBars(), e.bar + 1));
            const Composition ex = boundaryExcerpt(song, p.value());
            CHECK(excerptVerdict(song, p.value(), ex).empty());
            CHECK(!ex.tracks[0].notes.empty() && ex.tracks[0].notes.front().start == 0);
        }
    }
    {
        auto p = boundaryPlayRange(three, r3, 2);
        CHECK(p.ok() && p->region.contextFromBar == 15 && p->region.contextToBar == 18 && !p->clamped);
        CHECK(p->region.contextStart == 14 * kBar && p->region.contextEnd == 18 * kBar);
        auto wide = boundaryPlayRange(three, r3, 2, 3);
        CHECK(wide.ok() && wide->region.contextFromBar == 14 && wide->region.contextToBar == 19);
        const Json j = boundaryPlayRangeJson(p.value());
        CHECK(j["first_bar"].asInt() == 15 && j["last_bar"].asInt() == 18 && j["index"].asInt() == 2);
        CHECK(!boundaryPlayRange(three, r3, 0).ok() && boundaryPlayRange(three, r3, 3).error().code == "analysis.boundary.select");
        CHECK(boundaryPlayRange(three, r3, 1, 0).error().code == "analysis.boundary.around");
        CHECK(boundaryPlayRange(three, r3, 1, 9).error().code == "analysis.boundary.around");
    }
    {  // a boundary at bar 2 is clamped to bar 1
        Composition c = base();
        for (int b = 0; b < 8; ++b) figA(c.tracks[0], b);
        c.sections = {sec("A", 0, 1), sec("B", 1, 7)};
        const BoundaryReport r = boundaryReport(c);
        CHECK(r.declared == 1 && r.boundaries[0].bar == 2 && !r.boundaries[0].novelty);  // curve starts at bar 3
        auto p = boundaryPlayRange(c, r, 1);
        CHECK(p.ok() && p->region.contextFromBar == 1 && p->region.contextToBar == 3 && p->clamped);
    }

    // edge: no sections; a 3-bar song.
    {
        Composition c = base();
        for (int b = 0; b < 16; ++b) figA(c.tracks[0], b);
        const BoundaryReport r = boundaryReport(c);
        CHECK(r.declared == 0 && r.proposed == 0 && r.boundaries.empty());
        CHECK(boundaryPlayRange(c, r, 1).error().code == "analysis.boundary.select");
        Composition s = base();
        for (int b = 0; b < 3; ++b) b < 2 ? figA(s.tracks[0], b) : figB(s.tracks[0], b);
        s.sections = {sec("A", 0, 2), sec("B", 2, 1)};
        const BoundaryReport rs = boundaryReport(s);
        CHECK(rs.curve.empty() && rs.proposed == 0 && rs.declared == 1 && !rs.boundaries[0].novelty);
        {
            const Json js = boundaryReportJson(rs);
            CHECK(js["boundaries"].asArray().size() == 1 && js["boundaries"].asArray()[0]["novelty"].isNull());
        }
    }

    // plateau and analysed bars (review fixes 2026-12-22)
    CHECK(plateauVerdict([](const auto& c) { return noveltyPeakBars(c); }).empty());
    CHECK(!plateauVerdict(strictPeaks).empty());  // planted: the strict rule misses the plateau
    CHECK(r1.analysedBars == 16 && r3.analysedBars == 24);
    CHECK(analysedVerdict(one, r1).empty() && analysedVerdict(three, r3).empty());
    {
        BoundaryReport planted = r1;
        planted.analysedBars = r1.curve.back().first + 2;  // the earlier off-by-one
        CHECK(!analysedVerdict(one, planted).empty());
        CHECK(boundaryReportJson(r1)["analysed_bars"].asInt() == 16);
    }
    {
        const Composition fill = fillSong();
        const BoundaryReport rf = boundaryReport(fill);
        double n9 = -1, n10 = -1;
        for (const auto& [bar, n] : rf.curve) {
            if (bar == 9) n9 = n;
            if (bar == 10) n10 = n;
        }
        std::vector<int> near;
        for (const auto& e : rf.boundaries)
            if (e.kind == "proposed" && (e.bar == 9 || e.bar == 10)) near.push_back(e.bar);
        std::printf("fill song: novelty bar 9 %.12f, bar 10 %.12f, proposals at the fill %zu\n", n9, n10, near.size());
        CHECK(near.size() == 1);  // one change, one proposal
        if (std::abs(n9 - n10) <= kBoundaryPlateauTolerance) CHECK(near[0] == 9);
        CHECK(analysedVerdict(fill, rf).empty() && rf.analysedBars == 17);
    }

    // planted faults
    {
        BoundaryReport none = r1;
        none.boundaries.clear();
        none.proposed = 0;
        CHECK(!reportVerdict(none, r3).empty());  // novelty only at declared boundaries, nothing proposed
        BoundaryReport atDeclared = r3;
        BoundaryEntry e;
        e.kind = "proposed";
        e.bar = 9;
        atDeclared.boundaries.push_back(e);
        CHECK(!reportVerdict(r1, atDeclared).empty());  // a proposal at a declared bar
        BoundaryReport onlyDeclared = r1;
        onlyDeclared.boundaries[0].bar = 3;  // the proposal moved off the change
        CHECK(!reportVerdict(onlyDeclared, r3).empty());
        auto p = boundaryPlayRange(three, r3, 2);
        CHECK(p.ok());
        const Composition fromOne = boundaryExcerpt(three, BoundaryPlayRange{2, 17, 2, false, transport::LoopRegion{}});
        CHECK(!excerptVerdict(three, p.value(), fromOne).empty());  // an excerpt from bar 1
    }

    // deterministic JSON
    CHECK(boundaryReportJson(r3).dump() == boundaryReportJson(boundaryReport(three)).dump());
    CHECK(boundaryReportJson(r3)["schema"].asString() == kBoundaryReportSchema);
    return 0;
}

}  // namespace

MG_TEST_MAIN(boundary_report_check) {
    const int rc = run();
    if (rc == 0) std::printf("boundary_report_check: OK\n");
    return rc;
}
