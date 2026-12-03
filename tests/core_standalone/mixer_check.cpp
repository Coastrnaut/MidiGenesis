// Qt-free track mixer check (MG-516): links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/export/mixer.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(mixer_core_check) {
    using namespace mg;
    using namespace mg::exporter;
    Composition c;
    for (int i = 0; i < 2; ++i) {
        Track t;
        t.id = c.allocateId();
        t.notes.push_back({c.allocateId(), 0, 240, 60, 90});
        c.tracks.push_back(t);
    }
    const StableId a = c.tracks[0].id, b = c.tracks[1].id;
    CHECK(setTrackSolo(c, a, true).ok());
    CHECK(audibility(c, a) == Audibility::Audible && audibility(c, b) == Audibility::SoloedElsewhere);
    CHECK(setTrackMute(c, a, true).ok());
    CHECK(audibility(c, a) == Audibility::Muted);  // mute wins over solo
    CHECK(setMidiVolume(c, b, 100).ok() && midiVolumeOf(c.tracks[1]) == 100);
    PreviewMix mix;
    mix.strips[b].previewMute = true;
    Composition p = applyPreviewMix(c, mix);
    CHECK(p.tracks[1].muted && !c.tracks[1].muted);
    std::printf("mixer_check: OK\n");
    return 0;
}
