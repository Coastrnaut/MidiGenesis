// MG-2213 lock warning before tempo, metre or key changes (offscreen), as amended by MG-3931: there is one answer to such a
// change. Where a locked section or region lock forbids it, it is refused at once and nobody is asked, in a classic song
// and in a song folder. Where only a locked track is reached, which keeps its notes, the document's confirmation is asked:
// Cancel leaves song, undo and dirty state unchanged and the harmony lane says it was cancelled; Change anyway commits one
// undo step equal to the core preview. Note edits, songs without locks and documents without a confirmation never ask; the
// counted calls catch a bypassed confirmation. The warning box: Cancel default and escape, accessible names, plain text.
#include "mg_test_main.h"
#include <QComboBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "harmony_lane_panel.h"
#include "lock_warning_box.h"
#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick kBar = 1920;
std::string dump(const Composition& c) { return toJson(c).dump(); }

Composition song(bool chorusLocked) {
    Composition c;
    c.sections = {{"Verse", "verse", 0, 8, 0.5, 0.5, false}, {"Chorus", "chorus", 8, 8, 0.5, 0.5, chorusLocked}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead;
    for (int b = 0; b < 16; ++b) lead.notes.push_back({c.allocateId(), b * kBar, 480, 72, 90});
    c.tracks.push_back(lead);
    for (int b = 0; b < 16; ++b) {
        ChordEvent e; e.start = b * kBar; e.duration = kBar; e.symbol = "C"; e.root = 0; e.pitchClasses = {0, 4, 7};
        c.chords.push_back(e);
    }
    return c;
}

Composition withLockedBass(Composition c) {
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.locked = true;
    for (int b = 10; b < 12; ++b) bass.notes.push_back({c.allocateId(), b * kBar, kBar, 36, 90});
    c.tracks.push_back(bass);
    return c;
}

Composition withRegion(Composition c) {
    RegionLock l; l.id = "rl1"; l.start = 3 * kBar; l.end = 6 * kBar; l.reason = "approved riff";
    (void)setRegionLocks(c, {l});
    return c;
}

// Sets the harmony lane to "set key change" at a bar (1-based) and the tonic.
void setKeyChange(HarmonyLanePanel& panel, int bar, int tonic) {
    auto* kind = panel.findChild<QComboBox*>("harmonyEditKind");
    kind->setCurrentIndex(kind->findData(static_cast<int>(arrange::HarmonyEditKind::SetKeyChange)));
    panel.findChild<QSpinBox*>("harmonyBar")->setValue(bar);
    panel.findChild<QComboBox*>("harmonyKeyTonic")->setCurrentIndex(tonic);
}
}  // namespace

class TestTempoKeyLockWarning : public QObject {
    Q_OBJECT
private slots:
    void keyChangeCancelled() {
        StudioDocument doc;
        doc.setComposition(withLockedBass(song(false)), "load");
        int asked = 0;
        QString seen;
        doc.setLockWarningConfirm([&](const QString& w) { ++asked; seen = w; return false; });
        HarmonyLanePanel panel(&doc);
        setKeyChange(panel, 5, 2);
        QVERIFY(panel.preview());
        const std::string before = dump(doc.comp());
        const bool undoBefore = doc.canUndo(), dirtyBefore = doc.dirty();
        QVERIFY(!panel.commit());
        QCOMPARE(asked, 1);
        QVERIFY(seen.contains("track \"Bass\" (bars 11-12): its key would change from bar 11"));
        QCOMPARE(dump(doc.comp()), before);
        QCOMPARE(doc.canUndo(), undoBefore);
        QCOMPARE(doc.dirty(), dirtyBefore);
        QCOMPARE(doc.lastErrorCode(), QString("doc.lock_warning.cancelled"));
        QVERIFY(panel.statusText().contains("Cancelled"));
    }

    void keyChangeAnyway() {
        StudioDocument doc;
        doc.setComposition(withLockedBass(song(false)), "load");
        int asked = 0;
        doc.setLockWarningConfirm([&](const QString&) { ++asked; return true; });
        HarmonyLanePanel panel(&doc);
        setKeyChange(panel, 5, 2);
        QVERIFY(panel.preview());
        const Composition before = doc.comp();
        const auto expected = arrange::previewHarmonyEdit(before, panel.currentEdit());
        QVERIFY(expected.ok());
        QVERIFY(panel.commit());
        QCOMPARE(asked, 1);
        QCOMPARE(dump(doc.comp()), dump(expected->result));
        doc.undo();
        QCOMPARE(dump(doc.comp()), dump(before));
    }

    void tempoOverATrack() {
        StudioDocument classic, folder;
        QTemporaryDir dir;
        QVERIFY(folder.attachWorkspace(dir.path(), "Tempo").ok());
        for (StudioDocument* doc : {&classic, &folder}) {
            doc->loadSong(withLockedBass(song(false)), "load");
            int asked = 0;
            bool answer = false;
            QString seen, err;
            doc->setLockWarningConfirm([&](const QString& w) { ++asked; seen = w; return answer; });
            const std::string before = dump(doc->comp());
            const auto faster = [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); };
            QVERIFY(!doc->apply("tempo", faster, &err));
            QCOMPARE(asked, 1);
            QVERIFY(seen.contains("track \"Bass\" (bars 11-12): its tempo would change from bar 11"));
            QVERIFY(err.contains("nothing changed"));
            QCOMPARE(dump(doc->comp()), before);
            answer = true;
            QVERIFY(doc->apply("tempo", faster, &err));
            QCOMPARE(asked, 2);
            QVERIFY(dump(doc->comp()) != before);
            // After the last locked bar: no question, committed.
            QVERIFY(doc->apply("late tempo", [](Composition& c) { c.timeMap.setTempo(13 * kBar, 90.0); return okStatus(); }));
            QCOMPARE(asked, 2);
            doc->setLockWarningConfirm({});
        }
    }

    // MG-4077: while the question is open the program goes on, and the answer must not replace a newer song.
    void songChangesBehindTheQuestion() {
        const auto faster = [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); };
        const Composition old = withLockedBass(song(false));
        Composition newer = old;
        newer.title = "Newer";
        newer.tracks.front().notes.front().pitch = 60;
        for (const bool inFolder : {false, true})
            for (const bool yes : {true, false}) {
                QTemporaryDir dir;
                StudioDocument doc;
                if (inFolder) QVERIFY(doc.attachWorkspace(dir.path(), "Behind").ok());
                doc.loadSong(old, "load");
                bool undo = false, dirty = false;
                std::string token;
                doc.setLockWarningConfirm([&](const QString&) {
                    doc.loadSong(newer, "composed");
                    (void)doc.flushAutosave();
                    undo = doc.canUndo();
                    dirty = doc.dirty();
                    token = doc.revisionToken().toStdString();
                    return yes;
                });
                QString err;
                QVERIFY(!doc.apply("tempo", faster, &err));
                QCOMPARE(doc.lastErrorCode(), QString(yes ? "doc.lock_warning.song_changed" : "doc.lock_warning.cancelled"));
                QVERIFY2(err.contains(yes ? "while you were asked" : "Cancelled"), qPrintable(err));
                QCOMPARE(dump(doc.comp()), dump(newer));
                QCOMPARE(doc.canUndo(), undo);
                QCOMPARE(doc.dirty(), dirty);
                QVERIFY(doc.flushAutosave());
                QCOMPARE(doc.revisionToken().toStdString(), token);  // no version was added
                // The same change on the song that is shown now is asked about again and made.
                doc.setLockWarningConfirm([](const QString&) { return true; });
                QVERIFY(doc.apply("tempo", faster));
                QCOMPARE(doc.comp().title, std::string("Newer"));
                doc.setLockWarningConfirm({});
            }
    }

    // MG-4077: storing an earlier edit, or loading the same music again, is no other song.
    void sameSongBehindTheQuestion() {
        for (const bool inFolder : {false, true}) {
            QTemporaryDir dir;
            StudioDocument doc;
            if (inFolder) {
                QVERIFY(doc.attachWorkspace(dir.path(), "Same").ok());
                QVERIFY(doc.setAutosaveOptions({500, 2000}).ok());
            }
            doc.loadSong(withLockedBass(song(false)), "load");
            QVERIFY(doc.apply("note", [](Composition& c) { c.tracks[0].notes[0].pitch = 60; return okStatus(); }));
            int asked = 0;
            doc.setLockWarningConfirm([&](const QString&) {
                ++asked;
                const Composition same = doc.comp();
                (void)doc.flushAutosave();
                doc.loadSong(same, "again");
                return true;
            });
            QString err;
            QVERIFY2(doc.apply("tempo", [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); }, &err), qPrintable(err));
            QCOMPARE(asked, 1);
            QCOMPARE(doc.comp().tracks[0].notes[0].pitch, 60);
            QVERIFY(doc.flushAutosave());
            doc.setLockWarningConfirm({});
        }
    }

    // MG-3931: what a lock forbids is not offered as a choice.
    void refusedWithoutAQuestion() {
        StudioDocument classic, folder;
        QTemporaryDir dir;
        QVERIFY(folder.attachWorkspace(dir.path(), "Tempo").ok());
        for (StudioDocument* doc : {&classic, &folder})
            for (const Composition& locked : {song(true), withRegion(song(false)), withLockedBass(withRegion(song(false)))}) {
                StudioDocument other;  // each song in a new document; the folder takes it as another song
                StudioDocument* shown = doc == &classic ? &other : doc;
                if (shown == &folder) while (shown->canUndo()) shown->undo();
                shown->loadSong(locked, "load");
                QCOMPARE(dump(shown->comp()), dump(locked));
                int asked = 0;
                shown->setLockWarningConfirm([&](const QString&) { ++asked; return true; });
                QString err;
                QVERIFY(!shown->apply("tempo", [](Composition& c) { c.timeMap.setTempo(2 * kBar, 140.0); return okStatus(); }, &err));
                QCOMPARE(shown->lastErrorCode(), QString("ws.service.locked"));
                QVERIFY2(err.contains("tempo would change"), qPrintable(err));
                QVERIFY2(err.contains(locked.sections[1].locked ? "Chorus" : "approved riff"), qPrintable(err));
                QVERIFY(!shown->apply("key", [](Composition& c) { c.keyChanges.push_back({2, KeySignature{2, "major"}}); return okStatus(); }, &err));
                QCOMPARE(asked, 0);
                QCOMPARE(dump(shown->comp()), dump(locked));
                shown->setLockWarningConfirm({});
            }
        // The harmony lane shows the refusal, not a cancellation.
        StudioDocument doc;
        doc.loadSong(song(true), "load");
        HarmonyLanePanel panel(&doc);
        setKeyChange(panel, 5, 2);
        QVERIFY(panel.preview());
        QVERIFY(!panel.commit());
        QVERIFY2(panel.statusText().contains("Chorus") && !panel.statusText().contains("Cancelled"), qPrintable(panel.statusText()));
        QCOMPARE(dump(doc.comp()), dump(song(true)));
    }

    void noPromptWhenUnaffected() {
        StudioDocument doc;
        doc.setComposition(song(true), "load");
        int asked = 0;
        doc.setLockWarningConfirm([&](const QString&) { ++asked; return false; });
        // In the verse: the notes of the locked chorus cannot change at all (MG-3931).
        QVERIFY(doc.apply("note", [](Composition& c) { c.tracks[0].notes[3].pitch = 74; return okStatus(); }));
        QVERIFY(doc.apply("late key", [](Composition& c) { c.keyChanges.push_back({16, KeySignature{2, "major"}}); return okStatus(); }));
        StudioDocument plain;
        plain.setComposition(song(false), "load");
        plain.setLockWarningConfirm([&](const QString&) { ++asked; return false; });
        QVERIFY(plain.apply("tempo", [](Composition& c) { c.timeMap.setTempo(0, 100.0); return okStatus(); }));
        QCOMPARE(asked, 0);
        // A document without a confirmation (agents, tests) commits as before: the planted bypass. The counted calls of the
        // slots above are what fail if the confirmation is ever skipped for a reaching change.
        StudioDocument bare;
        bare.setComposition(withLockedBass(song(false)), "load");
        QVERIFY(bare.apply("key", [](Composition& c) { c.keyChanges.push_back({4, KeySignature{2, "major"}}); return okStatus(); }));
        QCOMPARE(bare.comp().keyChanges.size(), std::size_t(1));
    }

    void warningBox() {
        QMessageBox* box = makeLockWarningBox(nullptr, "This change reaches locked material:\n- section \"Chorus\"");
        QCOMPARE(box->objectName(), QString("lockWarningBox"));
        QCOMPARE(box->textFormat(), Qt::PlainText);
        QVERIFY(!box->accessibleName().isEmpty());
        auto* change = box->findChild<QPushButton*>("lockWarningChange");
        QVERIFY(change);
        QCOMPARE(change->accessibleName(), QString("Change anyway"));
        QVERIFY(box->defaultButton() && box->defaultButton() != change);
        QCOMPARE(box->escapeButton(), static_cast<QAbstractButton*>(box->defaultButton()));
        QVERIFY(!box->defaultButton()->accessibleName().isEmpty());
        delete box;
    }
};

MG_QTEST_MAIN(test_tempo_key_lock_warning, TestTempoKeyLockWarning)
#include "test_tempo_key_lock_warning.moc"
