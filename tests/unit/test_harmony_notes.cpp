// MG-3320: the chord map judged from the rendered notes only, with every non-chord tone located (analysis/harmony_notes.h).
// Planted songs: the notes play A minor in every bar while the declared chords say C major; one B on beat 3 of bar 2 in the
// lead; a drum track whose notes are never judged.
#include "mg_test_main.h"
#include <QtTest>

#include <string>

#include "midigenesis/analysis/harmony_notes.h"
#include "midigenesis/analysis/import_estimate.h"

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr int kBars = 4;

Note note(Tick start, Tick dur, int pitch) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    return n;
}

ChordEvent chord(Tick start, Tick dur, const char* symbol, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = dur;
    c.symbol = symbol;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}

// A minor held in the pad, A4 on every beat in the lead (B4 on beat 3 of bar 2 when `plantB`), a kick and a snare on channel 10;
// every bar declared as C major.
Composition planted(bool plantB = true) {
    Composition s;
    const Tick bar = s.timeMap.ticksPerBar(0), beat = s.timeMap.ticksPerBeat(0);
    Track pad;
    pad.name = "pad";
    pad.role = TrackRole::Pad;
    pad.channel = 1;
    Track lead;
    lead.name = "lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    Track drums;
    drums.name = "drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    for (int b = 0; b < kBars; ++b) {
        const Tick t0 = b * bar;
        for (int p : {57, 60, 64}) pad.notes.push_back(note(t0, bar, p));
        for (int k = 0; k < 4; ++k) lead.notes.push_back(note(t0 + k * beat, beat / 2, (plantB && b == 1 && k == 2) ? 71 : 69));
        drums.notes.push_back(note(t0, beat / 2, 36));
        drums.notes.push_back(note(t0 + beat, beat / 2, 38));
        s.chords.push_back(chord(t0, bar, "C", 0, {0, 4, 7}));
    }
    s.tracks = {pad, lead, drums};
    return s;
}

HarmonyMap mapOf(const Composition& s) {
    auto m = harmonyFromNotes(s);
    if (!m.ok()) qFatal("%s", m.error().message.c_str());
    return m.value();
}

std::string heardPart(const HarmonyMap& m) {
    Json j = harmonyMapJson(m);
    std::string out;
    for (const auto& b : j["bars"].asArray()) out += b["heard"].dump() + b["sounding"].dump() + ";";
    return out + j["non_chord_tones"].dump();
}

}  // namespace

class TestHarmonyNotes : public QObject {
    Q_OBJECT
private slots:
    // US1 scenario 1 and SC-001: the heard chord is A minor in every bar and every bar differs from the declared C.
    void notesNotDeclarationsDecide() {
        const HarmonyMap m = mapOf(planted());
        QCOMPARE(int(m.bars.size()), kBars);
        for (const BarHarmony& r : m.bars) {
            QVERIFY2(r.heard.has_value(), ("bar " + std::to_string(r.bar)).c_str());
            QCOMPARE(r.heard->root, 9);
            QVERIFY(r.declared.has_value());
            QCOMPARE(r.declared->symbol, std::string("C"));
            QCOMPARE(r.agreement, std::string("differ"));
        }
        QCOMPARE(m.differ, kBars);
        QCOMPARE(m.heard, kBars);
        QCOMPARE(m.agree, 0);
    }

    // US1 scenario 2 and SC-002: changing or removing the declared chords changes no heard chord and no non-chord tone.
    void declaredChordsNeverRead() {
        const Composition base = planted();
        const std::string heard = heardPart(mapOf(base));
        Composition g = base;
        for (auto& c : g.chords) c = chord(c.start, c.duration, "G", 7, {7, 11, 2});
        Composition none = base;
        none.chords.clear();
        QCOMPARE(heardPart(mapOf(g)), heard);
        const HarmonyMap n = mapOf(none);
        QCOMPARE(heardPart(n), heard);
        for (const BarHarmony& r : n.bars) {
            QVERIFY(!r.declared.has_value());
            QCOMPARE(r.agreement, std::string("unknown"));
        }
    }

    // US1 scenario 3: a declared chord equal to the heard one agrees.
    void agreeingBar() {
        Composition s = planted();
        const HarmonyMap first = mapOf(s);
        ChordEvent same = *first.bars[0].heard;
        same.start = s.chords[0].start;
        same.duration = s.chords[0].duration;
        s.chords[0] = same;
        const HarmonyMap m = mapOf(s);
        QCOMPARE(m.bars[0].agreement, std::string("agree"));
        QCOMPARE(m.agree, 1);
        QCOMPARE(m.differ, kBars - 1);
    }

    // US2 and SC-003: the planted B is the only non-chord tone, at lead, bar 2, beat 3; the drums (C and D) are never judged.
    void plantedNonChordTone() {
        const HarmonyMap m = mapOf(planted());
        QCOMPARE(int(m.nonChordTones.size()), 1);
        const NonChordTone& t = m.nonChordTones.front();
        QCOMPARE(t.track, std::string("lead"));
        QCOMPARE(t.trackIndex, 1);
        QCOMPARE(t.bar, 2);
        QCOMPARE(t.beat, 3);
        QCOMPARE(t.offset, Tick(0));
        QCOMPARE(t.pitch, 71);
        QVERIFY(mapOf(planted(false)).nonChordTones.empty());  // without the plant, nothing is listed
    }

    // US1 scenario 4 and US2 scenario 2: a bar where only drums sound has no heard chord and lists nothing.
    void drumsOnlyBar() {
        Composition s = planted(false);
        const Tick bar = s.timeMap.ticksPerBar(0);
        for (std::size_t i = 0; i < 2; ++i)  // pad and lead; the drums still sound in bar 3
            std::erase_if(s.tracks[i].notes, [&](const Note& n) { return n.start >= 2 * bar && n.start < 3 * bar; });
        const HarmonyMap m = mapOf(s);
        QCOMPARE(int(m.bars.size()), kBars);
        QVERIFY(!m.bars[2].heard.has_value());
        QCOMPARE(m.bars[2].agreement, std::string("unknown"));
        QVERIFY(m.bars[2].sounding.empty());
        QVERIFY(m.nonChordTones.empty());
    }

    // Clarification 2026-12-21: a bar whose only pitched notes are one pitch class has no heard chord, and its notes are not
    // listed as non-chord tones (there are no chord tones to compare with).
    void noChordBarListsNone() {
        Composition s = planted(false);
        const Tick bar = s.timeMap.ticksPerBar(0);
        std::erase_if(s.tracks[0].notes, [&](const Note& n) { return n.start >= 2 * bar && n.start < 3 * bar; });
        const HarmonyMap m = mapOf(s);
        QVERIFY(!m.bars[2].heard.has_value());
        QCOMPARE(m.bars[2].agreement, std::string("unknown"));
        QCOMPARE(m.bars[2].sounding, std::vector<int>{9});
        QVERIFY(m.nonChordTones.empty());
    }

    // Edge cases: an empty song gives an empty map; an over-long song is refused.
    void emptyAndTooLong() {
        Composition e;
        const HarmonyMap m = mapOf(e);
        QVERIFY(m.bars.empty());
        QCOMPARE(harmonyMapJson(m)["counts"]["bars"].asInt(), std::int64_t(0));
        Composition l = planted(false);
        l.tracks[0].notes.push_back(note(l.timeMap.barToTick(kEstimateMaxBars), 10, 60));
        auto r = harmonyFromNotes(l);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("theory.harmony_notes.too_long"));
    }

    // US3: the JSON form names the schema and is byte-identical on a second call; the text form names the plant.
    void jsonFormIsDeterministic() {
        const Json a = harmonyMapJson(mapOf(planted()));
        QCOMPARE(a["schema"].asString(), std::string("mg.studio.harmony_notes/1"));
        QCOMPARE(a.dump(), harmonyMapJson(mapOf(planted())).dump());
        QCOMPARE(a["counts"]["non_chord_tones"].asInt(), std::int64_t(1));
        QCOMPARE(a["bars"].asArray()[0]["declared"]["symbol"].asString(), std::string("C"));
        QVERIFY(harmonyMapText(mapOf(planted())).find("non-chord tone: lead bar 2 beat 3 +0 pitch 71") != std::string::npos);
    }
};

MG_QTEST_GUILESS_MAIN(test_harmony_notes, TestHarmonyNotes)
#include "test_harmony_notes.moc"
