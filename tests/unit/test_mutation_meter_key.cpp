// MG-1507: the variation operators follow the metre of the bar and the key at the place they write to. The expected
// notes are written out by hand here; no product function computes them.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>
#include <string>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/mutation_catalog.h"

using namespace mg;
using namespace mg::evo;

namespace {

constexpr Tick kEighth = 240;  // at 480 ticks per quarter
const std::set<int> kCMajor = {0, 2, 4, 5, 7, 9, 11};
const std::set<int> kAMajor = {9, 11, 1, 2, 4, 6, 8};

Note note(Composition& c, Tick start, Tick duration, int pitch, int velocity = 80) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

Track lead(Composition& c) {
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    t.program = 81;
    return t;
}

// One bar of 6/8 with six eighths.
Composition sixEight() {
    Composition c;
    c.timeMap.setMeter(0, 6, 8);
    c.sections = {{"verse", "verse", 0, 1, 0.5, 0.5, false}};
    Track t = lead(c);
    for (int i = 0; i < 6; ++i) t.notes.push_back(note(c, i * kEighth, kEighth, 60 + i));
    c.tracks.push_back(t);
    return c;
}

// One bar of any metre, filled with eighths.
Composition eighthsIn(int numerator, int denominator) {
    Composition c;
    c.timeMap.setMeter(0, numerator, denominator);
    c.sections = {{"verse", "verse", 0, 1, 0.5, 0.5, false}};
    Track t = lead(c);
    for (int i = 0; i < numerator * 8 / denominator; ++i) t.notes.push_back(note(c, i * kEighth, kEighth, 60 + i));
    c.tracks.push_back(t);
    return c;
}

// Eight bars of 4/4: C major, then A major from bar 5 on. Every bar has the notes C E G C and a whole-bar C chord.
Composition keyChange() {
    Composition c;
    c.key = {0, "major"};
    c.keyChanges = {{4, {9, "major"}}};
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}};
    Track t = lead(c);
    const int pitches[] = {60, 64, 67, 72};
    for (int bar = 0; bar < 8; ++bar)
        for (int q = 0; q < 4; ++q) t.notes.push_back(note(c, bar * 1920 + q * 480, 480, pitches[q]));
    c.tracks.push_back(t);
    for (int bar = 0; bar < 8; ++bar) {
        ChordEvent e;
        e.start = bar * 1920;
        e.duration = 1920;
        // C and G in C major, A and E in A major
        const bool second = bar % 2 == 1, inA = bar >= 4;
        e.root = inA ? (second ? 4 : 9) : (second ? 7 : 0);
        e.symbol = inA ? (second ? "E" : "A") : (second ? "G" : "C");
        e.roman = second ? "V" : "I";
        e.pitchClasses = {e.root, (e.root + 4) % 12, (e.root + 7) % 12};
        c.chords.push_back(e);
    }
    return c;
}

MutationReport apply(Composition& c, const char* op, int startBar, int bars, std::uint64_t seed = 1) {
    MutationTarget target;
    target.track = std::string(op).rfind("harmony.", 0) == 0 ? -1 : 0;
    target.startBar = startBar;
    target.bars = bars;
    RandomStream rng(seed);
    const auto report = applyMutation(c, op, target, rng);
    if (!report.ok()) QTest::qFail((std::string(op) + ": " + report.error().message).c_str(), __FILE__, __LINE__);
    return report.ok() ? report.value() : MutationReport{};
}

std::string errorOf(Composition c, const char* op) {
    MutationTarget target;
    target.track = 0;
    RandomStream rng(1);
    const auto report = applyMutation(c, op, target, rng);
    return report.ok() ? "applied" : report.error().code;
}

bool changed(const MutationReport& r, StableId id) {
    return std::find(r.changedNotes.begin(), r.changedNotes.end(), id) != r.changedNotes.end() ||
           std::find(r.addedNotes.begin(), r.addedNotes.end(), id) != r.addedNotes.end();
}

}  // namespace

class TestMutationMeterKey : public QObject {
    Q_OBJECT
private slots:
    // ---- metre ----
    void accentsFallOnBeatsOneAndFourOfSixEight() {
        Composition c = sixEight();
        QVERIFY(!hasErrors(validateComposition(c)));
        apply(c, "expression.articulation_accent_beats", 0, 1);
        for (int i = 0; i < 6; ++i)
            QCOMPARE(c.tracks[0].notes[static_cast<std::size_t>(i)].articulation == Articulation::Accent, i == 0 || i == 3);
    }
    void ghostNotesAreTheOthersOfSixEight() {
        Composition c = sixEight();
        apply(c, "expression.ghost_offbeats", 0, 1);
        for (int i = 0; i < 6; ++i)
            QCOMPARE(c.tracks[0].notes[static_cast<std::size_t>(i)].velocity, i == 0 || i == 3 ? 80 : 40);
    }
    void syncopationMovesBeatFourOneEighth() {
        // Beat 1 cannot move out of the region, so beat 4 is the only choice for every seed.
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            Composition c = sixEight();
            const StableId fourth = c.tracks[0].notes[3].id;
            apply(c, "rhythm.syncopate", 0, 1, seed);
            for (const Note& n : c.tracks[0].notes)
                if (n.id == fourth) {
                    QCOMPARE(n.start, 2 * kEighth);
                    QCOMPARE(n.duration, 2 * kEighth);
                }
        }
    }
    void swingLeavesSixEightAlone() {
        QCOMPARE(errorOf(sixEight(), "rhythm.swing_eighths"), std::string("mutation.not_applicable"));
    }
    void swingLeavesEveryMetreOfEighthsAlone_data() {
        QTest::addColumn<int>("numerator");
        for (int numerator : {3, 5, 7}) QTest::newRow((std::to_string(numerator) + "/8").c_str()) << numerator;
    }
    void swingLeavesEveryMetreOfEighthsAlone() {
        QFETCH(int, numerator);
        QCOMPARE(errorOf(eighthsIn(numerator, 8), "rhythm.swing_eighths"), std::string("mutation.not_applicable"));
    }
    void accentsFallOnTheTwoHalvesOfTwoTwo() {
        Composition c = eighthsIn(2, 2);
        QCOMPARE(c.tracks[0].notes.size(), std::size_t(8));
        apply(c, "expression.articulation_accent_beats", 0, 1);
        for (int i = 0; i < 8; ++i)
            QCOMPARE(c.tracks[0].notes[static_cast<std::size_t>(i)].articulation == Articulation::Accent, i == 0 || i == 4);
    }
    void everyEighthIsABeatOfFiveEight() {
        Composition c = eighthsIn(5, 8);
        apply(c, "expression.articulation_accent_beats", 0, 1);
        for (const Note& n : c.tracks[0].notes) QVERIFY(n.articulation == Articulation::Accent);
    }
    void syncopationMovesTheSecondHalfOfTwoTwoOneQuarter() {
        // Beat 1 cannot move out of the region, so beat 2 (the fifth eighth) is the only choice for every seed.
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            Composition c = eighthsIn(2, 2);
            const StableId second = c.tracks[0].notes[4].id;
            apply(c, "rhythm.syncopate", 0, 1, seed);
            for (const Note& n : c.tracks[0].notes)
                if (n.id == second) {
                    QCOMPARE(n.start, 2 * kEighth);
                    QCOMPARE(n.duration, 3 * kEighth);
                }
        }
    }
    void beatsAreCountedFromTheBarStart() {
        // 7/8, then 4/4: the second bar starts between two quarters counted from the start of the song.
        Composition c;
        c.timeMap.setMeter(0, 7, 8);
        c.timeMap.setMeter(1, 4, 4);
        c.sections = {{"verse", "verse", 0, 2, 0.5, 0.5, false}};
        Track t = lead(c);
        const Tick bar2 = 7 * kEighth;
        for (int i = 0; i < 8; ++i) t.notes.push_back(note(c, bar2 + i * kEighth, kEighth, 60 + i));
        c.tracks.push_back(t);
        Composition swung = c;
        apply(c, "expression.articulation_accent_beats", 1, 1);
        for (int i = 0; i < 8; ++i)
            QCOMPARE(c.tracks[0].notes[static_cast<std::size_t>(i)].articulation == Articulation::Accent, i % 2 == 0);
        apply(swung, "rhythm.swing_eighths", 1, 1);
        QCOMPARE(swung.tracks[0].notes[1].start, bar2 + kEighth + 80);
        QCOMPARE(swung.tracks[0].notes[2].start, bar2 + 2 * kEighth);
    }

    // ---- key ----
    void scaleOperatorsWriteInTheNewKey() {
        const char* ops[] = {"motif.transpose_diatonic", "motif.contour_expand", "motif.contour_compress", "motif.step_one_note",
                             "motif.snap_to_scale", "motif.neighbor_embellish", "motif.passing_tone", "motif.sequence",
                             "arrangement.harmonize_third"};
        for (const char* op : ops)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                Composition c = keyChange();
                const MutationReport r = apply(c, op, 4, 4, seed);
                int written = 0;
                for (const Note& n : c.tracks[0].notes) {
                    if (!changed(r, n.id)) continue;
                    // The note that only got shorter for a new neighbour keeps its old pitch.
                    const bool onlyShorter = n.duration == 240 && n.start % 480 == 0;
                    if (onlyShorter) continue;
                    ++written;
                    QVERIFY2(kAMajor.count(n.pitch % 12), op);
                }
                QVERIFY2(written > 0, op);
            }
    }
    void aRegionAcrossTheChangeUsesBothKeys() {
        Composition c = keyChange();
        apply(c, "arrangement.harmonize_third", 3, 2);
        int before = 0, after = 0;
        for (const Note& n : c.tracks[0].notes) {
            if (n.id <= keyChange().tracks[0].notes.back().id) continue;  // a note of the song, not a new one
            const bool inA = n.start >= 4 * 1920;
            QVERIFY((inA ? kAMajor : kCMajor).count(n.pitch % 12));
            ++(inA ? after : before);
        }
        QCOMPARE(before, 4);
        QCOMPARE(after, 4);
    }
    void chordOperatorsNameTheChordInTheNewKey() {
        Composition c = keyChange();
        const MutationReport r = apply(c, "harmony.relative_swap", 4, 1);  // A in A major -> F#m, its sixth degree
        QCOMPARE(r.changedChords.size(), std::size_t(1));
        QCOMPARE(c.chords[4].root, 6);
        QCOMPARE(c.chords[4].symbol, std::string("F#m"));
        QCOMPARE(c.chords[4].roman, std::string("vi"));
        QCOMPARE(std::set<int>(c.chords[4].pitchClasses.begin(), c.chords[4].pitchClasses.end()), (std::set<int>{6, 9, 1}));
    }
    void aSubstituteIsAChordOfTheNewKey() {
        // I of A major becomes vi or iii of A major, never of C major.
        for (std::uint64_t seed = 1; seed <= 10; ++seed) {
            Composition c = keyChange();
            const MutationReport r = apply(c, "harmony.substitute", 4, 1, seed);
            QCOMPARE(r.changedChords.size(), std::size_t(1));
            const ChordEvent& e = c.chords[4];
            const std::set<int> pcs(e.pitchClasses.begin(), e.pitchClasses.end());
            const bool sixth = e.root == 6 && e.symbol == "F#m" && e.roman == "vi" && pcs == std::set<int>{6, 9, 1};
            const bool third = e.root == 1 && e.symbol == "C#m" && e.roman == "iii" && pcs == std::set<int>{1, 4, 8};
            QVERIFY2(sixth || third, (e.symbol + " " + e.roman).c_str());
        }
    }
    void anAddedSeventhIsTheSeventhOfTheNewKey() {
        Composition c = keyChange();
        apply(c, "harmony.add_seventh", 4, 1);  // A C# E gets G#, not the G of C major
        QCOMPARE(c.chords[4].root, 9);
        QCOMPARE(c.chords[4].symbol, std::string("Amaj7"));
        QCOMPARE(c.chords[4].roman, std::string("Imaj7"));
        QCOMPARE(std::set<int>(c.chords[4].pitchClasses.begin(), c.chords[4].pitchClasses.end()), (std::set<int>{9, 1, 4, 8}));
        apply(c, "harmony.add_seventh", 5, 1);  // E G# B gets D
        QCOMPARE(c.chords[5].symbol, std::string("E7"));
        QCOMPARE(c.chords[5].roman, std::string("V7"));
        QCOMPARE(std::set<int>(c.chords[5].pitchClasses.begin(), c.chords[5].pitchClasses.end()), (std::set<int>{4, 8, 11, 2}));
    }
    void aPhraseCopiedOverTheChangeFitsTheNewKey() {
        Composition c = keyChange();
        const MutationReport r = apply(c, "motif.sequence", 3, 2);  // bar 4 is copied into bar 5
        QCOMPARE(r.addedNotes.size(), std::size_t(4));
        for (const Note& n : c.tracks[0].notes)
            if (changed(r, n.id)) QVERIFY(n.start >= 4 * 1920 && kAMajor.count(n.pitch % 12));
    }
    void aChordMovedOverTheChangeGetsANewNumeral() {
        Composition c = keyChange();
        apply(c, "harmony.repeat_previous", 4, 1);  // bar 5 takes the G of bar 4
        QCOMPARE(c.chords[4].root, 7);
        QCOMPARE(c.chords[4].symbol, std::string("G"));
        QCOMPARE(c.chords[4].roman, std::string("bVII"));
    }
    void tonicPedalFollowsTheKey() {
        Composition c = keyChange();
        const MutationReport r = apply(c, "arrangement.pedal_tonic", 2, 4);
        QCOMPARE(r.addedNotes.size(), std::size_t(4));
        for (const Note& n : c.tracks[0].notes)
            if (changed(r, n.id)) QCOMPARE(n.pitch % 12, n.start < 4 * 1920 ? 0 : 9);
    }
    void everyKeyOfTheRegionNeedsSevenSteps() {
        Composition c = keyChange();
        c.keyChanges[0].key.scale = "major_pentatonic";
        QCOMPARE(errorOf(c, "motif.transpose_diatonic"), std::string("mutation.not_applicable"));
        MutationTarget firstKey;
        firstKey.track = 0;
        firstKey.bars = 4;
        RandomStream rng(1);
        QVERIFY(applyMutation(c, "motif.transpose_diatonic", firstKey, rng).ok());
    }
    void ofTwoChangesInOneBarTheLaterCounts() {
        Composition c = keyChange();
        c.keyChanges = {{4, {3, "major"}}, {4, {9, "major"}}};
        const MutationReport r = apply(c, "arrangement.pedal_tonic", 4, 1);
        for (const Note& n : c.tracks[0].notes)
            if (changed(r, n.id)) QCOMPARE(n.pitch % 12, 9);
    }

    // ---- songs that worked before ----
    void theSameKeyWrittenAgainChangesNothing() {
        Composition once = keyChange();
        once.keyChanges.clear();
        Composition twice = once;
        twice.keyChanges = {{4, once.key}};
        for (const auto& op : mutationCatalog())
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                Composition a = once, b = twice;
                RandomStream ra(seed), rb(seed);
                const auto ra1 = applyMutation(a, op.id, {}, ra);
                const auto rb1 = applyMutation(b, op.id, {}, rb);
                QCOMPARE(ra1.ok(), rb1.ok());
                b.keyChanges.clear();
                QVERIFY2(toJson(a).dump() == toJson(b).dump(), op.id.c_str());
            }
    }
};

MG_QTEST_GUILESS_MAIN(test_mutation_meter_key, TestMutationMeterKey)
#include "test_mutation_meter_key.moc"
