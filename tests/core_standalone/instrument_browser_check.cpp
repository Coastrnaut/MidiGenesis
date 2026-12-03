// Qt-free instrument browser check (MG-515): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/export/instrument_browser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(instrument_browser_core_check) {
    using namespace mg;
    using namespace mg::exporter;
    CHECK(gmPrograms().size() == 128);
    CHECK(searchGmPrograms("sax").size() == 4);
    CHECK(searchGmPrograms("41").size() == 1 && searchGmPrograms("41")[0].name == "Violin");
    PitchPreviewRequest r;
    r.pitch = 72;
    auto c = makePitchPreview(r);
    CHECK(c.ok() && c.value().tracks.size() == 1 && c.value().tracks[0].notes.size() == 1);
    CHECK(c.value().tracks[0].notes[0].duration == 480);
    Composition s;
    Track t;
    t.id = s.allocateId();
    t.channel = 9;
    s.tracks.push_back(t);
    CHECK(setTrackInstrument(s, t.id, 10).error().code == "instrument.drum_track");
    std::printf("instrument_browser_check: OK\n");
    return 0;
}
