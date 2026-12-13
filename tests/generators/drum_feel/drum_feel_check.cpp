// MG-2072 (AC-4) engines.drum_feel: each drum gets its own shift and loudness by its place in the bar, the same in every bar, from
// the seed. The planted part that moves all drums alike must be rejected. Made-up notes; offline.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "midigenesis/generators/drum_feel.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

#define DF_CHECK(x) do { if (!(x)) { std::printf("drum_feel_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kKick = 36, kSnare = 38, kHat = 42, kRide = 51;
constexpr int kBars = 4;

Note hit(int pitch, Tick start) {
    Note n;
    n.pitch = pitch;
    n.start = start;
    n.duration = 120;
    n.velocity = 90;
    return n;
}

// Four bars of 4/4: bass drum, snare and hi-hat on every beat, and hi-hats on the half beats.
std::vector<Note> part() {
    std::vector<Note> notes;
    for (int beat = 0; beat < 4 * kBars; ++beat) {
        for (int pitch : {kKick, kSnare, kHat}) notes.push_back(hit(pitch, beat * 480));
        notes.push_back(hit(kHat, beat * 480 + 240));
    }
    return notes;
}

// The criterion: on beat 2 the three drums have three different shifts.
bool eachDrumHasItsOwnShift(const std::vector<Note>& before, const std::vector<Note>& after) {
    std::vector<Tick> shifts;
    for (int pitch : {kKick, kSnare, kHat})
        for (std::size_t i = 0; i < before.size(); ++i)
            if (before[i].pitch == pitch && before[i].start == 480) shifts.push_back(after[i].start - before[i].start);
    return shifts.size() == 3 && shifts[0] != shifts[1] && shifts[0] != shifts[2] && shifts[1] != shifts[2];
}

std::vector<Note> notesOf(const Composition& song, const std::string& track) {
    for (const auto& t : song.tracks)
        if (t.name == track) return t.notes;
    return {};
}

}  // namespace

MG_TEST_MAIN(drum_feel_check) {
    const TimeMap time;  // 4/4, 480 ticks per quarter
    const Tick largest = gen::drumFeelMaxShift(time);
    DF_CHECK(largest == 24);
    const auto plain = part();
    DF_CHECK(gen::applyDrumFeel(plain, time, true, 0, 1) == plain);

    int seedsWithThreeShifts = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto felt = gen::applyDrumFeel(plain, time, true, 100, seed);
        DF_CHECK(felt == gen::applyDrumFeel(plain, time, true, 100, seed));
        DF_CHECK(felt.size() == plain.size());
        if (eachDrumHasItsOwnShift(plain, felt)) ++seedsWithThreeShifts;
        for (std::size_t i = 0; i < plain.size(); ++i) {
            DF_CHECK(felt[i].pitch == plain[i].pitch && felt[i].velocity >= 1 && felt[i].velocity <= 127 && felt[i].duration >= 1);
            DF_CHECK(std::llabs(felt[i].start - plain[i].start) <= largest);
            DF_CHECK(time.tickToBar(felt[i].start).bar == time.tickToBar(plain[i].start).bar);
            // The same drum at the same place has the same feel one bar later.
            for (std::size_t k = i + 1; k < plain.size(); ++k)
                if (plain[k].pitch == plain[i].pitch && plain[k].start == plain[i].start + 4 * 480)
                    DF_CHECK(felt[k].start - felt[i].start == 4 * 480 && felt[k].velocity == felt[i].velocity);
        }
    }
    // Two drums may by chance land on the same tick; most seeds must tell all three apart.
    DF_CHECK(seedsWithThreeShifts > 10);
    DF_CHECK(gen::applyDrumFeel(plain, time, true, 100, 1) != gen::applyDrumFeel(plain, time, true, 100, 2));

    // Planted: one shift for all drums is what a groove does, and it must not pass as this feature.
    auto alike = plain;
    for (auto& n : alike) n.start += 10;
    DF_CHECK(!eachDrumHasItsOwnShift(plain, alike));

    // One more drum does not change the others.
    auto withRide = plain;
    for (int beat = 0; beat < 4 * kBars; ++beat) withRide.push_back(hit(kRide, beat * 480));
    const auto a = gen::applyDrumFeel(plain, time, true, 100, 7), b = gen::applyDrumFeel(withRide, time, true, 100, 7);
    for (std::size_t i = 0; i < plain.size(); ++i) DF_CHECK(a[i] == b[i]);

    // A locked hit stays, and its neighbours of the same drum do not run into it.
    std::vector<Note> tight;
    for (int k = 0; k < 16; ++k) tight.push_back(hit(kHat, k * 120));
    tight[5].locked = true;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const auto felt = gen::applyDrumFeel(tight, time, true, 100, seed);
        DF_CHECK(felt[5] == tight[5]);
        for (std::size_t k = 1; k < felt.size(); ++k) DF_CHECK(felt[k].start >= felt[k - 1].end());
    }
    // On a track that is not on the drum channel every note is "other".
    DF_CHECK(gen::drumVoiceOf(kKick, true) == gen::DrumVoice::Kick && gen::drumVoiceOf(kKick, false) == gen::DrumVoice::Other);

    // A compiled song: only the drums change, and the setting is stored only when it is used.
    const auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n");
    DF_CHECK(parsed.ok());
    mgl::CompileOptions options;
    const auto straight = mgl::compile(*parsed.document, options);
    options.drumFeelPercent = 60;
    const auto felt = mgl::compile(*parsed.document, options);
    DF_CHECK(straight.ok() && felt.ok());
    DF_CHECK(!notesOf(*straight.composition, "DRUMS").empty());
    DF_CHECK(notesOf(*straight.composition, "DRUMS") != notesOf(*felt.composition, "DRUMS"));
    DF_CHECK(notesOf(*straight.composition, "DRUMS").size() == notesOf(*felt.composition, "DRUMS").size());
    DF_CHECK(notesOf(*straight.composition, "BASS") == notesOf(*felt.composition, "BASS"));
    DF_CHECK(straight.composition->metadata.count("mgl.drum_feel") == 0 && felt.composition->metadata.at("mgl.drum_feel") == "60");
    std::printf("drum_feel_check: OK\n");
    return 0;
}
