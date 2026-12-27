// MG-2420 (backlog.r8_147, extends MG-287): the validity study's extension block, made only on request.
//   ac01  every invariance and known-groups row carries a stated direction, an observed direction and agreement; a planted
//         row whose observed direction contradicts the stated one reads agree=false; the block is made in under 2 s
//   ac02  a planted benchmark: the pooled ranking puts arm A first, the stratified ranking (mean rank within each prompt)
//         puts A last; a prompt with one valued arm is excluded; without a benchmark the stratified ranking is "not run"
//   ac03  syncopated drums and an on-beat bass: two per-track readings that differ, the combined value equal to the
//         registry value, a one-note track unknown with its reason; a non-rhythm metric refused
// Planted faults are patches outside the repository (specs/2420-.../tasks.md T011). Qt-free, offline.
// Prints "mg2420_validity_extension_check <case>: OK".
#include "mg_test_main.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_validity.h"
#include "midigenesis/analysis/registry_report.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::validity;

namespace {

int directions() {
    const auto refs = analysis::syntheticCalibrationSet();
    ValidityReport r;
    r.invariance = invarianceChecks(refs);
    r.knownGroups = knownGroups(refs, 20261130);
    const auto started = std::chrono::steady_clock::now();
    const ValidityExtension ext = validityExtension(r, nullptr, refs);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    CHECK(seconds < 2.0);  // SC-006
    CHECK(ext.directions.size() == r.invariance.size() + r.knownGroups.size());
    for (const auto& d : ext.directions) {
        CHECK(d.stated == "up" || d.stated == "down" || d.stated == "unchanged" || d.stated == "none stated");
        CHECK(d.observed == "up" || d.observed == "down" || d.observed == "unchanged");
        CHECK(d.agree == (d.stated != "none stated" && d.stated == d.observed));
    }
    // The expectation words map as the spec says.
    CHECK(statedDirection("invariant") == "unchanged" && statedDirection("near-invariant") == "unchanged");
    CHECK(statedDirection("lower") == "down" && statedDirection("unchanged") == "unchanged" && statedDirection("") == "none stated");
    // Invariance: unchanged within the tolerance, else the sign of the largest change.
    InvarianceRow inv;
    inv.metric = "rhythm.accent_alignment";
    inv.perturbation = "tempo x1.3";
    inv.expectation = "invariant";
    inv.tolerance = 1e-9;
    inv.maxAbsChange = 0.5;
    inv.largestChange = 0.5;  // planted: it rose
    const auto up = directionOf(inv);
    CHECK(up.stated == "unchanged" && up.observed == "up" && !up.agree);
    inv.largestChange = -0.5;
    CHECK(directionOf(inv).observed == "down");
    inv.maxAbsChange = 0.0;
    inv.largestChange = 0.0;
    CHECK(directionOf(inv).observed == "unchanged" && directionOf(inv).agree);
    // Known groups: unchanged when |median| <= 1e-9, else its sign.
    KnownGroupsRow kg;
    kg.metric = "interval.gap_fill";
    kg.expectation = "lower";
    kg.medianChange = 0.2;  // planted: it rose
    CHECK(directionOf(kg).stated == "down" && directionOf(kg).observed == "up" && !directionOf(kg).agree);
    kg.medianChange = -0.2;
    CHECK(directionOf(kg).observed == "down" && directionOf(kg).agree);
    kg.medianChange = 1e-10;
    CHECK(directionOf(kg).observed == "unchanged");
    kg.expectation = "something else";
    CHECK(directionOf(kg).stated == "none stated" && !directionOf(kg).agree);
    // The JSON block has the contract's keys.
    const Json j = extensionToJson(ext);
    CHECK(j["directions"].isArray() && j["stratified"].isArray() && j["perTrack"].isArray());
    const Json& d0 = j["directions"].asArray().at(0);
    CHECK(d0.contains("metric") && d0.contains("perturbation") && d0.contains("stated") && d0.contains("observed") && d0["agree"].isBool());
    return 0;
}

Json cell(const std::string& arm, const std::string& prompt, double o1) {
    Json c = Json::object();
    c["arm"] = Json(arm);
    c["prompt"] = Json(prompt);
    c["seed"] = Json(1);
    c["status"] = Json("ok");
    Json o = Json::object();
    o["O1"] = Json(o1);
    c["outcomes"] = o;
    return c;
}

int strata() {
    // Arm A wins p1 by a large margin and loses p2..p4 by small margins; p5 has only arm A.
    Json bench = Json::object();
    Json cells = Json::array();
    cells.push(cell("A", "p1", 10.0));
    cells.push(cell("B", "p1", 0.0));
    for (const char* p : {"p2", "p3", "p4"}) {
        cells.push(cell("A", p, 0.9));
        cells.push(cell("B", p, 1.0));
    }
    cells.push(cell("A", "p5", 5.0));
    bench["cells"] = cells;
    const auto pooled = rankStability(bench, 0, 1);
    const auto s = stratifiedRanking(bench, pooled);
    CHECK(!s.empty() && s[0].outcome == "O1" && s[0].status == "run");
    CHECK((s[0].pooledOrder == std::vector<std::string>{"A", "B"}));
    CHECK((s[0].order == std::vector<std::string>{"B", "A"}));
    CHECK((s[0].strata == std::vector<std::string>{"p1", "p2", "p3", "p4"}));
    CHECK((s[0].excluded == std::vector<std::string>{"p5"}));
    CHECK(s[0].arms.size() == 2 && s[0].arms[0].arm == "B" && std::fabs(s[0].arms[0].meanRank - 1.25) < 1e-12 && s[0].arms[0].strata == 4);
    CHECK(s[0].arms[1].arm == "A" && std::fabs(s[0].arms[1].meanRank - 1.75) < 1e-12 && s[0].arms[1].strata == 4);
    // A tie inside a stratum takes the mid-rank; arms with equal mean ranks are ordered by id.
    Json tie = Json::object();
    Json tc = Json::array();
    tc.push(cell("B", "q1", 1.0));
    tc.push(cell("A", "q1", 1.0));
    tie["cells"] = tc;
    const auto t = stratifiedRanking(tie, rankStability(tie, 0, 1));
    CHECK((t[0].order == std::vector<std::string>{"A", "B"}) && std::fabs(t[0].arms[0].meanRank - 1.5) < 1e-12);
    // Without a benchmark: not run.
    const auto none = stratifiedRanking(Json::object(), rankStability(Json::object(), 0, 1));
    CHECK(!none.empty() && none[0].status.rfind("not run", 0) == 0 && none[0].order.empty());
    return 0;
}

Composition twoTracks() {
    Composition c;
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    for (int i = 0; i < 8; ++i) {
        Note d;
        d.id = c.allocateId();
        d.start = i * 480 + 240;  // off the beat
        d.duration = 120;
        d.pitch = 38;
        d.velocity = 100;
        drums.notes.push_back(d);
        Note b;
        b.id = c.allocateId();
        b.start = i * 480;  // on every beat
        b.duration = 400;
        b.pitch = 36 + (i % 2) * 7;
        b.velocity = 90;
        bass.notes.push_back(b);
    }
    Note p;
    p.id = c.allocateId();
    p.start = 0;
    p.duration = 1920;
    p.pitch = 60;
    p.velocity = 70;
    pad.notes.push_back(p);
    c.tracks = {drums, bass, pad};
    return c;
}

int perTrack() {
    const Composition c = twoTracks();
    const auto r = perTrackRhythm(c, "rhythm.syncopation");
    CHECK(r.ok());
    const auto& p = r.value();
    std::optional<double> registry;
    for (const auto& v : analysis::registryReport(c).values)
        if (v.id == "rhythm.syncopation" && !v.unknown) registry = v.value;
    CHECK(registry && p.combined && std::fabs(*p.combined - *registry) < 1e-12);
    CHECK(p.tracks.size() == 3 && p.tracks[0].name == "Drums" && p.tracks[1].name == "Bass" && p.tracks[2].name == "Pad");
    CHECK(p.tracks[0].value && p.tracks[1].value && std::fabs(*p.tracks[0].value - *p.tracks[1].value) > 0.1);
    CHECK(!p.tracks[2].value && !p.tracks[2].reason.empty());
    const auto refused = perTrackRhythm(c, "harmony.chord_tone_ratio");
    CHECK(!refused.ok() && refused.error().code == "validity.not_rhythm_metric");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2420_validity_extension_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = directions();
    else if (which == "ac02") rc = strata();
    else if (which == "ac03") rc = perTrack();
    else std::fprintf(stderr, "usage: mg2420_validity_extension_check ac01|ac02|ac03\n");
    if (rc == 0) std::printf("mg2420_validity_extension_check %s: OK\n", which.c_str());
    return rc;
}
