// Qt-free per-track meter check (MG-517): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/export/meters.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(meters_core_check) {
    using namespace mg;
    using namespace mg::exporter;
    Composition c;
    c.timeMap.setTempo(0, 120);
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.notes.push_back({c.allocateId(), 0, 240, 60 + i, 100});
        c.tracks.push_back(t);
    }
    c.tracks[1].muted = true;
    auto tl = measureTrackMeters(c, {}, {}, nullptr);
    CHECK(tl.ok());
    CHECK(tl.value().source == "observed_render");
    CHECK(tl.value().tracks[0].state == MeterState::Active && !tl.value().tracks[0].windows.empty());
    CHECK(tl.value().tracks[1].state == MeterState::Inactive && tl.value().tracks[1].windows.empty());
    MeterFollower f;
    auto r = f.read(tl.value(), {}, 0.05, MeterMode::Logical);
    CHECK(r.tracks[0].level.sounding);
    CHECK(meterText(r.tracks[1]) == "Inactive: muted");
    r = f.read(tl.value(), {}, 1.5, MeterMode::Logical);  // after the note and its release: measured silence
    CHECK(!r.tracks[0].level.sounding);
    std::printf("meters_check: OK\n");
    return 0;
}
