// MG-1495: audition the song with its accent grid shifted, the MIDI unchanged. A planted 4-bar 4/4 piano part plays
// quarter notes with velocity 120 on beat 1 and 60 on beats 2-4; a 3/4 bar is added to show per-meter patterns.
// Test: backlog.cap_0162.ac01_audition_shifted_accent_grid
#include "mg_test_main.h"

#include <cstdio>
#include <vector>

#include "midigenesis/export/accent_audition.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

Composition planted() {
    Composition c;
    Track t;
    t.name = "Piano";
    t.role = TrackRole::Piano;
    t.channel = 0;
    t.program = 0;
    const Tick q = c.timeMap.ppq();
    for (int bar = 0; bar < 4; ++bar)
        for (int beat = 0; beat < 4; ++beat)
            t.notes.push_back({0, c.timeMap.barToTick(bar) + beat * q, q / 2, 60 + beat, beat == 0 ? 120 : 60});
    c.tracks.push_back(t);
    return c;
}

int velocityAt(const Composition& c, int bar, int beat) {
    const Tick at = c.timeMap.barToTick(bar) + beat * c.timeMap.ppq();
    for (const auto& n : c.tracks[0].notes)
        if (n.start == at) return n.velocity;
    return -1;
}

std::vector<std::uint8_t> smfBytes(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }

}  // namespace

MG_TEST_MAIN_ARGS(accent_audition_check, int, char**) {
    const Composition song = planted();
    const auto tracksBefore = song.tracks;
    const auto bytesBefore = smfBytes(song);

    // US1: shift 4 sixteenths moves the beat-1 accent onto beat 2; audible; the song is unchanged.
    auto a = audio::accentShiftAudition(song, 4);
    CHECK(a);
    CHECK(a.value().shift == 4);
    for (int bar = 0; bar < 4; ++bar) {
        CHECK(velocityAt(a.value().song, bar, 0) == 60);
        CHECK(velocityAt(a.value().song, bar, 1) == 120);
        CHECK(velocityAt(a.value().song, bar, 2) == 60);
        CHECK(velocityAt(a.value().song, bar, 3) == 60);
        CHECK(velocityAt(song, bar, 0) == 120);
    }
    CHECK(a.value().changed == 8);
    const audio::Descriptors d = audio::describe(a.value().audio);
    CHECK(d.peakDbfs > -40.0);
    auto plain = audio::render(song);
    CHECK(plain);
    CHECK(plain.value().samples != a.value().audio.samples);
    CHECK(song.tracks == tracksBefore);
    CHECK(smfBytes(song) == bytesBefore);

    // Shift 0 and a whole bar keep the written accents; a negative shift moves earlier (onto beat 4).
    for (int s : {0, 16, -16, 32}) {
        auto same = audio::accentShiftedCopy(song, s);
        CHECK(same);
        CHECK(same.value().changed == 0);
        CHECK(same.value().song.tracks == tracksBefore);
    }
    auto back = audio::accentShiftedCopy(song, -4);
    CHECK(back);
    CHECK(velocityAt(back.value().song, 0, 3) == 120);
    CHECK(velocityAt(back.value().song, 0, 0) == 60);
    auto wrap = audio::accentShiftedCopy(song, 20);  // 20 = 16 + 4
    CHECK(wrap);
    CHECK(wrap.value().song.tracks == a.value().song.tracks);

    // A shift onto positions the part never plays leaves every note as written.
    auto odd = audio::accentShiftedCopy(song, 1);
    CHECK(odd);
    CHECK(odd.value().changed == 0);

    // US2: flat accents change nothing.
    Composition flat = song;
    for (auto& n : flat.tracks[0].notes) n.velocity = 80;
    auto f = audio::accentShiftedCopy(flat, 4);
    CHECK(f);
    CHECK(f.value().changed == 0);

    // Velocity bounds: beat 1 notes 127 then 67 67 67 (mean 82), beat 4 notes 10; shift 4 puts beat 4's 10 on beat 1.
    Composition low = song;
    for (auto& n : low.tracks[0].notes) {
        const int beat = static_cast<int>(low.timeMap.tickToBar(n.start).tickInBar / low.timeMap.ppq());
        if (beat == 0) n.velocity = n.start == 0 ? 127 : 67;
        if (beat == 3) n.velocity = 10;
    }
    auto l = audio::accentShiftedCopy(low, 4);
    CHECK(l);
    CHECK(velocityAt(l.value().song, 1, 0) == 1);       // 67 + 10 - 82 = -5 -> 1
    CHECK(velocityAt(l.value().song, 0, 0) == 55);      // 127 + 10 - 82
    for (const auto& n : l.value().song.tracks[0].notes) CHECK(n.velocity >= 1 && n.velocity <= 127);

    // Other meters keep their own pattern: a 3/4 bar 4 (beats 1..3 velocity 30, 90, 90) is not mixed with 4/4.
    Composition mixed = song;
    mixed.timeMap.setMeter(4, 3, 4);
    mixed.timeMap.setMeter(5, 4, 4);
    for (int beat = 0; beat < 3; ++beat)
        mixed.tracks[0].notes.push_back(
            {0, mixed.timeMap.barToTick(4) + beat * mixed.timeMap.ppq(), mixed.timeMap.ppq() / 2, 72, beat == 0 ? 30 : 90});
    auto m = audio::accentShiftedCopy(mixed, 4);
    CHECK(m);
    CHECK(velocityAt(m.value().song, 4, 0) == 90);  // from 3/4 position 8 (the third beat)
    CHECK(velocityAt(m.value().song, 4, 1) == 30);
    CHECK(velocityAt(m.value().song, 0, 1) == 120);

    // Empty song refused.
    Composition empty;
    auto e = audio::accentShiftAudition(empty, 4);
    CHECK(!e);
    CHECK(e.error().code == "audition.empty");

    std::printf("accent_audition_check: OK\n");
    return 0;
}
