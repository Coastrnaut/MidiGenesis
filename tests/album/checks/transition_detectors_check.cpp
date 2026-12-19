// MG-1986 album.transition_detectors: the three transition detectors of the transition design doc
// (specs/1986-mg-1986-album-system-measure-part-2/contracts/transition-detectors.md) on constructed songs (4/4, 480
// ticks a beat, two sections A bars 0-1 and B from bar 2, so the window is bar 1 and the window before bar 0), each
// with a control that lacks the device; the boundary with no window before; a song without sections; the album view
// in album order; byte-identical JSON.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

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

// Four tracks, each playing quarter notes (same pitch) in bars 0..2.
Composition base(int tracks = 4) {
    Composition c;
    for (int i = 0; i < tracks; ++i) {
        Track t;
        t.id = static_cast<StableId>(i + 1);
        t.name = "t" + std::to_string(i + 1);
        c.tracks.push_back(t);
    }
    c.sections = {sec("A", 0, 2), sec("B", 2, 1)};
    return c;
}

void quarters(Track& t, int bar, int pitch) {
    for (int b = 0; b < 4; ++b) note(t, (bar * 4 + b) * kBeat, kBeat, pitch);
}

const TransitionDevice& dev(const TransitionReport& r, const char* name) {
    for (const auto& d : r.boundaries.at(0).devices)
        if (d.device == name) return d;
    static TransitionDevice none;
    return none;
}

int run() {
    // Control: every track plays the same in bars 0..2. No device.
    Composition control = base();
    for (auto& t : control.tracks)
        for (int bar = 0; bar < 3; ++bar) quarters(t, bar, 60);
    {
        const auto r = transitions(control);
        CHECK(r.boundaries.size() == 1 && r.boundaries[0].bar == 3 && r.boundaries[0].from == "A" && r.boundaries[0].to == "B");
        CHECK(r.boundaries[0].devices.size() == 3);
        CHECK(!dev(r, "thinning").present && dev(r, "thinning").tracksBefore == 4 && dev(r, "thinning").tracksWindow == 4);
        CHECK(!dev(r, "sweep").present);
        CHECK(!dev(r, "ramp").present);
    }
    // Thinning by tracks: two of four tracks drop out in the window.
    {
        Composition c = base();
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            for (int bar = 0; bar < 3; ++bar)
                if (!(bar == 1 && i >= 2)) quarters(c.tracks[i], bar, 60);
        const auto& d = dev(transitions(c), "thinning");
        CHECK(d.present && d.tracksBefore == 4 && d.tracksWindow == 2);
    }
    // Thinning by onsets: same single track, 16 sixteenths then 4 quarters.
    {
        Composition c = base(1);
        for (int i = 0; i < 16; ++i) note(c.tracks[0], i * kBeat / 4, kBeat / 4, 60);
        quarters(c.tracks[0], 1, 60);
        quarters(c.tracks[0], 2, 60);
        const auto& d = dev(transitions(c), "thinning");
        CHECK(d.present && d.onsetsBefore == 16 && d.onsetsWindow == 4 && d.tracksBefore == d.tracksWindow);
    }
    // Sweep: a held high note, then a rising run of five eighths (62..70, two beats from first to last onset) at the
    // end of the window. Controls: no one-direction run of three; a run of three inside half a beat.
    {
        Composition c = base(1);
        quarters(c.tracks[0], 0, 60);
        note(c.tracks[0], 4 * kBeat, 1 * kBeat, 75);
        for (int i = 0; i < 5; ++i) note(c.tracks[0], 5 * kBeat + kBeat / 2 + i * kBeat / 2, kBeat / 2, 62 + 2 * i);
        quarters(c.tracks[0], 2, 72);
        const auto& d = dev(transitions(c), "sweep");
        CHECK(d.present && d.direction == "up" && d.notes == 5 && d.beats == 2.0 && d.track == "t1");

        Composition zigzag = base(1);
        quarters(zigzag.tracks[0], 0, 60);
        note(zigzag.tracks[0], 4 * kBeat, 3 * kBeat, 67);
        note(zigzag.tracks[0], 7 * kBeat, kBeat / 2, 64);
        note(zigzag.tracks[0], 7 * kBeat + kBeat / 2, kBeat / 2, 67);  // 67, 64, 67
        quarters(zigzag.tracks[0], 2, 72);
        CHECK(!dev(transitions(zigzag), "sweep").present);

        Composition fast = base(1);
        quarters(fast.tracks[0], 0, 60);
        note(fast.tracks[0], 4 * kBeat, 3 * kBeat, 70);
        for (int i = 0; i < 3; ++i) note(fast.tracks[0], 7 * kBeat + i * kBeat / 4, kBeat / 4, 64 + i);  // 64, 65, 66 in half a beat
        quarters(fast.tracks[0], 2, 72);
        CHECK(!dev(transitions(fast), "sweep").present);

        Composition drums = c;  // the same run on a drum channel is no sweep
        drums.tracks[0].channel = 9;
        CHECK(!dev(transitions(drums), "sweep").present);
    }
    // Ramp by velocity (60, 70, 80, 90) and by density (1, 2, 3, 4 onsets per beat); flat is none.
    {
        Composition c = base(1);
        quarters(c.tracks[0], 0, 60);
        for (int b = 0; b < 4; ++b) note(c.tracks[0], (4 + b) * kBeat, kBeat, 60, 60 + 10 * b);
        quarters(c.tracks[0], 2, 60);
        const auto& d = dev(transitions(c), "ramp");
        CHECK(d.present && d.kind == "velocity" && d.values.size() == 4 && d.values.front() == 60.0 && d.values.back() == 90.0);

        Composition dens = base(1);
        quarters(dens.tracks[0], 0, 60);
        for (int b = 0; b < 4; ++b)
            for (int k = 0; k <= b; ++k) note(dens.tracks[0], (4 + b) * kBeat + k * kBeat / (b + 1), kBeat / (b + 1), 60);
        quarters(dens.tracks[0], 2, 60);
        const auto& e = dev(transitions(dens), "ramp");
        CHECK(e.present && e.kind == "density" && e.values == std::vector<double>({1, 2, 3, 4}));

        Composition down = base(1);
        quarters(down.tracks[0], 0, 60);
        for (int b = 0; b < 4; ++b) note(down.tracks[0], (4 + b) * kBeat, kBeat, 60, 90 - 10 * b);
        quarters(down.tracks[0], 2, 60);
        CHECK(!dev(transitions(down), "ramp").present);
    }
    // Boundary at bar 1: the window is the first bar, no window before.
    {
        Composition c = base(1);
        c.sections = {sec("intro", 0, 1), sec("A", 1, 2)};
        quarters(c.tracks[0], 0, 60);
        quarters(c.tracks[0], 1, 60);
        const auto r = transitions(c);
        CHECK(r.boundaries.size() == 1 && r.boundaries[0].bar == 2);
        CHECK(!dev(r, "thinning").evaluated && dev(r, "thinning").reason == "no_window_before");
    }
    // No sections: no boundaries.
    {
        Composition c = base(1);
        c.sections.clear();
        quarters(c.tracks[0], 0, 60);
        CHECK(transitions(c).boundaries.empty());
    }
    // Album view: two songs in album order; JSON byte-identical and carries the note.
    {
        Composition thin = base();
        for (std::size_t i = 0; i < thin.tracks.size(); ++i)
            for (int bar = 0; bar < 3; ++bar)
                if (!(bar == 1 && i >= 2)) quarters(thin.tracks[i], bar, 60);
        const std::vector<std::pair<std::string, Composition>> album = {{"t2", thin}, {"t1", control}};
        const auto a = albumTransitions(album);
        CHECK(a.tracks.size() == 2 && a.tracks[0].trackId == "t2" && a.tracks[1].trackId == "t1");
        CHECK(a.tracks[0].report.boundaries[0].devices[0].present && !a.tracks[1].report.boundaries[0].devices[0].present);
        const std::string j = albumTransitionsJson(a).dump();
        CHECK(j == albumTransitionsJson(albumTransitions(album)).dump());
        CHECK(j.find("\"schema\":\"mg.album_transitions/1\"") != std::string::npos);
        CHECK(j.find("not a quality judgement") != std::string::npos);
        CHECK(transitionsJson(transitions(control)).dump().find("\"schema\":\"mg.transitions/1\"") != std::string::npos);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(transition_detectors_check) {
    const int rc = run();
    if (rc == 0) std::printf("transition_detectors_check: OK\n");
    return rc;
}
