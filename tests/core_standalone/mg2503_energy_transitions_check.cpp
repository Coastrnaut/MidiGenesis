// MG-2503 (extends MG-441, part 1 of 2): section transition report.
//   ac01 backlog.r8_230.ac01 boundary matching (planned vs measured direction across the boundary bars) and the shape of
//        each section (steady, build, fade, spike, dip, uneven, unknown).
//   ac04 backlog.r8_230.ac04 the report states relative note activity is a proxy, not actual loudness; MG-441 unchanged.
//   ac05 backlog.r8_230.ac05 "average hides" on the section whose mean matches its target while its bars move.
//   ac06 backlog.r8_230.ac06 arrival harmony of each section (chord tone, non-chord tone, no chord, no melody note).
//   ac07 backlog.r8_230.ac07 a contradiction mark for opposing directions, cleared after a density edit.
//   acNN-planted: the MG-441 state (the curve's per-section averages only) must fail the ask's oracle.
// Measured energy is proportional to the onsets of a bar at one velocity (MG-276), so a bar with k eighth notes against a
// busiest bar of 8 measures k / 8. Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/arrange/energy_transitions.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::arrange;

namespace {

int g_failures = 0;
std::vector<std::string> g_why;
bool expect(bool cond, const char* what) {
    if (!cond) {
        g_why.push_back(what);
        ++g_failures;
    }
    return cond;
}

constexpr Tick kBar = 1920;
using SectionSpec = std::tuple<const char*, int, int, double>;  // label, start bar, bars, target

// One Lead track; bar b gets onsets[b] eighth notes at velocity 100 (the first at `firstPitch[b]` when given, else 72).
Composition song(const std::vector<SectionSpec>& sections, const std::vector<int>& onsets, const std::vector<int>& firstPitch = {}) {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    for (const auto& [label, start, bars, target] : sections) {
        Section s;
        s.label = label;
        s.startBar = start;
        s.bars = bars;
        s.energy = target;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (std::size_t b = 0; b < onsets.size(); ++b)
        for (int k = 0; k < onsets[b]; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(b) * kBar + k * 240;
            n.duration = 240;
            n.pitch = (k == 0 && b < firstPitch.size() && firstPitch[b] >= 0) ? firstPitch[b] : 72;
            n.velocity = 100;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    return c;
}

EnergyTransitionReport build(const Composition& c) {
    auto r = buildEnergyTransitions(c);
    expect(r.ok(), "report built");
    return r.ok() ? r.value() : EnergyTransitionReport{};
}

// MG-441 as passed: the curve's per-section values only (no boundaries, shapes, marks, arrivals; the MG-441 note).
EnergyTransitionReport reverted(const Composition& c) {
    EnergyTransitionReport r;
    auto curve = buildEnergyCurve(c);
    if (!curve) return r;
    r.proxyNote = curve->note;
    return r;
}

const EnergyBoundary* boundary(const EnergyTransitionReport& r, const std::string& to) {
    for (const auto& b : r.boundaries)
        if (b.toLabel == to) return &b;
    return nullptr;
}
const SectionShape* shape(const EnergyTransitionReport& r, const std::string& label) {
    for (const auto& s : r.shapes)
        if (s.label == label) return &s;
    return nullptr;
}
const SectionArrival* arrival(const EnergyTransitionReport& r, const std::string& label) {
    for (const auto& a : r.arrivals)
        if (a.label == label) return &a;
    return nullptr;
}
bool near(const std::optional<double>& a, double b) { return a && std::fabs(*a - b) < 1e-9; }

// ---- fixtures ----
// verse 0.30 (bars 0-1, 4 onsets), chorus 0.80 (bars 2-3, 2 onsets), bridge 0.80 (bars 4-5, 4 onsets), outro 0.20 (bar 6, empty).
Composition boundaryFixture(bool denser) {
    const int chorus = denser ? 8 : 2;
    return song({{"verse", 0, 2, 0.30}, {"chorus", 2, 2, 0.80}, {"bridge", 4, 2, 0.80}, {"outro", 6, 1, 0.20}}, {4, 4, chorus, chorus, 4, 4, 0});
}
Composition shapeFixture() {
    return song({{"steady", 0, 4, 0.20}, {"build", 4, 4, 0.10}, {"fade", 8, 4, 0.10}, {"spike", 12, 4, 0.90}, {"dip", 16, 4, 0.10},
                 {"uneven", 20, 4, 0.50}, {"sparse", 24, 4, 0.90}},
                {8, 8, 8, 8, 2, 4, 6, 8, 8, 6, 4, 2, 2, 2, 8, 2, 8, 8, 2, 8, 2, 6, 2, 6, 8, 0, 0, 0});
}
Composition arrivalFixture() {
    Composition c = song({{"a", 0, 1, 0.5}, {"b", 1, 1, 0.5}, {"c", 2, 1, 0.5}, {"d", 3, 1, 0.5}, {"e", 4, 1, 0.5}}, {1, 1, 1, 0, 1},
                         {64, 66, 60, -1, 62});
    ChordEvent cmaj;
    cmaj.start = 0;
    cmaj.duration = 2 * kBar;
    cmaj.symbol = "C";
    cmaj.root = 0;
    cmaj.pitchClasses = {0, 4, 7};
    c.chords.push_back(cmaj);
    ChordEvent d;  // no pitch classes listed: the root counts
    d.start = 4 * kBar;
    d.duration = kBar;
    d.symbol = "D";
    d.root = 2;
    c.chords.push_back(d);
    return c;
}

// ---- oracles ----
bool oracle01(const EnergyTransitionReport& r, const EnergyTransitionReport& s) {
    const int before = g_failures;
    const auto* ch = boundary(r, "chorus");
    expect(r.boundaries.size() == 3, "three boundaries");
    expect(ch && ch->planned == "rise" && near(ch->measuredChange, -0.5) && ch->measured == "drop" && !ch->matches, "verse -> chorus: planned rise, measured drop");
    const auto* br = boundary(r, "bridge");
    expect(br && br->planned == "hold" && br->measured == "rise" && !br->matches && !br->contradiction, "chorus -> bridge: hold vs rise, no contradiction");
    const auto* ou = boundary(r, "outro");
    expect(ou && ou->planned == "drop" && ou->measured == "unknown" && !ou->measuredChange && !ou->contradiction, "empty boundary bar: unknown, no mark");
    const char* names[] = {"steady", "build", "fade", "spike", "dip", "uneven", "sparse"};
    const char* want[] = {"steady", "build", "fade", "spike", "dip", "uneven", "unknown"};
    for (int i = 0; i < 7; ++i) {
        const auto* x = shape(s, names[i]);
        expect(x && x->shape == want[i], "section shape");
    }
    const auto* b = shape(s, "build");
    expect(b && b->measured.size() == 4 && std::fabs(b->measured[0] - 0.25) < 1e-9 && std::fabs(b->measured[3] - 1.0) < 1e-9, "build bars 0.25..1.00");
    expect(r.text().find("verse -> chorus at bar 3: planned rise") != std::string::npos, "boundary text");
    return g_failures == before;
}

bool oracle04(const EnergyTransitionReport& r) {
    const int before = g_failures;
    expect(r.proxyNote == kEnergyProxyNote, "proxy note");
    expect(r.measurementKind == "relative note activity", "measurement kind");
    expect(r.text().find("not actual loudness") != std::string::npos, "text states the proxy");
    return g_failures == before;
}

bool oracle05(const EnergyTransitionReport& s) {
    const int before = g_failures;
    int marked = 0;
    for (const auto& x : s.shapes) marked += x.averageHides ? 1 : 0;
    const auto* u = shape(s, "uneven");
    expect(marked == 1 && u && u->averageHides && near(u->measuredMean, 0.5), "exactly the uneven section is marked");
    expect(u && u->note.find("cannot show") != std::string::npos, "the mark says the average cannot show the shape");
    expect(s.text().find("uneven: shape uneven, target 0.50, measured mean 0.50; average hides") != std::string::npos, "text shows the mark");
    return g_failures == before;
}

bool oracle06(const EnergyTransitionReport& r) {
    const int before = g_failures;
    expect(r.arrivals.size() == 5, "five arrivals");
    const auto* a = arrival(r, "a");
    expect(a && a->outcome == "chord_tone" && a->pitch == 64 && a->chord == "C", "E over C: chord tone");
    const auto* b = arrival(r, "b");
    expect(b && b->outcome == "non_chord_tone" && b->pitch == 66, "F# over C: non-chord tone");
    if (!b) return false;
    const auto* c = arrival(r, "c");
    expect(c && c->outcome == "no_chord" && c->pitch == 60, "no chord sounding");
    const auto* d = arrival(r, "d");
    expect(d && d->outcome == "no_melody_note" && !d->pitch, "no melody note");
    const auto* e = arrival(r, "e");
    expect(e && e->outcome == "chord_tone" && e->chord == "D", "empty pitch classes: the root counts");
    expect(r.text().find("b arrives on non_chord_tone (bar " + std::to_string(b->bar + 1) + ", pitch 66 over C)") != std::string::npos, "arrival text names the bar");
    return g_failures == before;
}

bool oracle07(const EnergyTransitionReport& before, const EnergyTransitionReport& after) {
    const int start = g_failures;
    expect(before.contradictions().size() == 1 && before.contradictions()[0]->toLabel == "chorus", "one contradiction at the chorus");
    expect(before.text().find("CONTRADICTION: planned rise, measured drop") != std::string::npos, "contradiction text");
    const auto* ch = boundary(after, "chorus");
    expect(after.contradictions().empty(), "cleared after the density edit");
    expect(ch && ch->measured == "rise" && ch->matches, "chorus now rises as planned");
    return g_failures == start;
}

void ac01() { oracle01(build(boundaryFixture(false)), build(shapeFixture())); }
void ac04() {
    const Composition c = boundaryFixture(false);
    const std::string songBefore = toJson(c).dump();
    auto curveBefore = buildEnergyCurve(c);
    oracle04(build(c));
    auto curveAfter = buildEnergyCurve(c);
    expect(curveBefore.ok() && curveAfter.ok() && curveBefore->text() == curveAfter->text(), "MG-441 curve text unchanged");
    expect(toJson(c).dump() == songBefore, "song unchanged");
    expect(std::string(kEnergyMeasurementNote).find("estimate of activity and loudness") != std::string::npos, "MG-441 note kept as it was");
}
void ac05() { oracle05(build(shapeFixture())); }
void ac06() { oracle06(build(arrivalFixture())); }
void ac07() {
    Composition c = boundaryFixture(false);
    const auto before = build(c);
    // Density edit: the chorus bars get 8 eighth notes each (the targets are not touched).
    for (Tick bar : {Tick(2), Tick(3)})
        for (int k = 2; k < 8; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * kBar + k * 240;
            n.duration = 240;
            n.pitch = 72;
            n.velocity = 100;
            c.tracks[0].notes.push_back(n);
        }
    c.tracks[0].sortEvents();
    oracle07(before, build(c));
}

bool planted(const std::string& ac) {
    const int saved = g_failures;
    bool passed = true;
    if (ac == "ac01") passed = oracle01(reverted(boundaryFixture(false)), reverted(shapeFixture()));
    else if (ac == "ac04") passed = oracle04(reverted(boundaryFixture(false)));
    else if (ac == "ac05") passed = oracle05(reverted(shapeFixture()));
    else if (ac == "ac06") passed = oracle06(reverted(arrivalFixture()));
    else if (ac == "ac07") passed = oracle07(reverted(boundaryFixture(false)), reverted(boundaryFixture(true)));
    g_failures = saved;
    g_why.clear();
    return !passed;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2503_energy_transitions_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2503_energy_transitions_check <ac01|ac04|ac05|ac06|ac07>[-planted]\n");
        return 2;
    }
    const std::string arg = argv[1];
    const bool isPlanted = arg.size() > 8 && arg.substr(arg.size() - 8) == "-planted";
    const std::string ac = isPlanted ? arg.substr(0, arg.size() - 8) : arg;
    if (ac != "ac01" && ac != "ac04" && ac != "ac05" && ac != "ac06" && ac != "ac07") {
        std::fprintf(stderr, "unknown case %s\n", arg.c_str());
        return 2;
    }
    if (isPlanted) {
        if (!planted(ac)) {
            std::fprintf(stderr, "FAIL planted %s: the reverted MG-441 state passed the oracle\n", ac.c_str());
            return 1;
        }
        std::printf("mg2503_energy_transitions_check %s: OK (reverted MG-441 state caught)\n", arg.c_str());
        return 0;
    }
    if (ac == "ac01") ac01();
    else if (ac == "ac04") ac04();
    else if (ac == "ac05") ac05();
    else if (ac == "ac06") ac06();
    else ac07();
    for (const auto& w : g_why) std::fprintf(stderr, "FAIL %s\n", w.c_str());
    if (g_failures) return 1;
    std::printf("mg2503_energy_transitions_check %s: OK\n", ac.c_str());
    return 0;
}
