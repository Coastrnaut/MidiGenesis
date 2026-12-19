// MG-1463: final-chorus key lift (opt-in ComposeRequest::finalChorusLift). Test core.arrangement.final_chorus_lift:
//   1. song_key_lift (preset pop, seed 11) with lift 0 and +2: every note and chord before the final chorus (chorus3) is
//      identical; every pitched note from chorus3 on is exactly 2 higher; drum notes are identical; chords from chorus3
//      on have root and tones 2 higher; chorus1 and chorus2 chords stay in the home key;
//   2. the lifted song has exactly one key change, at chorus3's bar, to the home tonic + 2 with the same scale; the
//      unlifted song has none; the report names chorus3;
//   3. the default (0) gives equal songs on two runs and no key change;
//   4. song.bad_lift for 12, song.no_final_chorus for a form without a chorus.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

ComposeRequest request(int lift) {
    ComposeRequest r;
    r.title = "Lift";
    r.preset = "pop";
    r.form = "song_key_lift";
    r.seed = 11;
    r.finalChorusLift = lift;
    return r;
}

bool drumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

}  // namespace

MG_TEST_MAIN_ARGS(final_chorus_lift_check, int, char**) {
    ComposeReport rep0, rep2;
    auto a = composeSong(request(0), &rep0);
    auto b = composeSong(request(2), &rep2);
    CHECK(a.ok() && b.ok());
    const Composition& s0 = a.value();
    const Composition& s2 = b.value();
    const Section* last = nullptr;
    for (const auto& s : s0.sections)
        if (s.type == "chorus") last = &s;
    CHECK(last && last->label == "chorus3");
    const Tick from = s0.timeMap.barToTick(last->startBar);

    // 1. notes
    CHECK(s0.tracks.size() == s2.tracks.size());
    int lifted = 0, kept = 0;
    for (std::size_t ti = 0; ti < s0.tracks.size(); ++ti) {
        const auto& t0 = s0.tracks[ti];
        const auto& t2 = s2.tracks[ti];
        CHECK(t0.notes.size() == t2.notes.size());
        for (std::size_t ni = 0; ni < t0.notes.size(); ++ni) {
            const Note& n0 = t0.notes[ni];
            const Note& n2 = t2.notes[ni];
            CHECK(n0.start == n2.start && n0.duration == n2.duration && n0.velocity == n2.velocity);
            if (drumTrack(t0) || n0.start < from) {
                CHECK(n0.pitch == n2.pitch);
                ++kept;
            } else {
                int d = n2.pitch - n0.pitch;
                CHECK(d == 2 || d == 2 - 12);
                ++lifted;
            }
        }
    }
    CHECK(lifted > 0 && kept > 0);
    // chords
    CHECK(s0.chords.size() == s2.chords.size());
    int liftedChords = 0;
    for (std::size_t i = 0; i < s0.chords.size(); ++i) {
        const auto& c0 = s0.chords[i];
        const auto& c2 = s2.chords[i];
        if (c0.start < from) {
            CHECK(c0 == c2);
        } else {
            CHECK(c2.root == (c0.root + 2) % 12);
            CHECK(c0.pitchClasses.size() == c2.pitchClasses.size());
            for (std::size_t k = 0; k < c0.pitchClasses.size(); ++k) CHECK(c2.pitchClasses[k] == (c0.pitchClasses[k] + 2) % 12);
            CHECK(c0.roman == c2.roman);
            ++liftedChords;
        }
    }
    CHECK(liftedChords > 0);
    // 2. key change
    CHECK(s0.keyChanges.empty());
    CHECK(s2.keyChanges.size() == 1);
    CHECK(s2.keyChanges[0].bar == last->startBar);
    CHECK(s2.keyChanges[0].key.tonic == (s0.key.tonic + 2) % 12);
    CHECK(s2.keyChanges[0].key.scale == s0.key.scale);
    bool noted = false;
    for (const auto& n : rep2.notes) noted = noted || n.find("final chorus chorus3: lifted +2") != std::string::npos;
    CHECK(noted);
    // 3. default route
    auto again = composeSong(request(0));
    CHECK(again.ok() && again.value().tracks == s0.tracks && again.value().chords == s0.chords && again.value().keyChanges.empty());
    // 4. errors
    auto bad = composeSong(request(12));
    CHECK(!bad.ok() && bad.error().code == "song.bad_lift");
    ComposeRequest noChorus = request(2);
    noChorus.form.clear();
    noChorus.sections = {{"verse", "verse", 8, 0.6}, {"bridge", "bridge", 8, 0.7}};
    auto none = composeSong(noChorus);
    CHECK(!none.ok() && none.error().code == "song.no_final_chorus");
    std::printf("final_chorus_lift_check: OK\n");
    return 0;
}
