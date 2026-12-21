// MG-1469 core.harmony.harmonize_melody: a chord track written under a given melody.
//   1. a C major melody of 8 bars whose strong-beat notes outline changing harmony: at least 80% of its strong-beat
//      notes are chord tones of the chord sounding there, the progression is not one fixed I-IV-V loop and uses at
//      least 3 chords, and it ends on the grammar's final chord;
//   2. a different melody gives a different progression (the chords follow the melody); the same melody twice gives
//      the same chords (no random draws);
//   3. a bar whose two strong notes no single chord holds is split in two halves; with splitBars off it is not;
//   4. A minor: the share holds with the minor grammar;
//   5. the chord track: every note inside the register and a chord tone of its chord, one note per pitch class;
//      the share of 1 holds when it is read from the chord track's notes, and a fixed I-IV-V loop does not reach it;
//   6. refusals: bad span, unknown scale, unknown grammar.
// Lead second read 2026-12-13 01:02:
//   7. played timing: the melody of 1 with every note 20 ticks late has no strong-beat note at tolerance 0 (share 0,
//      "none found") and all 16 at tolerance 60, with the same chords as 1;
//   8. a melody that enters late (bars 3-6 of 10) and ends early: melodyBarRange gives bars 3-6 (a note 20 ticks before
//      bar 3 counts for bar 3 at tolerance 60); merged into one chord per bar over 10 bars, every chord outside bars
//      3-6 stays, a chord crossing bar 7 keeps its part from bar 7, a protected span (bar 4) keeps its chord, and the
//      added chords lie in bars 3-6 outside bar 4.
// Usage: harmonize_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/harmonize.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
// One bar per entry: pitches on beats 1, 2, 3, 4 (quarter notes) of a 4/4 bar.
std::vector<Note> melodyOf(const std::vector<std::vector<int>>& bars) {
    std::vector<Note> v;
    for (std::size_t b = 0; b < bars.size(); ++b)
        for (std::size_t q = 0; q < bars[b].size(); ++q) v.push_back(Note{0, static_cast<Tick>(b * 1920 + q * 480), 440, bars[b][q], 90});
    return v;
}
// Share of the notes on beats 1 and 3 (4/4) that the chord track itself plays at that time, read from its notes.
double sharePlayed(const std::vector<Note>& melody, const std::vector<Note>& chordTrack) {
    int strong = 0, held = 0;
    for (const auto& m : melody) {
        if (m.start % 960 != 0) continue;
        ++strong;
        held += std::any_of(chordTrack.begin(), chordTrack.end(), [&](const Note& c) { return c.start <= m.start && m.start < c.end() && c.pitch % 12 == m.pitch % 12; }) ? 1 : 0;
    }
    return strong ? static_cast<double>(held) / strong : 0.0;
}
}  // namespace

MG_TEST_MAIN(harmonize_check) {
    TimeMap tm(480);
    const KeySignature cMajor{0, "major"};
    // 1. C E G E | A C E C | F A C A | D F A F | G B D B | E G B G | F A D F | C E G C
    const auto mel = melodyOf({{72, 76, 79, 76}, {69, 72, 76, 72}, {65, 69, 72, 69}, {62, 65, 69, 65},
                               {67, 71, 74, 71}, {64, 67, 71, 67}, {65, 69, 62, 65}, {72, 76, 79, 72}});
    HarmonizeReport rep;
    auto ch = harmonizeMelody(mel, tm, cMajor, 0, 8, {}, &rep);
    CHECK(ch.ok());
    CHECK(rep.strongNotes == 16);
    if (rep.strongShare < 0.8) std::fprintf(stderr, "share %.2f\n", rep.strongShare);
    CHECK(5 * rep.strongChordTones >= 4 * rep.strongNotes);
    CHECK(rep.distinctChords >= 3);
    const std::vector<std::string> loop{"I", "IV", "V", "I", "IV", "V", "I", "IV"};
    CHECK(rep.romans != loop);
    CHECK(rep.romans.back() == "I");
    for (const auto& c : ch.value()) CHECK(c.duration > 0 && !c.pitchClasses.empty() && !c.symbol.empty());
    // 2. another melody, other chords; the same melody, the same chords
    const auto other = melodyOf({{67, 71, 74, 71}, {72, 76, 79, 76}, {62, 65, 69, 65}, {67, 71, 74, 67},
                                 {69, 72, 76, 72}, {65, 69, 72, 69}, {67, 71, 74, 71}, {72, 76, 79, 72}});
    HarmonizeReport rep2;
    auto ch2 = harmonizeMelody(other, tm, cMajor, 0, 8, {}, &rep2);
    CHECK(ch2.ok() && rep2.romans != rep.romans);
    auto again = harmonizeMelody(mel, tm, cMajor, 0, 8);
    CHECK(again.ok() && again.value() == ch.value());
    // 3. a bar with C on beat 1 and B on beat 3: no triad of the vocabulary holds both, so the bar is split
    const auto clash = melodyOf({{72, 74, 71, 74}});
    HarmonizeReport r3, r3n;
    CHECK(harmonizeMelody(clash, tm, cMajor, 0, 1, {}, &r3).ok() && r3.spans == 2 && r3.strongChordTones == 2);
    HarmonizeOptions noSplit;
    noSplit.splitBars = false;
    CHECK(harmonizeMelody(clash, tm, cMajor, 0, 1, noSplit, &r3n).ok() && r3n.spans == 1);
    // 4. A minor
    const KeySignature aMinor{9, "minor"};
    const auto minorMel = melodyOf({{69, 72, 76, 72}, {65, 69, 72, 69}, {64, 68, 71, 68}, {69, 72, 76, 69}});
    HarmonizeReport r4;
    CHECK(harmonizeMelody(minorMel, tm, aMinor, 0, 4, {}, &r4).ok());
    CHECK(5 * r4.strongChordTones >= 4 * r4.strongNotes);
    // 5. chord track
    const auto notes = chordTrackNotes(ch.value(), 48, 67);
    CHECK(!notes.empty());
    for (const auto& c : ch.value()) {
        std::vector<int> pcs;
        for (const auto& n : notes)
            if (n.start == c.start) {
                CHECK(n.pitch >= 48 && n.pitch <= 67 && n.duration == c.duration);
                CHECK(std::find(c.pitchClasses.begin(), c.pitchClasses.end(), theory::pc(n.pitch)) != c.pitchClasses.end());
                CHECK(std::find(pcs.begin(), pcs.end(), theory::pc(n.pitch)) == pcs.end());
                pcs.push_back(theory::pc(n.pitch));
            }
        CHECK(pcs.size() == c.pitchClasses.size());
    }
    // 5b. the share read from the chord track's notes; planted failure: a fixed I-IV-V loop under the same melody
    CHECK(sharePlayed(mel, notes) >= 0.8);
    const int loopChords[3][3] = {{0, 4, 7}, {5, 9, 0}, {7, 11, 2}};
    std::vector<Note> fixedLoop;
    for (int b = 0; b < 8; ++b)
        for (int pc : loopChords[b % 3]) fixedLoop.push_back(Note{0, static_cast<Tick>(b) * 1920, 1920, 48 + pc, 72});
    std::printf("strong-beat share %.2f, a fixed I-IV-V loop %.2f\n", sharePlayed(mel, notes), sharePlayed(mel, fixedLoop));
    CHECK(sharePlayed(mel, fixedLoop) < 0.8);
    // 6. refusals
    CHECK(harmonizeMelody(mel, tm, cMajor, 0, 0).error().code == "harmonize.bad_span");
    CHECK(harmonizeMelody(mel, tm, KeySignature{0, "no-such-scale"}, 0, 8).error().code == "harmonize.bad_key");
    HarmonizeOptions bad;
    bad.grammar = "polka";
    CHECK(harmonizeMelody(mel, tm, cMajor, 0, 8, bad).error().code == "harmonize.bad_grammar");
    // 7. played timing
    std::vector<Note> late = mel;
    for (auto& n : late) n.start += 20;
    HarmonizeReport r7a, r7b;
    CHECK(harmonizeMelody(late, tm, cMajor, 0, 8, {}, &r7a).ok() && r7a.strongNotes == 0 && r7a.strongShare == 0.0);
    HarmonizeOptions tol;
    tol.strongTolerance = 60;
    auto ch7 = harmonizeMelody(late, tm, cMajor, 0, 8, tol, &r7b);
    CHECK(ch7.ok() && r7b.strongNotes == 16 && r7b.romans == rep.romans);
    CHECK(strongBeatNear(tm, 1900, 60) == std::optional<Tick>(1920) && !strongBeatNear(tm, 1800, 60).has_value());
    // 8. late entry, early end, merge
    std::vector<Note> mid;
    for (const auto& n : mel)
        if (n.start < 4 * 1920) mid.push_back(Note{0, n.start + 3 * 1920, n.duration, n.pitch, n.velocity});
    mid.front().start -= 20;  // a pickup 20 ticks before bar 4 (0-based 3)
    CHECK(melodyBarRange(mid, tm, 60) == (std::pair<int, int>{3, 6}));
    CHECK(melodyBarRange({}, tm, 60).second == -1);
    std::vector<ChordEvent> existing;
    for (int b = 0; b < 10; ++b) {
        ChordEvent c;
        c.start = b * 1920;
        c.duration = 1920;
        c.symbol = "old" + std::to_string(b);
        c.pitchClasses = {0, 4, 7};
        existing.push_back(c);
    }
    existing[6].duration = 2 * 1920;  // bar 7 (0-based 6) chord held into bar 8: crosses the end of the range
    existing.erase(existing.begin() + 7);
    auto gen8 = harmonizeMelody(mid, tm, cMajor, 3, 4, tol);
    CHECK(gen8.ok());
    const auto merged = mergeHarmonizedChords(existing, gen8.value(), 3 * 1920, 7 * 1920, {{4 * 1920, 5 * 1920}});
    auto findSym = [&](const std::string& sym, Tick start, Tick dur) {
        return std::count_if(merged.chords.begin(), merged.chords.end(), [&](const ChordEvent& c) { return c.symbol == sym && c.start == start && c.duration == dur; }) == 1;
    };
    for (int b : {0, 1, 2, 8, 9}) CHECK(findSym("old" + std::to_string(b), b * 1920, 1920));
    CHECK(findSym("old4", 4 * 1920, 1920));           // protected
    CHECK(findSym("old6", 7 * 1920, 1920));           // the part after the range
    CHECK(!findSym("old3", 3 * 1920, 1920) && !findSym("old5", 5 * 1920, 1920));
    CHECK(merged.replaced == 3);                       // old3, old5 and old6 (in part)
    for (const auto& c : merged.added) CHECK(c.start >= 3 * 1920 && c.start + c.duration <= 7 * 1920 && (c.start >= 5 * 1920 || c.start + c.duration <= 4 * 1920));
    for (std::size_t i = 1; i < merged.chords.size(); ++i) CHECK(merged.chords[i - 1].start + merged.chords[i - 1].duration <= merged.chords[i].start);
    std::printf("harmonize_check: OK\n");
    return 0;
}
