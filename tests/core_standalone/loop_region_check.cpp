// Qt-free MG-501 loop region check (mg_core only; every preset including core-only). A 14-bar song: 4/4 at 120 BPM for
// bars 1-8, 90 BPM from bar 9, 3/4 from bar 11. The tick and second boundaries of loop windows are written out here by
// hand (independent of TimeMap's own conversion): bar k starts at (k-1)*1920 ticks up to bar 11, then 1440 ticks per bar;
// 120 BPM = 0.5 s per quarter (480 ticks); 90 BPM is stored as a MIDI tempo of 666667 microseconds per quarter (60e6/90
// rounded to whole microseconds, as in a Standard MIDI File), so a 90 BPM quarter lasts exactly 0.666667 s. Also clamping at the song's start and end, input
// refusals, and that planning reads the song only (its bytes are unchanged).
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/core/loop_region.h"
#include "midigenesis/core/project.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::transport;

namespace {

Composition song() {
    Composition c;
    c.title = "Loop";
    c.timeMap.setTempo(8 * 1920, 90.0);  // from bar 9
    c.timeMap.setMeter(10, 3, 4);        // from bar 11 (0-based bar index 10)
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    // One note per bar to the end of bar 14 (tick 10*1920 + 4*1440 = 24960).
    const Tick starts[14] = {0, 1920, 3840, 5760, 7680, 9600, 11520, 13440, 15360, 17280, 19200, 20640, 22080, 23520};
    for (Tick s : starts) {
        Note n;
        n.id = c.allocateId();
        n.start = s;
        n.duration = 480;
        n.pitch = 60;
        t.notes.push_back(n);
    }
    t.notes.back().duration = 1440;  // ends at the end of bar 14
    c.tracks.push_back(t);
    return c;
}

// Hand-written boundaries.
Tick barStart(int bar1) { return bar1 <= 11 ? Tick(bar1 - 1) * 1920 : Tick(10) * 1920 + Tick(bar1 - 11) * 1440; }
double secondsOf(Tick t) {
    const Tick change = 15360;  // bar 9
    if (t <= change) return double(t) / 480.0 * 0.5;
    return 16.0 + double(t - change) / 480.0 * 0.666667;
}
bool near(double a, double b) { return std::abs(a - b) < 1e-6; }

}  // namespace

MG_TEST_MAIN(loop_region_check) {
    const Composition c = song();
    const std::string bytes = toJson(c).dump();
    CHECK(c.totalBars() == 14);

    // Bars 9-10 with one bar before and one after: bars 8-11 (crosses the tempo change and ends at the meter change).
    auto r = planLoopRegion(c, 9, 10, 1, 1);
    CHECK(r.ok());
    const LoopRegion& L = r.value();
    CHECK(L.fromBar == 9 && L.toBar == 10 && L.contextFromBar == 8 && L.contextToBar == 11);
    CHECK(L.contextStart == barStart(8) && L.regionStart == barStart(9) && L.regionEnd == barStart(11) && L.contextEnd == barStart(12));
    CHECK(L.contextStart == 13440 && L.regionStart == 15360 && L.regionEnd == 19200 && L.contextEnd == 20640);
    CHECK(near(L.contextStartSeconds, 14.0) && near(L.regionStartSeconds, 16.0));
    CHECK(near(L.regionEndSeconds, 16.0 + 8 * 0.666667) && near(L.contextEndSeconds, 16.0 + 11 * 0.666667));
    CHECK(near(L.contextEndSeconds, secondsOf(20640)));
    CHECK(L.text().find("Loop bars 9-10 with 1 bar(s) before and 1 after: bars 8-11") != std::string::npos);

    // Every bar of the song: region start/end equal the hand map (lead-in/out 0).
    for (int b = 1; b <= 14; ++b) {
        auto one = planLoopRegion(c, b, b, 0, 0).take();
        CHECK(one.regionStart == barStart(b) && one.regionEnd == barStart(b + 1));
        CHECK(near(one.regionStartSeconds, secondsOf(barStart(b))) && near(one.regionEndSeconds, secondsOf(barStart(b + 1))));
        CHECK(one.contextStart == one.regionStart && one.contextEnd == one.regionEnd);
    }
    // Clamping at the edges.
    auto first = planLoopRegion(c, 1, 2, 2, 1).take();
    CHECK(first.contextFromBar == 1 && first.contextStart == 0 && first.contextToBar == 3);
    auto last = planLoopRegion(c, 13, 14, 1, 3).take();
    CHECK(last.contextFromBar == 12 && last.contextToBar == 14 && last.contextEnd == barStart(15) && near(last.contextEndSeconds, secondsOf(24960)));
    // Refusals.
    CHECK(planLoopRegion(c, 0, 2).error().code == "transport.loop_bars");
    CHECK(planLoopRegion(c, 5, 4).error().code == "transport.loop_bars");
    CHECK(planLoopRegion(c, 14, 15).error().code == "transport.loop_bars");
    CHECK(planLoopRegion(c, 3, 4, -1, 0).error().code == "transport.loop_context");
    CHECK(planLoopRegion(c, 3, 4, 0, kMaxLeadBars + 1).error().code == "transport.loop_context");
    // Read only.
    CHECK(toJson(c).dump() == bytes);
    std::printf("loop_region_check: %s\n", L.text().c_str());
    std::printf("loop_region_check: OK\n");
    return 0;
}
