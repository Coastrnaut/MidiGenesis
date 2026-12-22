// Locks on the studio document's common edit point (lead check, 2026-12-22, beside MG-3928).
// Every studio edit reaches StudioDocument::apply (tempo and key, chords, sections, automation, transforms, generated parts,
// paste) or setComposition (whole-song replace). For each lock kind (track, note, chord, section, region) and each edit kind
// the test makes the edit through the document, in a classic song saved as .mgproj and in a song folder, and asks the
// product's own rule (orch::checkLocksBeforeSaving, as the command line and MCP use it) whether the stored song still keeps
// what was locked. It also checks that adding and removing a region lock through the lock panel, undo and redo of that,
// and an edit outside every lock still work.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

#include "document.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/lock_check.h"
#include "region_lock_panel.h"

using namespace mg;

namespace {

enum class Lock { Track, Note, Chord, Section, Region };
const char* lockName(Lock l) {
    switch (l) {
        case Lock::Track: return "track lock";
        case Lock::Note: return "note lock";
        case Lock::Chord: return "chord lock";
        case Lock::Section: return "section lock";
        case Lock::Region: return "region lock";
    }
    return "?";
}
const Lock kLocks[] = {Lock::Track, Lock::Note, Lock::Chord, Lock::Section, Lock::Region};

// Track A, bar 1 (ticks 0-1920) holds the locked material; bar 3 (3840-5760) is outside every lock.
Composition song(Lock l) {
    Composition c;
    c.title = "Locks";
    for (const char* name : {"A", "B"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = int(c.tracks.size());
        c.tracks.push_back(t);
    }
    auto note = [&](std::size_t track, Tick start, int pitch) {
        c.tracks[track].notes.push_back(Note{c.allocateId(), start, 480, pitch, 90});
    };
    note(0, 0, 60);
    note(0, 960, 64);
    note(0, 3840, 67);
    note(1, 0, 48);
    c.chords.push_back(ChordEvent{0, 1920, "C", "I", 0, {0, 4, 7}});
    c.chords.push_back(ChordEvent{3840, 1920, "G", "V", 7, {7, 11, 2}});
    c.sections.push_back(Section{"Verse", "verse", 0, 1});
    c.sections.push_back(Section{"Chorus", "chorus", 2, 1});
    switch (l) {
        case Lock::Track: c.tracks[0].locked = true; break;
        case Lock::Note: c.tracks[0].notes[0].locked = true; break;
        case Lock::Chord: c.chords[0].locked = true; break;
        case Lock::Section: c.sections[0].locked = true; break;
        case Lock::Region: {
            RegionLock r;
            r.id = "rl1";
            r.start = 0;
            r.end = 1920;
            r.reason = "approved intro";
            (void)setRegionLocks(c, {r});
            break;
        }
    }
    return c;
}

struct EditKind {
    const char* name;
    std::function<void(Composition&)> op;
};
const std::vector<EditKind>& editKinds() {
    static const std::vector<EditKind> k = {
        {"transform (transpose every note +1)", [](Composition& c) { for (auto& t : c.tracks) for (auto& n : t.notes) n.pitch += 1; }},
        {"generated part (track A bar 1 replaced)", [](Composition& c) {
             auto& ns = c.tracks[0].notes;
             std::erase_if(ns, [](const Note& n) { return n.start < 1920; });
             ns.push_back(Note{c.allocateId(), 0, 960, 62, 80});
         }},
        {"paste (note added in bar 1 on A)", [](Composition& c) { c.tracks[0].notes.push_back(Note{c.allocateId(), 480, 240, 72, 90}); }},
        {"velocity (every note -10)", [](Composition& c) { for (auto& t : c.tracks) for (auto& n : t.notes) n.velocity -= 10; }},
        {"automation (CC7 on A at tick 0)", [](Composition& c) { c.tracks[0].controls.push_back(ControlEvent{0, ControlType::ControlChange, 7, 40}); }},
        {"chords (bar 1 chord changed)", [](Composition& c) { c.chords[0].symbol = "Am"; c.chords[0].roman = "vi"; c.chords[0].root = 9; c.chords[0].pitchClasses = {9, 0, 4}; }},
        {"sections (Verse renamed)", [](Composition& c) { c.sections[0].label = "Intro"; }},
        {"tempo (100 bpm from tick 0)", [](Composition& c) { c.timeMap.setTempo(0, 100.0); }},
        {"key (D major)", [](Composition& c) { c.key.tonic = 2; }},
    };
    return k;
}

QString storedProblem(const Composition& before, const Composition& stored) {
    const Status st = orch::checkLocksBeforeSaving(before, stored);
    return st.ok() ? QString() : QString::fromStdString(st.error().message);
}

struct Outcome {
    bool accepted = false;  // the document took the edit
    QString problem;        // what the stored song breaks (empty: keeps every lock)
    QString message;        // the refusal shown, if any
};

Outcome probe(bool workspace, Lock l, const EditKind& e, bool viaSetComposition) {
    Outcome o;
    QTemporaryDir dir;
    gui::StudioDocument doc;
    if (workspace && !doc.attachWorkspace(dir.filePath("song"), QStringLiteral("Locks")).ok()) qFatal("workspace attach failed");
    const Composition base = song(l);
    doc.setComposition(base, QStringLiteral("fixture"));
    const Composition before = doc.comp();
    QString err;
    if (viaSetComposition) {
        Composition next = before;
        e.op(next);
        doc.setComposition(next, QStringLiteral("replace"));
        o.accepted = !(doc.comp() == before);
    } else {
        o.accepted = doc.apply(QString::fromLatin1(e.name), [&](Composition& c) {
            e.op(c);
            return okStatus();
        }, &err);
    }
    o.message = err;
    Composition stored;
    if (workspace) {
        (void)doc.flushAutosave(&err);
        stored = doc.workspaceService()->snapshot("main").value().envelope.score;
    } else {
        const QString path = dir.filePath("song.mgproj");
        if (!doc.save(path).ok()) qFatal("save failed");
        gui::StudioDocument back;
        if (!back.load(path).ok()) qFatal("load failed");
        stored = back.comp();
    }
    o.problem = storedProblem(before, stored);
    return o;
}

}  // namespace

class TestClassicLockPaths : public QObject {
    Q_OBJECT
private slots:
    void lockedMaterialKeptOnEveryPath();
    void lockChangesAndOutsideEditsStillWork();
};

void TestClassicLockPaths::lockedMaterialKeptOnEveryPath() {
    QStringList open;
    for (bool workspace : {false, true})
        for (bool replace : {false, true})
            for (Lock l : kLocks)
                for (const auto& e : editKinds()) {
                    const Composition c = song(l);
                    Composition after = c;
                    e.op(after);
                    if (orch::checkLocksBeforeSaving(c, after).ok()) continue;  // this edit does not reach the lock
                    const Outcome o = probe(workspace, l, e, replace);
                    const QString line = QStringLiteral("%1 | %2 | %3 | %4 | %5 | %6")
                                             .arg(workspace ? "song folder" : "classic .mgproj", replace ? "setComposition" : "apply",
                                                  lockName(l), QString::fromLatin1(e.name),
                                                  o.problem.isEmpty() ? QStringLiteral("kept") : QStringLiteral("LOCK BROKEN on disk"),
                                                  (o.problem.isEmpty() ? o.message : o.problem).left(140));
                    qInfo().noquote() << line;
                    if (!o.problem.isEmpty()) open << line;
                }
    qInfo().noquote() << open.size() << "open path(s)";
    QVERIFY2(open.isEmpty(), qPrintable(open.join('\n')));
}

void TestClassicLockPaths::lockChangesAndOutsideEditsStillWork() {
    for (bool workspace : {false, true}) {
        QTemporaryDir dir;
        gui::StudioDocument doc;
        if (workspace) QVERIFY(doc.attachWorkspace(dir.filePath("song"), QStringLiteral("Locks")).ok());
        Composition c = song(Lock::Note);
        c.tracks[0].notes[0].locked = false;
        doc.setComposition(c, QStringLiteral("fixture"));
        gui::RegionLockPanel panel(&doc);
        auto* scope = panel.findChild<QComboBox*>("regionLockScope");
        scope->setCurrentIndex(scope->findData(int(arrange::RegionScope::Range)));
        panel.findChild<QSpinBox*>("regionLockStartBar")->setValue(1);
        panel.findChild<QSpinBox*>("regionLockEndBar")->setValue(1);
        panel.findChild<QLineEdit*>("regionLockReason")->setText(QStringLiteral("approved intro"));
        QVERIFY2(panel.addLock(), qPrintable(panel.statusText()));
        QCOMPARE(int(regionLocksOf(doc.comp()).value().size()), 1);
        // outside every lock: bar 3
        QVERIFY(doc.apply(QStringLiteral("outside"), [](Composition& s) {
            s.tracks[0].notes[2].pitch += 2;
            return okStatus();
        }));
        QCOMPARE(doc.comp().tracks[0].notes[2].pitch, 69);
        doc.undo();  // the outside edit
        doc.undo();  // the lock
        QVERIFY(regionLocksOf(doc.comp()).value().empty());
        doc.redo();
        QCOMPARE(int(regionLocksOf(doc.comp()).value().size()), 1);
        panel.findChild<QListWidget*>("regionLockList")->setCurrentRow(0);
        QVERIFY2(panel.removeSelected(), qPrintable(panel.statusText()));
        QVERIFY(regionLocksOf(doc.comp()).value().empty());
    }
}

MG_QTEST_MAIN(test_classic_lock_paths, TestClassicLockPaths)
#include "test_classic_lock_paths.moc"
