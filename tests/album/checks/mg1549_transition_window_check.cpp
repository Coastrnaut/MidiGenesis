// MG-1549 backlog.cap_0185.ac03_transition_window_setting_used: the transition window length is a setting the detectors
// use. Constructed songs (4/4, 480 ticks a beat; section A bars 0-3, B from bar 4) plant a thinning, a sweep and a ramp
// spread over the two bars before the boundary: each is found with a 2-bar window and missed with the 1-bar default
// (the planted negative). The default report is byte-identical to transitions(); a window reaching before bar 1 is cut
// there (thinning then not evaluated); windows 0 and 9 are refused.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/transition_detectors.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480;

void note(Track& t, Tick start, Tick dur, int pitch, int vel = 90) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    t.notes.push_back(n);
}

Section sec(const char* label, int start, int bars) {
    Section s;
    s.label = label;
    s.type = "custom";
    s.startBar = start;
    s.bars = bars;
    return s;
}

Composition song(int tracks, int aBars = 4) {
    Composition c;
    for (int i = 0; i < tracks; ++i) {
        Track t;
        t.id = static_cast<StableId>(i + 1);
        t.name = "t" + std::to_string(i + 1);
        c.tracks.push_back(t);
    }
    c.sections = {sec("A", 0, aBars), sec("B", aBars, 1)};
    return c;
}

void quarters(Track& t, int bar, int pitch) {
    for (int b = 0; b < 4; ++b) note(t, (bar * 4 + b) * kBeat, kBeat, pitch);
}

TransitionDevice dev(const TransitionReport& r, const char* name) {
    for (const auto& d : r.boundaries.at(0).devices)
        if (d.device == name) return d;
    return {};
}

TransitionReport with(const Composition& c, int bars) {
    auto r = transitionsWith(c, TransitionOptions{bars});
    return r ? r.value() : TransitionReport{};
}

int run() {
    // Thinning over two bars: four tracks in bars 0-1, two in bars 2-3, all in bar 4.
    Composition thin = song(4);
    for (std::size_t i = 0; i < thin.tracks.size(); ++i)
        for (int bar = 0; bar < 5; ++bar)
            if (!(bar >= 2 && bar <= 3 && i >= 2)) quarters(thin.tracks[i], bar, 60);
    {
        const auto one = dev(with(thin, 1), "thinning");
        const auto two = dev(with(thin, 2), "thinning");
        CHECK(one.evaluated && !one.present && one.tracksBefore == 2 && one.tracksWindow == 2);  // bar 3 against bar 2
        CHECK(two.evaluated && two.present && two.tracksBefore == 4 && two.tracksWindow == 2);   // bars 2-3 against 0-1
    }
    // Sweep over two bars: half notes rising 60, 62 (bar 2), 64, 66 (bar 3): two notes in bar 3 alone.
    Composition sw = song(1);
    quarters(sw.tracks[0], 0, 55);
    quarters(sw.tracks[0], 1, 55);
    int pitch = 60;
    for (int h = 0; h < 4; ++h, pitch += 2) note(sw.tracks[0], (8 + h * 2) * kBeat, 2 * kBeat, pitch);
    {
        const auto one = dev(with(sw, 1), "sweep");
        const auto two = dev(with(sw, 2), "sweep");
        CHECK(!one.present);
        CHECK(two.present && two.direction == "up" && two.notes == 4);
    }
    // Ramp over two bars: one onset on beats 1 and 3 of bar 2 and beat 1 of bar 3, velocity 50, 70, 90.
    Composition rp = song(1);
    quarters(rp.tracks[0], 0, 60);
    quarters(rp.tracks[0], 1, 60);
    note(rp.tracks[0], 8 * kBeat, kBeat, 60, 50);
    note(rp.tracks[0], 10 * kBeat, kBeat, 60, 70);
    note(rp.tracks[0], 12 * kBeat, kBeat, 60, 90);
    {
        const auto one = dev(with(rp, 1), "ramp");
        const auto two = dev(with(rp, 2), "ramp");
        CHECK(!one.present);
        CHECK(two.present && two.kind == "velocity" && two.values.size() == 3);
    }
    // The default report is the old one, byte for byte; a 2-bar report names its window.
    for (const Composition* c : {&thin, &sw, &rp}) {
        const std::string old = transitionsJson(transitions(*c)).dump();
        CHECK(old == transitionsJson(with(*c, 1)).dump());
        CHECK(old.find("window_bars") == std::string::npos);
        CHECK(transitionsJson(with(*c, 2)).dump().find("\"window_bars\":2") != std::string::npos);
        CHECK(with(*c, 2).boundaries.at(0).windowBars == 2);
    }
    // A window reaching before bar 1 is cut there: boundary at bar 2 with a 3-bar window starts at bar 0, nothing before.
    {
        Composition c = song(2, 2);
        for (auto& t : c.tracks)
            for (int bar = 0; bar < 3; ++bar) quarters(t, bar, 60);
        const auto d = dev(with(c, 3), "thinning");
        CHECK(!d.evaluated && d.reason == "no_window_before");
    }
    // Out of range windows are refused.
    for (int bad : {0, 9, -1}) {
        const auto r = transitionsWith(thin, TransitionOptions{bad});
        CHECK(!r && r.error().code == "transitions.bad_window");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg1549_transition_window_check) {
    const int rc = run();
    if (rc == 0) std::printf("mg1549_transition_window_check: OK\n");
    return rc;
}
