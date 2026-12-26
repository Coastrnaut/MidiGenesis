// MG-3042: swells carried by controllers, accent steps within one part, levels within and across roles. One case for each
// CTest entry; the parts are made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/dynamics_report.h"

using namespace mg;

#define DY_CHECK(x) do { if (!(x)) { std::printf("dynamics_report_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

// Four notes a bar for four bars; the velocity of each bar is given.
Track part(const std::string& name, TrackRole role, const std::vector<int>& barVelocity, const std::vector<int>& expression = {}) {
    Track t;
    t.name = name;
    t.role = role;
    for (std::size_t b = 0; b < barVelocity.size(); ++b)
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.start = static_cast<Tick>(b) * kBar + i * kBeat;
            n.duration = kBeat / 2;
            n.velocity = barVelocity[b];
            t.notes.push_back(n);
        }
    for (std::size_t b = 0; b < expression.size(); ++b) t.controls.push_back({static_cast<Tick>(b) * kBar, ControlType::ControlChange, 11, expression[b]});
    return t;
}

Composition songOf(const std::vector<Track>& tracks) {
    Composition c;
    c.sections.push_back({"A", "verse", 0, 4});
    c.tracks = tracks;
    return c;
}

const analysis::DynamicsPart* find(const analysis::DynamicsReport& r, const std::string& name) {
    for (const auto& p : r.parts)
        if (p.part == name) return &p;
    return nullptr;
}

Composition swellSong() {
    return songOf({part("Strings", TrackRole::Strings, {80, 80, 80, 80}, {40, 60, 80, 100}), part("Rise", TrackRole::Lead, {60, 75, 90, 105}),
                   part("Flat", TrackRole::Piano, {70, 70, 70, 70}), part("Both", TrackRole::Brass, {60, 75, 90, 105}, {40, 60, 80, 100})});
}

int swell() {
    const auto r = analysis::dynamicsReport(swellSong());
    DY_CHECK(find(r, "Strings")->swell == "controller" && find(r, "Strings")->controllerReadings == 4);
    DY_CHECK(find(r, "Rise")->swell == "velocity" && find(r, "Rise")->velocityReadings == 4);
    DY_CHECK(find(r, "Flat")->swell == "none");
    DY_CHECK(find(r, "Both")->swell == "both");
    // A rise of only 15 is no swell; a two-reading rise is no swell.
    const auto small = analysis::dynamicsReport(songOf({part("Small", TrackRole::Lead, {60, 65, 70, 75}), part("Short", TrackRole::Bass, {60, 100})}));
    DY_CHECK(find(small, "Small")->swell == "none" && find(small, "Short")->swell == "none");
    // A volume event (CC7) after the last note changes nothing: four flat bars with one swell-sized step in bar 6.
    auto after = part("After", TrackRole::Strings, {80, 80, 80, 80});
    for (int b = 0; b < 4; ++b) after.controls.push_back({b * kBar, ControlType::ControlChange, 7, 60});
    const auto quiet = analysis::dynamicsReport(songOf({after}));
    after.controls.push_back({5 * kBar, ControlType::ControlChange, 7, 120});
    const auto late = analysis::dynamicsReport(songOf({after}));
    DY_CHECK(late.parts[0].swell == "none" && late.parts[0].controllerReadings == 4 && quiet.parts[0].controllerReadings == 4 && quiet.parts[0].swell == "none");
    // Controls stored out of time order, as a project file may hold them (loading keeps the stored order): read by time.
    auto mixed = part("Mixed", TrackRole::Strings, {80, 80, 80, 80}, {40, 60, 80, 100});
    std::reverse(mixed.controls.begin(), mixed.controls.end());
    const auto loaded = compositionFromJson(toJson(songOf({mixed})));
    DY_CHECK(loaded.ok() && loaded->tracks[0].controls.front().tick == 3 * kBar);
    const auto byTime = analysis::dynamicsReport(loaded.value());
    DY_CHECK(byTime.parts[0].swell == "controller" && byTime.parts[0].controllerReadings == 4);
    // A bar without notes breaks a velocity run.
    auto gap = part("Gap", TrackRole::Lead, {60, 75, 90, 105});
    gap.notes.erase(std::remove_if(gap.notes.begin(), gap.notes.end(), [](const Note& n) { return n.start >= kBar && n.start < 2 * kBar; }), gap.notes.end());
    DY_CHECK(analysis::dynamicsReport(songOf({gap})).parts[0].swell == "none");
    // A part with no notes is left out and named.
    const auto left = analysis::dynamicsReport(songOf({part("Strings", TrackRole::Strings, {80}), part("Silent", TrackRole::Pad, {})}));
    DY_CHECK(left.parts.size() == 1 && left.leftOut.size() == 1 && left.leftOut[0] == "Silent");
    DY_CHECK(analysis::dynamicsReport(songOf({part("Silent", TrackRole::Pad, {})})).empty());
    return 0;
}

// A piano at a steady 60 and drums at 110 between its notes.
Composition accentSong(bool alternating) {
    Track piano;
    piano.name = "Piano";
    piano.role = TrackRole::Piano;
    Track drums;
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.start = i * kBeat;
        n.duration = kBeat / 4;
        n.velocity = alternating && i % 2 == 1 ? 90 : 60;
        piano.notes.push_back(n);
        Note d = n;
        d.start = i * kBeat + kBeat / 2;
        d.velocity = 110;
        drums.notes.push_back(d);
    }
    return songOf({piano, drums});
}

int accents() {
    const auto steady = analysis::dynamicsReport(accentSong(false));
    DY_CHECK(find(steady, "Piano")->accentSteps == 0 && find(steady, "Drums")->accentSteps == 0);
    const auto alt = analysis::dynamicsReport(accentSong(true));
    DY_CHECK(find(alt, "Piano")->accentSteps == 8);
    // A chord (60, 62, 90 at one start) after a 60 is one onset at its loudest note: one step.
    Track chord;
    chord.name = "Chord";
    chord.role = TrackRole::Piano;
    const std::pair<Tick, int> played[] = {{0, 60}, {kBeat, 60}, {kBeat, 62}, {kBeat, 90}};
    for (const auto& [at, velocity] : played) {
        Note n;
        n.start = at;
        n.duration = kBeat / 2;
        n.pitch = 60 + static_cast<int>(chord.notes.size());
        n.velocity = velocity;
        chord.notes.push_back(n);
    }
    DY_CHECK(analysis::dynamicsReport(songOf({chord})).parts[0].accentSteps == 1);
    std::reverse(chord.notes.begin() + 1, chord.notes.end());  // the order inside the chord does not matter
    DY_CHECK(analysis::dynamicsReport(songOf({chord})).parts[0].accentSteps == 1);
    // 60, 75, 90 at one start: counted note by note it would be two steps, as one onset it is one.
    chord.notes[1].velocity = 60, chord.notes[2].velocity = 75, chord.notes[3].velocity = 90;
    std::sort(chord.notes.begin() + 1, chord.notes.end(), [](const Note& x, const Note& y) { return x.velocity < y.velocity; });
    for (std::size_t i = 1; i < chord.notes.size(); ++i) chord.notes[i].pitch = 60 + static_cast<int>(i);
    DY_CHECK(analysis::dynamicsReport(songOf({chord})).parts[0].accentSteps == 1);
    return 0;
}

int levels() {
    const auto r = analysis::dynamicsReport(songOf({part("Gtr 1", TrackRole::Guitar, {70, 70}), part("Gtr 2", TrackRole::Guitar, {90, 90}),
                                                    part("Bass", TrackRole::Bass, {100, 100})}));
    DY_CHECK(r.withinRole.size() == 1 && r.withinRole[0].role == "guitar" && std::fabs(r.withinRole[0].spread - 20) < 1e-9);
    DY_CHECK(r.crossRole.size() == 2 && r.crossRole[0].role == "bass" && std::fabs(r.crossRole[0].meanVelocity - 100) < 1e-9);
    DY_CHECK(r.crossRole[1].role == "guitar" && std::fabs(r.crossRole[1].meanVelocity - 80) < 1e-9 && std::fabs(r.crossRoleSpread - 20) < 1e-9);
    const auto one = analysis::dynamicsReport(songOf({part("Bass", TrackRole::Bass, {100})}));
    DY_CHECK(one.withinRole.empty() && one.crossRole.size() == 1 && one.crossRoleSpread == 0);
    const auto j = analysis::dynamicsReportToJson(r);
    DY_CHECK(j["schema"].asString() == "mg.dynamics_report/1" && j["levels"]["within_role"].asArray().size() == 1 && j["levels"]["cross_role"].asArray().size() == 2);
    return 0;
}

// The rules worked out again from the song (not from the report).
std::string swellOf(const Track& t) {
    auto run = [](const std::vector<double>& r) {
        for (std::size_t i = 0; i + 2 < r.size(); ++i) {
            bool up = true, down = true;
            for (std::size_t k = i; k + 1 < r.size(); ++k) {
                up = up && r[k + 1] >= r[k];
                down = down && r[k + 1] <= r[k];
                if ((up || down) && k + 1 - i + 1 >= 3 && std::fabs(r[k + 1] - r[i]) >= 16) return true;
            }
        }
        return false;
    };
    std::map<Tick, std::pair<double, int>> bars;
    for (const auto& n : t.notes) {
        bars[n.start / kBar].first += n.velocity;
        bars[n.start / kBar].second += 1;
    }
    std::vector<double> v, c;
    for (const auto& [b, s] : bars) v.push_back(s.first / s.second);
    for (const auto& e : t.controls) c.push_back(e.b);
    const bool bv = run(v), bc = run(c);
    return bv && bc ? "both" : bv ? "velocity" : bc ? "controller" : "none";
}

int stepsOf(const std::vector<const Track*>& tracks) {
    std::map<Tick, int> onsets;
    for (const auto* t : tracks)
        for (const auto& n : t->notes) onsets[n.start] = std::max(onsets[n.start], n.velocity);
    int steps = 0, before = 1000;
    for (const auto& [tick, v] : onsets) {
        steps += v >= before + 12 ? 1 : 0;
        before = v;
    }
    return steps;
}

bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const auto& parts = j["parts"].asArray();
    if (parts.size() != c.tracks.size()) return false;
    std::map<std::string, int> perRole;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (parts[i]["swell"].asString() != swellOf(c.tracks[i])) return false;
        if (parts[i]["accent_steps"].asInt(-1) != stepsOf({&c.tracks[i]})) return false;
        perRole[roleName(c.tracks[i].role)] += 1;
    }
    std::size_t multi = 0;
    for (const auto& [role, n] : perRole) multi += n >= 2 ? 1 : 0;
    const auto& levels = j["levels"];
    return levels["within_role"].isArray() && levels["within_role"].asArray().size() == multi && levels["cross_role"].asArray().size() == perRole.size();
}

int planted() {
    int rejected = 0;
    const auto s = swellSong();
    const Json real1 = analysis::dynamicsReportToJson(analysis::dynamicsReport(s));
    DY_CHECK(reportFollowsTheSong(s, real1));
    Json pf1 = real1;  // PF-1: the controller-carried swell marked absent
    pf1["parts"].mutArray()[0]["swell"] = Json("none");
    rejected += reportFollowsTheSong(s, pf1) ? 0 : 1;
    const auto a = accentSong(false);
    const Json real2 = analysis::dynamicsReportToJson(analysis::dynamicsReport(a));
    DY_CHECK(reportFollowsTheSong(a, real2));
    Json pf2 = real2;  // PF-2: the piano's steps counted over the piano and drum onsets together
    const int merged = stepsOf({&a.tracks[0], &a.tracks[1]});
    DY_CHECK(merged > 0);
    pf2["parts"].mutArray()[0]["accent_steps"] = Json(merged);
    rejected += reportFollowsTheSong(a, pf2) ? 0 : 1;
    const auto g = songOf({part("Gtr 1", TrackRole::Guitar, {70, 70}), part("Gtr 2", TrackRole::Guitar, {90, 90}), part("Bass", TrackRole::Bass, {100, 100})});
    const Json real3 = analysis::dynamicsReportToJson(analysis::dynamicsReport(g));
    DY_CHECK(reportFollowsTheSong(g, real3));
    Json pf3 = real3;  // PF-3: within-role levels merged into the cross-role list
    for (const auto& w : real3["levels"]["within_role"].asArray())
        for (const auto& p : w["parts"].asArray()) pf3["levels"]["cross_role"].mutArray().push_back(p);
    pf3["levels"].mutObject().erase("within_role");
    rejected += reportFollowsTheSong(g, pf3) ? 0 : 1;
    DY_CHECK(rejected == 3);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(dynamics_report_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "swell") failed = swell();
    if (wanted == "accents") failed = accents();
    if (wanted == "levels") failed = levels();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("dynamics_report_check %s: OK\n", wanted.c_str());
    return failed;
}
