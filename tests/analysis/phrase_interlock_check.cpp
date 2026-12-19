// MG-1487: interlock reading anchored to a selected phrase. A planted 8-bar 4/4 song: drums on every eighth in bars 1-4
// and on the quarters in bars 5-8 (48 slots, the busiest part of the whole song); guitar on sixteenths 1-10 of bars 5-8
// (40 slots, the busiest part of bars 5-8); bass on sixteenths 12 and 15 of bars 5-8 (inside the guitar's gaps).
// Test: core.metric.interlock_selected_phrase
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/phrase_interlock.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

Track track(const std::string& name, TrackRole role, int channel) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

void add(Track& t, const Composition& c, int bar, int slot, int pitch) {
    const Tick six = Tick(c.timeMap.ppq()) / 4;
    t.notes.push_back({0, c.timeMap.barToTick(bar) + slot * six, six, pitch, 90});
}

Composition planted() {
    Composition c;
    Track drums = track("Drums", TrackRole::Drums, kPercussionChannel), guitar = track("Guitar", TrackRole::Guitar, 1),
          bass = track("Bass", TrackRole::Bass, 2);
    for (int b = 0; b < 4; ++b)
        for (int s = 0; s < 16; s += 2) add(drums, c, b, s, 42);
    for (int b = 4; b < 8; ++b) {
        for (int s = 0; s < 16; s += 4) add(drums, c, b, s, 36);
        for (int s = 0; s < 10; ++s) add(guitar, c, b, s, 64);
        add(bass, c, b, 11, 40);
        add(bass, c, b, 14, 40);
    }
    c.tracks = {drums, guitar, bass};
    return c;
}

int run() {
    const Composition song = planted();
    auto rr = phraseInterlock(song, 5, 4);
    CHECK(rr.ok());
    const PhraseInterlock& r = rr.value();
    // the phrase's busiest part, not the song's (the named failure)
    CHECK(r.busiest == "Guitar" && r.songBusiest == "Drums" && r.firstBar == 5 && r.lastBar == 8);
    CHECK(r.busiestSlots == 40 && r.phraseSlots == 64 && r.unionSlots == 52 && r.known && std::fabs(r.share - 0.5) < 1e-12);
    CHECK(r.others.size() == 2 && r.others[0] == (PartFill{"Drums", 16, 4}) && r.others[1] == (PartFill{"Bass", 8, 8}));
    const std::string text = phraseInterlockText(r);
    CHECK(text == "bars 5-8: busiest Guitar (40 of 64 slots; whole song: Drums), others fill 12 of 24 gaps (0.500)\n"
                  "  Drums: 16 slots, fills 4 gaps\n  Bass: 8 slots, fills 8 gaps\n");
    // the whole range equals the registered whole-song reading exactly (SC-002)
    auto whole = phraseInterlock(song, 1, 8);
    CHECK(whole.ok() && whole.value().busiest == "Drums" && whole.value().known);
    bool found = false;
    for (const auto& m : computeExtendedMetrics(song))
        if (m.id == "groove.complementary_coverage") {
            found = true;
            CHECK(!m.unknown && m.raw == whole.value().share);
        }
    CHECK(found);
    // unknown: only the drums sound in bars 1-4
    auto first = phraseInterlock(song, 1, 4);
    CHECK(first.ok() && !first.value().known && first.value().reason == "fewer than two parts with notes in the phrase");
    CHECK(phraseInterlockText(first.value()) == "bars 1-4: unknown (fewer than two parts with notes in the phrase)\n");
    // unknown: the busiest part occupies every slot of the phrase
    Composition full;
    Track a = track("A", TrackRole::Lead, 0), b = track("B", TrackRole::Bass, 1);
    for (int s = 0; s < 16; ++s) add(a, full, 0, s, 72);
    add(b, full, 0, 0, 40);
    full.tracks = {a, b};
    auto fr = phraseInterlock(full, 1, 1);
    CHECK(fr.ok() && !fr.value().known && fr.value().reason == "the busiest part occupies every grid slot of the phrase" && fr.value().busiest == "A");
    // clipping to the song's last bar
    auto clip = phraseInterlock(song, 7, 5);
    CHECK(clip.ok() && clip.value().lastBar == 8 && clip.value().phraseSlots == 32 && clip.value().busiest == "Guitar");
    // refusals
    CHECK(!phraseInterlock(song, 0, 4).ok() && phraseInterlock(song, 0, 4).error().code == "interlock.bad_phrase");
    CHECK(!phraseInterlock(song, 1, 0).ok());
    CHECK(!phraseInterlock(song, 9, 1).ok());
    CHECK(!phraseInterlock(Composition{}, 1, 1).ok());
    // deterministic and read-only
    CHECK(phraseInterlock(planted(), 5, 4).value() == r);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(phrase_interlock_check, int, char**) {
    if (run() != 0) return 1;
    std::printf("phrase_interlock_check: OK\n");
    return 0;
}
