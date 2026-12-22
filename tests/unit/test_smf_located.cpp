// MG-3334: MIDI differences and export losses located by bar and beat with a diagnostic id (midi/smf_located.h), and the
// shape of the score import's not-read list (met by MG-1603/MG-2117; also proved by core.musicxml_import_foreign and
// cli.score_check). Planted documents and songs only.
#include "mg_test_main.h"
#include <QtTest>
#include <tuple>

#include <string>

#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/smf_located.h"

using namespace mg;
namespace md = mg::midi::doc;

namespace {

md::Event on(std::int64_t t, int pitch, int vel, int ch = 0) {
    md::Event e;
    e.tick = t;
    e.kind = md::Kind::On;
    e.a = ch;
    e.b = pitch;
    e.c = vel;
    return e;
}
md::Event off(std::int64_t t, int pitch, int ch = 0) {
    md::Event e;
    e.tick = t;
    e.kind = md::Kind::Off;
    e.a = ch;
    e.b = pitch;
    return e;
}
md::Event metre(std::int64_t t, int num, int den) {
    md::Event e;
    e.tick = t;
    e.kind = md::Kind::Metre;
    e.a = num;
    e.b = den;
    return e;
}

struct N {
    std::int64_t start, dur;
    int pitch, vel;
};
md::Doc docOf(const std::vector<N>& notes, int ppq = 480, std::vector<md::Event> conductor = {}) {
    md::Doc d;
    d.ppq = ppq;
    md::Track c;
    c.name = "conductor";
    c.events = std::move(conductor);
    md::Track t;
    t.name = "lead";
    for (const N& n : notes) {
        t.events.push_back(on(n.start, n.pitch, n.vel));
        t.events.push_back(off(n.start + n.dur, n.pitch));
    }
    std::stable_sort(t.events.begin(), t.events.end(), [](const md::Event& x, const md::Event& y) { return x.tick < y.tick; });
    d.tracks = {c, t};
    return d;
}

constexpr std::int64_t kBeat = 480, kBar = 4 * kBeat;

// a: notes on beats 1..4 of bar 1 and bar 2. b: bar 2 beat 3 lost, an added note at bar 1 beat 2 + 240, bar 1 beat 3
// another length, bar 1 beat 4 another velocity.
std::vector<N> base() {
    std::vector<N> v;
    for (int b = 0; b < 2; ++b)
        for (int k = 0; k < 4; ++k) v.push_back({b * kBar + k * kBeat, kBeat / 2, 60 + k, 90});
    return v;
}

const md::NoteEvent* find(const std::vector<md::NoteEvent>& e, const std::string& id) {
    for (const auto& x : e)
        if (x.id == id) return &x;
    return nullptr;
}

Composition overlapSong() {
    Composition s;
    Track t;
    t.name = "keys";
    t.role = TrackRole::Piano;
    t.channel = 0;
    Note a;
    a.id = 1;
    a.start = kBar + kBeat;  // bar 2 beat 2
    a.duration = kBeat * 2;
    a.pitch = 64;
    Note b = a;
    b.id = 2;
    b.start = kBar + 2 * kBeat;  // the same key one beat later, while the first still sounds
    s.tracks = {t};
    s.tracks[0].notes = {a, b};
    s.nextId = 3;
    return s;
}

}  // namespace

class TestSmfLocated : public QObject {
    Q_OBJECT
private slots:
    // US1 and SC-001: four planted differences, four located events with their ids.
    void plantedDifferencesAreLocated() {
        const md::Doc a = docOf(base());
        std::vector<N> nb = base();
        nb.erase(nb.begin() + 6);                    // bar 2 beat 3 lost
        nb.push_back({kBeat + 240, 100, 72, 90});    // added at bar 1 beat 2 +240
        nb[2].dur = kBeat;                           // bar 1 beat 3 longer
        nb[3].vel = 50;                              // bar 1 beat 4 softer
        const auto e = md::noteEvents(a, docOf(nb));
        QCOMPARE(int(e.size()), 4);
        const auto* lost = find(e, "smf.diff.note_lost");
        QVERIFY(lost);
        QCOMPARE(lost->bar, 2);
        QCOMPARE(lost->beat, 3);
        QCOMPARE(lost->pitch, std::int64_t(62));
        QCOMPARE(lost->track, std::string("lead"));
        QVERIFY(lost->a && !lost->b);
        const auto* added = find(e, "smf.diff.note_added");
        QVERIFY(added);
        QCOMPARE(added->bar, 1);
        QCOMPARE(added->beat, 2);
        QCOMPARE(added->offset, std::int64_t(240));
        const auto* len = find(e, "smf.diff.note_length");
        QVERIFY(len);
        QCOMPARE(len->beat, 3);
        QCOMPARE(len->a->duration, kBeat / 2);
        QCOMPARE(len->b->duration, kBeat);
        const auto* vel = find(e, "smf.diff.note_velocity");
        QVERIFY(vel);
        QCOMPARE(vel->beat, 4);
        QCOMPARE(vel->b->velocity, std::int64_t(50));
        // FR-001: ordered by tick, then track name, pitch and id.
        for (std::size_t i = 1; i < e.size(); ++i)
            QVERIFY(std::tie(e[i - 1].tick, e[i - 1].track, e[i - 1].pitch, e[i - 1].id) <=
                    std::tie(e[i].tick, e[i].track, e[i].pitch, e[i].id));
        QCOMPARE(e.front().id, std::string("smf.diff.note_added"));
        QCOMPARE(e.back().id, std::string("smf.diff.note_lost"));
        const Json j = md::noteEventsJson(e);
        QCOMPARE(j.asArray().size(), std::size_t(4));
        QCOMPARE(j.asArray()[0]["id"].asString(), e[0].id);
    }

    // US1 scenario 3: identical files give no event; equal repeated notes report only the surplus.
    void identicalAndRepeated() {
        QVERIFY(md::noteEvents(docOf(base()), docOf(base())).empty());
        std::vector<N> twice = base();
        twice.push_back(twice[0]);
        twice.push_back(twice[0]);
        const auto e = md::noteEvents(docOf(twice), docOf(base()));
        QCOMPARE(int(e.size()), 2);
        for (const auto& x : e) QCOMPARE(x.id, std::string("smf.diff.note_lost"));
    }

    // US1 scenario 5: bar and beat follow file a's metre (3/4 from tick 0).
    void metreOfFileA() {
        const std::int64_t bar34 = 3 * kBeat;
        const std::int64_t t = 3 * bar34 + 2 * kBeat + 240;  // bar 4, beat 3, +240
        const md::Doc a = docOf({{t, 100, 60, 90}}, 480, {metre(0, 3, 4)});
        const auto e = md::noteEvents(a, docOf({}));
        QCOMPARE(int(e.size()), 1);
        QCOMPARE(e[0].bar, 4);
        QCOMPARE(e[0].beat, 3);
        QCOMPARE(e[0].offset, std::int64_t(240));
        // The same tick read as 4/4 (no metre) is bar 3 beat 2: the metre is not ignored.
        const auto plain = md::noteEvents(docOf({{t, 100, 60, 90}}), docOf({}));
        QCOMPARE(plain[0].bar, 3);
    }

    // Edge case: b at another PPQ is scaled to a's; a tick that does not scale exactly is marked.
    void otherPpqIsScaled() {
        const md::Doc a = docOf({{kBeat, kBeat, 60, 90}});
        QVERIFY(md::noteEvents(a, docOf({{7, 7, 60, 90}}, 7)).empty());  // one beat at PPQ 7 is one beat at 480
        const auto e = md::noteEvents(a, docOf({{1, 7, 60, 90}}, 7));     // tick 1 at PPQ 7 is 68.57 at 480
        const auto* added = find(e, "smf.diff.note_added");
        QVERIFY(added);
        QVERIFY(!added->exact);
    }

    // US2 and SC-002: the planted overlap gives one smf.overlap_shortened entry, at bar 2 beat 2, equal to the export's count.
    void plantedOverlapIsListed() {
        const Composition s = overlapSong();
        const auto risks = midi::exportRisks(s);
        midi::SmfExportReport report;
        (void)midi::compositionToSmf(s, midi::SmfExportVersion::V3, &report);
        int shortened = 0;
        for (const auto& r : risks) shortened += r.id == "smf.overlap_shortened";
        QCOMPARE(shortened, int(report.rewrites.size()));
        QCOMPARE(shortened, 1);
        const auto& r = risks.front();
        QCOMPARE(r.id, std::string("smf.overlap_shortened"));
        QCOMPARE(r.trackName, std::string("keys"));
        QCOMPARE(r.pitch, 64);
        QCOMPARE(r.bar, 2);
        QCOMPARE(r.beat, 2);
        QCOMPARE(r.from, kBar + 3 * kBeat);
        QVERIFY(r.to < r.from && r.to <= kBar + 2 * kBeat);
        QCOMPARE(r.ticksLost, r.from - r.to);
        const Json j = midi::exportRisksJson(risks);
        QCOMPARE(j["schema"].asString(), std::string("mg.smf.risks/1"));
        QCOMPARE(j["counts"]["overlap_shortened"].asInt(), std::int64_t(1));
        QVERIFY(j["text"].asString().find("smf.overlap_shortened track 1 'keys' pitch 64 bar 2 beat 2") != std::string::npos);
    }

    // US2 scenario 2: a unison double that cannot fit also restarts later (smf.overlap_moved).
    void unisonDoubleIsMoved() {
        Composition s = overlapSong();
        s.tracks[0].notes[1].start = s.tracks[0].notes[0].start;
        bool moved = false;
        for (const auto& r : midi::exportRisks(s)) moved = moved || (r.id == "smf.overlap_moved" && r.to > r.from && r.bar == 2);
        QVERIFY(moved);
    }

    // US2: a song without overlap lists none; a key the signature cannot hold is listed at its bar.
    void keysAndQuietSongs() {
        Composition s = overlapSong();
        s.tracks[0].notes[1].pitch = 67;
        QVERIFY(midi::exportRisks(s).empty());
        s.key.scale = "dorian";
        const auto risks = midi::exportRisks(s);
        QCOMPARE(int(risks.size()), 1);
        QCOMPARE(risks[0].id, std::string("smf.key_approximated"));
        QCOMPARE(risks[0].bar, 1);
    }

    // US3: what a score import did not take over carries kind, part and bar (MG-2117's not_read list): a grace note in bar 2.
    void scoreDropsCarryPlace() {
        const std::string xml =
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<score-partwise version=\"4.0\"><part-list><score-part id=\"P1\">"
            "<part-name>Lead</part-name></score-part></part-list>\n<part id=\"P1\">\n"
            "<measure number=\"1\"><attributes><divisions>1</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes>"
            "<note><pitch><step>C</step><octave>5</octave></pitch><duration>4</duration></note></measure>\n"
            "<measure number=\"2\"><note><grace/><pitch><step>D</step><octave>5</octave></pitch></note>"
            "<note><pitch><step>E</step><octave>5</octave></pitch><duration>4</duration></note></measure>\n</part></score-partwise>\n";
        const auto read = exporter::readMusicXml(xml);
        QVERIFY2(read.ok(), read.ok() ? "" : read.error().message.c_str());
        const Json j = exporter::scoreFindingsJson(read.value().notRead);
        bool found = false;
        for (const auto& e : j.asArray())
            found = found || (e["kind"].asString() == "grace_note" && e["part"].asInt() == 1 && e["bar"].asInt() == 2 && e["part_name"].asString() == "Lead");
        QVERIFY2(found, j.dump().c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_smf_located, TestSmfLocated)
#include "test_smf_located.moc"
