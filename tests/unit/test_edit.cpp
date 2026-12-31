// MG-110..MG-113 core editing semantics (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::edit;

namespace {
Composition song() { gen::ComposeRequest r; r.preset = "synthwave"; r.form = "intro:4,verse:8,chorus:8,outro:4"; r.seed = 33; return gen::composeSong(r).value(); }
const Track* byRole(const Composition& c, TrackRole r) { for (auto& t : c.tracks) if (t.role == r) return &t; return nullptr; }
}  // namespace

class TestEdit : public QObject {
    Q_OBJECT
private slots:
    void noteEditingExactAndLockSafe() {
        auto c = song();
        StableId tid = byRole(c, TrackRole::Lead)->id;
        auto id = addNote(c, tid, 1000, 300, 72, 90);
        QVERIFY(id.ok());
        QVERIFY(moveNote(c, tid, id.value(), 125, 2, 120).ok());
        const Note* n = nullptr;
        for (auto& t : c.tracks) if (t.id == tid) for (auto& x : t.notes) if (x.id == id.value()) n = &x;
        QCOMPARE(n->start, Tick(1080));  // 1125 snapped to the 120-tick grid
        QCOMPARE(n->pitch, 74);
        QVERIFY(resizeNote(c, tid, id.value(), 470, 240).ok());
        QCOMPARE(n->duration, Tick(480));
        QVERIFY(setVelocity(c, tid, id.value(), 30).ok());
        QCOMPARE(n->velocity, 30);
        QVERIFY(!setVelocity(c, tid, id.value(), 200).ok());
        QVERIFY(!moveNote(c, tid, id.value(), -100000, 0).ok());   // negative time refused
        QVERIFY(!moveNote(c, tid, id.value(), 0, 100).ok());       // pitch out of range refused
        for (auto& t : c.tracks) if (t.id == tid) for (auto& x : t.notes) if (x.id == id.value()) x.locked = true;
        QVERIFY(!moveNote(c, tid, id.value(), 120, 0).ok());       // locked note refused
        QVERIFY(!deleteNote(c, tid, id.value()).ok());
        for (auto& t : c.tracks) if (t.id == tid) { t.locked = true; }
        QVERIFY(!addNote(c, tid, 0, 100, 60, 90).ok());            // locked track refused
        QCOMPARE(snapTick(359, 120), Tick(360));
        QCOMPARE(snapTick(359, 0), Tick(359));
    }
    void chordEditAuthorizesOnlyItsRegion() {
        auto c = song();
        auto before = c.chords;
        auto r = setChordSymbol(c, 3, "Am7");
        QVERIFY(r.ok());
        QCOMPARE(c.chords[3].symbol, std::string("Am7"));
        QCOMPARE(c.chords[3].start, before[3].start);
        QCOMPARE(c.chords[3].duration, before[3].duration);
        for (std::size_t i = 0; i < c.chords.size(); ++i) if (i != 3) QCOMPARE(c.chords[i], before[i]);
        QCOMPARE(r.value().startBar, c.timeMap.tickToBar(before[3].start).bar);
        QVERIFY(r.value().endBar > r.value().startBar);
        QVERIFY(!setChordSymbol(c, 3, "Hxyz").ok());
        QVERIFY(!setChordSymbol(c, 9999, "C").ok());
        c.chords[4].locked = true;
        QVERIFY(!setChordSymbol(c, 4, "C").ok());
    }
    void muteSoloAndTrackSettings() {
        auto c = song();
        QCOMPARE(audibleTracks(c).size(), c.tracks.size());
        c.tracks[1].muted = true;
        QCOMPARE(audibleTracks(c).size(), c.tracks.size() - 1);
        c.tracks[2].solo = true;
        QCOMPARE(audibleTracks(c), std::vector<StableId>{c.tracks[2].id});
        StableId drums = byRole(c, TrackRole::Drums)->id;
        QVERIFY(!setTrackChannel(c, drums, 3).ok());
        QVERIFY(setTrackProgram(c, c.tracks[2].id, 5).ok());
        QVERIFY(!setTrackProgram(c, c.tracks[2].id, 128).ok());
        c.tracks[2].locked = true;  // MG-520 (MG-515 follow-up): locks protect the instrument too
        auto locked = setTrackProgram(c, c.tracks[2].id, 9);
        QVERIFY(!locked.ok());
        QCOMPARE(locked.error().code, std::string("edit.locked"));
        QCOMPARE(c.tracks[2].program, 5);
        const int channel = c.tracks[2].channel;  // MG-520 follow-up: and the channel
        auto lockedChannel = setTrackChannel(c, c.tracks[2].id, channel == 3 ? 4 : 3);
        QVERIFY(!lockedChannel.ok());
        QCOMPARE(lockedChannel.error().code, std::string("edit.locked"));
        QCOMPARE(c.tracks[2].channel, channel);
        c.tracks[2].locked = false;
        QVERIFY(setTrackChannel(c, c.tracks[2].id, channel == 3 ? 4 : 3).ok());
    }
    void fourBarRegenerationPreservesEverythingElse() {
        auto c = song();
        auto before = c;
        const Track* lead = byRole(c, TrackRole::Lead);
        const Track* bass = byRole(c, TrackRole::Bass);
        for (auto& t : c.tracks) if (t.id == bass->id) t.locked = true;  // locked track
        auto lockedBefore = c;
        RegenSpec spec;
        spec.tracks = {lead->id};
        spec.startBar = 8; spec.endBar = 12; spec.seed = 77;
        auto rep = regenerateRegion(c, spec);
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QVERIFY(rep.value().notesAdded > 0);
        Tick a = c.timeMap.barToTick(8), b = c.timeMap.barToTick(12);
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            const auto& now = c.tracks[i];
            const auto& old = lockedBefore.tracks[i];
            if (now.id != lead->id) { QCOMPARE(now.notes, old.notes); QCOMPARE(now.controls, old.controls); continue; }
            std::vector<Note> outsideNow, outsideOld;
            const OwnedBars own = ownedBars(before, a, b);  // MG-5404: the early first note of bar 9 is replaced, that of bar 13 stays
            for (auto& n : now.notes) if (!own.contains(n)) outsideNow.push_back(n); else QVERIFY(n.end() <= b);
            for (auto& n : old.notes) if (!own.contains(n)) outsideOld.push_back(n);
            QCOMPARE(outsideNow, outsideOld);  // byte-equivalent events outside the selection
        }
        QVERIFY(c.chords == before.chords);
        // regenerated region actually changed
        bool changed = false;
        for (auto& t : c.tracks) if (t.id == lead->id) {
            std::vector<int> p1, p2;
            for (auto& n : t.notes) if (n.start >= a && n.start < b) p1.push_back(n.pitch);
            for (auto& n : before.tracks[static_cast<std::size_t>(&t - &c.tracks[0])].notes) if (n.start >= a && n.start < b) p2.push_back(n.pitch);
            changed = p1 != p2;
        }
        QVERIFY(changed);
        RegenSpec lockedSpec = spec; lockedSpec.tracks = {bass->id};
        QVERIFY(!regenerateRegion(c, lockedSpec).ok());  // locked track refused
        RegenSpec bad = spec; bad.startBar = 12; bad.endBar = 8;
        QVERIFY(!regenerateRegion(c, bad).ok());
        // deterministic for the same seed
        auto c1 = song(), c2 = song();
        RegenSpec s2 = spec;
        s2.tracks = {byRole(c1, TrackRole::Lead)->id};
        QVERIFY(regenerateRegion(c1, s2).ok());
        QVERIFY(regenerateRegion(c2, s2).ok());
        QCOMPARE(midi::writeSmf(midi::compositionToSmf(c1)), midi::writeSmf(midi::compositionToSmf(c2)));
        // MG-1059 FR-009: an unknown recorded engine is refused and named, never replaced silently; nothing changes.
        auto c3 = song();
        for (auto& t : c3.tracks) if (t.role == TrackRole::Lead) t.engine = "retired_engine";
        const auto before3 = midi::writeSmf(midi::compositionToSmf(c3));
        RegenSpec s3 = spec;
        s3.tracks = {byRole(c3, TrackRole::Lead)->id};
        auto r3 = regenerateRegion(c3, s3);
        QVERIFY(!r3.ok());
        QCOMPARE(QString::fromStdString(r3.error().code), QStringLiteral("regen.unknown_stored_strategy"));
        QVERIFY(r3.error().message.find("retired_engine") != std::string::npos);
        QCOMPARE(midi::writeSmf(midi::compositionToSmf(c3)), before3);
        // Research rulings 2026-12-10 section 21 (FR-009a): an imported or pipeline-made track records a sentinel, not
        // an engine; it gets the role default with the origin reported, never the unknown-engine refusal.
        for (const char* sentinel : {"import", "pipeline"}) {
            auto c4 = song();
            for (auto& t : c4.tracks) if (t.role == TrackRole::Lead) t.engine = sentinel;
            RegenSpec s4 = spec;
            s4.tracks = {byRole(c4, TrackRole::Lead)->id};
            auto r4 = regenerateRegion(c4, s4);
            QVERIFY2(r4.ok(), sentinel);
            QCOMPARE(r4.value().strategies.size(), std::size_t(1));
            QVERIFY(r4.value().strategies[0].second.origin == StrategyOrigin::RoleDefault);
            QCOMPARE(QString::fromStdString(r4.value().strategies[0].second.text()),
                     QStringLiteral("contour_arch (role default (track origin: %1))").arg(QLatin1String(sentinel)));
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_edit, TestEdit)
#include "test_edit.moc"
