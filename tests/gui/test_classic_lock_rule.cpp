// MG-3931: a lock holds in a classic song as it does in a song folder (offscreen).
// The table: eight ways to edit against every kind of lock that each can reach, in a classic song and in a song folder
// that stores at once. Both refuse with the same code and text, and the song, its undo steps and its saved file stay. The
// planted half makes the same edit on a plain copy, where nothing checks, and finds the locked music changed: without
// the check of the document the table would fail. The ninth way, undo in a passage, exists in classic songs only. Then:
// approval, lock-only steps, going back, loading and comparing over a locked song. MG-3938: mute, solo and group of a locked
// track in both kinds of song, the folder with the studio's delay of 500 ms, and nothing else of that track.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <type_traits>

#include "document.h"
#include "midigenesis/arrange/harmony_lane.h"
#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/preview_apply.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/expression.h"
#include "midigenesis/pianoroll/scoped_undo.h"
#include "midigenesis/shell/inspector.h"
#include "timeline_compare_panel.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {

constexpr Tick kBar = 1920;
constexpr int kEditBar = 4;  // counted from 0: every way to edit changes bar 5
using Op = std::function<Status(Composition&)>;

std::string dump(const Composition& c) { return toJson(c).dump(); }

// Bass, pad and keys over eight bars; pad and keys share their notes, so the register planner has something to move.
Composition song() {
    Composition c;
    c.title = "Locks";
    const auto track = [&](const char* name, TrackRole role, int program, int channel) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.program = program;
        t.channel = channel;
        return t;
    };
    Track bass = track("Bass", TrackRole::Bass, 33, 0), pad = track("Pad", TrackRole::Pad, 89, 1), keys = track("Keys", TrackRole::Piano, 0, 2);
    for (int b = 0; b < 8; ++b) {
        bass.notes.push_back({c.allocateId(), b * kBar, kBar, 33, 80});
        for (int p : {57, 60, 64}) pad.notes.push_back({c.allocateId(), b * kBar, kBar, p, 70});
        for (int k = 0; k < 4; ++k) keys.notes.push_back({c.allocateId(), b * kBar + k * 480, 480, 58 + 2 * (k % 3), 80});
        ChordEvent e;
        e.start = b * kBar;
        e.duration = kBar;
        e.symbol = "C";
        e.pitchClasses = {0, 4, 7};
        c.chords.push_back(e);
    }
    c.sections = {{"Verse", "verse", 0, 4, 0.5, 0.5, false}, {"Chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    c.tracks = {bass, pad, keys};
    return c;
}

// A note of `track` that starts in the edited bar.
const Note& noteIn(const Composition& c, std::size_t track) {
    for (const Note& n : c.tracks[track].notes)
        if (n.start == kEditBar * kBar) return n;
    return c.tracks[track].notes.front();
}

enum class LockKind { Track, Note, Chord, Section, Region };
const char* const kLockNames[] = {"track", "note", "chord", "section", "region"};

void setLock(Composition& c, LockKind kind, std::size_t track, bool on = true) {
    switch (kind) {
        case LockKind::Track: c.tracks[track].locked = on; break;
        case LockKind::Note:
            for (Note& n : c.tracks[track].notes)
                if (n.id == noteIn(c, track).id) n.locked = on;
            break;
        case LockKind::Chord: c.chords[kEditBar].locked = on; break;
        case LockKind::Section: c.sections[1].locked = on; break;
        case LockKind::Region: {
            RegionLock l;
            l.id = "rl1";
            l.start = kEditBar * kBar;
            l.end = (kEditBar + 1) * kBar;
            l.reason = "approved riff";
            (void)setRegionLocks(c, on ? std::vector<RegionLock>{l} : std::vector<RegionLock>{});
            break;
        }
    }
}

struct Way {
    const char* name;
    std::size_t track;            // the track it edits
    std::vector<LockKind> locks;  // the kinds of lock it can reach
    Op op;
    bool approval = false;  // the register planner installs a prepared song
};

Status plannedRegisters(Composition& c) {
    const auto plan = arrange::planScoreRegisters(c);
    if (!plan.changed) return Status::fail("test.plan", "the planner has nothing to move");
    c = arrange::applyScoreRegisterPlan(c, plan);
    return okStatus();
}

std::vector<Way> ways() {
    using K = LockKind;
    const auto scopeOf = [](const Composition& c, std::size_t track) { return roll::EditScope{roll::EditMode::Focus, {c.tracks[track].id}, {}}; };
    return {
        {"layered roll", 1, {K::Track, K::Note, K::Section, K::Region}, [=](Composition& c) {
             const auto scope = scopeOf(c, 1);
             roll::NoteEdit e;
             e.targets = {{noteIn(c, 1).id, c.tracks[1].id}};
             e.deltaPitch = 1;
             e.scopeToken = scope.token();
             return roll::applyEdit(c, e, scope);
         }},
        {"expression lane", 1, {K::Track, K::Section, K::Region}, [=](Composition& c) {
             const auto scope = scopeOf(c, 1);
             return roll::applyExpressionEdit(c, roll::drawEdit(c.tracks[1].id, roll::controllerLane(11), {{kEditBar * kBar + 480, 90}}, scope.token()), scope);
         }},
        {"generator browser", 0, {K::Track, K::Section, K::Region}, [](Composition& c) {
             gen::PreviewRequest r;
             r.strategy = "bass_root_fifth";
             r.seed = 5;
             r.startBar = kEditBar;
             r.bars = 1;
             auto p = gen::previewStrategy(r, gen::contextFromComposition(c, r.startBar));
             if (!p.ok()) return Status(p.error());
             const auto done = gen::applyPreviewExact(c, p.value(), c.tracks[0].id);
             return done.ok() ? okStatus() : Status(done.error());
         }},
        {"harmony lane", 1, {K::Chord, K::Section, K::Region}, [](Composition& c) {
             arrange::HarmonyEdit e;
             const auto ref = arrange::chordRef(c, kEditBar);
             if (!ref.ok()) return Status(ref.error());
             e.ref = ref.value();
             e.symbol = "Am";
             return arrange::commitHarmonyEdit(c, e, ref->fingerprint);
         }},
        {"chord editor", 1, {K::Chord, K::Section, K::Region}, [](Composition& c) {
             const auto r = edit::setChordSymbol(c, kEditBar, "Am");
             return r.ok() ? okStatus() : Status(r.error());
         }},
        {"register planner", 1, {K::Section, K::Region}, plannedRegisters, true},
        {"single-track roll", 1, {K::Track, K::Note, K::Section, K::Region}, [](Composition& c) {
             return edit::moveNote(c, c.tracks[1].id, noteIn(c, 1).id, 0, 1, 0);
         }},
        {"inspector", 1, {K::Track, K::Note, K::Section, K::Region}, [](Composition& c) {
             shell::InspectorEdit e;
             e.kind = shell::InspectorEditKind::Transpose;
             e.notes = {noteIn(c, 1).id};
             e.value = 2;
             return shell::applyInspectorEdit(c, e);
         }},
    };
}

bool make(StudioDocument& doc, const Way& w, QString* error = nullptr) {
    if (!w.approval) return doc.apply(QString::fromLatin1(w.name), w.op, error);
    Composition c = doc.comp();
    if (const auto st = w.op(c); !st.ok()) {
        if (error) *error = QString::fromStdString(st.error().message);
        return false;
    }
    return doc.approve(c, doc.revisionToken(), QString::fromLatin1(w.name), error);
}

struct Refusal {
    QString code, text;
    bool operator==(const Refusal&) const = default;
};

QByteArray savedFile(StudioDocument& doc, const QTemporaryDir& dir) {
    const QString path = dir.filePath("saved.mgproj");
    if (!doc.save(path).ok()) return {};
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// The edit must be refused and leave nothing behind. Empty code = something was wrong (it is reported).
Refusal refusedIn(StudioDocument& doc, const Way& w, const QTemporaryDir& dir) {
    const std::string before = dump(doc.comp());
    const QByteArray file = savedFile(doc, dir);
    const QString token = doc.revisionToken();
    const bool undo = doc.canUndo(), redo = doc.canRedo(), dirty = doc.dirty();
    Refusal r;
    const bool done = make(doc, w, &r.text);
    r.code = doc.lastErrorCode();
    const bool kept = dump(doc.comp()) == before && doc.revisionToken() == token && doc.canUndo() == undo && doc.canRedo() == redo &&
                      doc.dirty() == dirty && !file.isEmpty() && savedFile(doc, dir) == file;
    if (!done && kept) return r;
    qWarning() << w.name << (done ? "was not refused" : "left something behind") << r.code << r.text;
    return {};
}

}  // namespace

class TestClassicLockRule : public QObject {
    Q_OBJECT
    static void bothKinds() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("classic song") << false;
        QTest::newRow("song folder, stored after 500 ms") << true;
    }
    // The song with the pad locked; the folder stores with the studio's delay.
    static bool openLocked(StudioDocument& doc, bool folder, const QString& dir) {
        if (folder && !doc.attachWorkspace(dir, "Locks").ok()) return false;
        Composition c = song();
        c.tracks[1].locked = true;
        if (!doc.loadSong(c, "load").ok()) return false;
        return !folder || doc.setAutosaveOptions({500, 2000}).ok();
    }
private slots:
    void everyWayAgainstEveryLock_data() {
        QTest::addColumn<int>("way");
        QTest::addColumn<int>("lock");
        const auto all = ways();
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
            for (const LockKind k : all[static_cast<std::size_t>(i)].locks)
                QTest::addRow("%s, locked %s", all[static_cast<std::size_t>(i)].name, kLockNames[static_cast<int>(k)]) << i << static_cast<int>(k);
    }

    void everyWayAgainstEveryLock() {
        QFETCH(int, way);
        QFETCH(int, lock);
        const Way w = ways()[static_cast<std::size_t>(way)];
        const LockKind kind = static_cast<LockKind>(lock);
        Composition locked = song();
        setLock(locked, kind, w.track);

        StudioDocument classic, folder;
        QTemporaryDir dir, files;
        QVERIFY(folder.attachWorkspace(dir.path(), "Locks").ok());
        for (StudioDocument* doc : {&classic, &folder}) {
            doc->loadSong(locked, "load");
            QCOMPARE(dump(doc->comp()), dump(locked));
        }
        const Refusal a = refusedIn(classic, w, files), b = refusedIn(folder, w, files);
        QVERIFY(!a.code.isEmpty() && !b.code.isEmpty());
        QCOMPARE(a.code, b.code);
        QCOMPARE(a.text, b.text);

        // Planted: the same edit where nothing but the panel's own check looks. Either that check refuses, or the locked
        // music changes, and then only the check of the document stood in the way.
        Composition unchecked = locked;
        const auto own = w.op(unchecked);
        if (!own.ok()) {
            QCOMPARE(a.code, QString::fromStdString(own.error().code));
            return;
        }
        QVERIFY(!orch::lockViolations(locked, unchecked).empty() || !orch::checkHeardAsBefore(locked, unchecked).ok());
        QCOMPARE(a.code, QStringLiteral("ws.service.locked"));
        const char* const names[] = {"track:", "note:", "chord:4", "Chorus", "approved riff"};
        QVERIFY2(a.text.contains(QLatin1String(names[lock])), qPrintable(a.text));
    }

    // SC-004: without a lock every way gives the song and the file that the plain edit gives, also undo in a passage.
    void withoutLocksNothingChanges() {
        for (const Way& w : ways()) {
            StudioDocument doc;
            doc.loadSong(song(), "load");
            Composition plain = song();
            const auto st = w.op(plain);
            QVERIFY2(st.ok(), qPrintable(QString::fromLatin1(w.name) + ": " + (st.ok() ? "" : st.error().message.c_str())));
            QVERIFY2(make(doc, w), w.name);
            QCOMPARE(dump(doc.comp()), dump(plain));
            QTemporaryDir dir;
            QVERIFY(saveProject(dir.filePath("plain.mgproj").toStdString(), plain).ok());
            QFile file(dir.filePath("plain.mgproj"));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(savedFile(doc, dir), file.readAll());
        }
        StudioDocument doc;
        doc.loadSong(song(), "load");
        QVERIFY(make(doc, ways()[6]));  // move a note in bar 5
        roll::UndoScope scope;
        scope.tracks = {doc.comp().tracks[1].id};
        scope.bars = std::pair<int, int>{kEditBar + 1, kEditBar + 1};
        QString why;
        QVERIFY2(doc.undoScoped(scope, &why), qPrintable(why));
        QCOMPARE(dump(doc.comp()), dump(song()));
    }

    // A lock elsewhere does not stop an edit.
    void lockElsewhere() {
        for (const Way& w : ways()) {
            if (w.approval) continue;  // the planner moves whole tracks
            StudioDocument doc;
            Composition c = song();
            c.sections[0].locked = true;
            doc.loadSong(c, "load");
            QString why;
            QVERIFY2(make(doc, w, &why), qPrintable(why));
        }
    }

    void undoInPassage_data() {
        QTest::addColumn<int>("lock");
        for (const LockKind k : {LockKind::Track, LockKind::Note, LockKind::Section, LockKind::Region})
            QTest::newRow(kLockNames[static_cast<int>(k)]) << static_cast<int>(k);
    }

    void undoInPassage() {
        QFETCH(int, lock);
        const LockKind kind = static_cast<LockKind>(lock);
        StudioDocument doc;
        doc.loadSong(song(), "load");
        const std::string start = dump(doc.comp());
        QVERIFY(make(doc, ways()[6]));  // move a note in bar 5
        const std::string moved = dump(doc.comp());
        QVERIFY(doc.apply("lock", [&](Composition& c) { setLock(c, kind, 1); return okStatus(); }));
        const std::string lockedSong = dump(doc.comp());
        roll::UndoScope scope;
        scope.tracks = {doc.comp().tracks[1].id};
        scope.bars = std::pair<int, int>{kEditBar + 1, kEditBar + 1};
        QString why;
        QVERIFY(!doc.undoScoped(scope, &why));
        if (kind == LockKind::Section || kind == LockKind::Region) QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.locked"));
        QCOMPARE(dump(doc.comp()), lockedSong);
        // The plain Undo goes back over the lock and over the move, and Redo forward again.
        doc.undo();
        QCOMPARE(dump(doc.comp()), moved);
        doc.undo();
        QCOMPARE(dump(doc.comp()), start);
        doc.redo();
        doc.redo();
        QCOMPARE(dump(doc.comp()), lockedSong);
    }

    void approval() {
        Composition locked = song();
        locked.tracks[1].locked = true;
        StudioDocument classic, folder;
        QTemporaryDir dir;
        QVERIFY(folder.attachWorkspace(dir.path(), "Locks").ok());
        for (StudioDocument* doc : {&classic, &folder}) {
            doc->loadSong(locked, "load");
            const std::string before = dump(doc->comp());
            QString why;
            Composition changed = doc->comp();
            changed.tracks[1].notes[0].pitch += 1;
            QVERIFY(!doc->approve(changed, doc->revisionToken(), "approve", &why));
            QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
            QVERIFY2(why.contains("track:Pad"), qPrintable(why));
            changed.tracks[1].locked = false;  // the result clears the lock itself
            QVERIFY(!doc->approve(changed, doc->revisionToken(), "approve", &why));
            QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
            changed = doc->comp();
            changed.sections[0].locked = true;  // or sets another one
            QVERIFY(!doc->approve(changed, doc->revisionToken(), "approve", &why));
            QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
            changed = doc->comp();
            changed.tracks[1].muted = true;  // listening aids are for the person's own hand, not for a prepared result
            QVERIFY(!doc->approve(changed, doc->revisionToken(), "approve", &why));
            QCOMPARE(dump(doc->comp()), before);
            changed = doc->comp();
            changed.tracks[0].notes[0].pitch += 1;
            QVERIFY2(doc->approve(changed, doc->revisionToken(), "approve", &why), qPrintable(why));
            QCOMPARE(dump(doc->comp()), dump(changed));
        }
    }

    void lockStepsAlone() {
        StudioDocument classic, folder;
        QTemporaryDir dir;
        QVERIFY(folder.attachWorkspace(dir.path(), "Locks").ok());
        for (StudioDocument* doc : {&classic, &folder})
            for (const LockKind k : {LockKind::Track, LockKind::Note, LockKind::Chord, LockKind::Section, LockKind::Region}) {
                const char* name = kLockNames[static_cast<int>(k)];
                doc->loadSong(song(), "load");
                QString why;
                const auto lock = [&](bool on) {
                    return doc->apply(on ? "lock" : "unlock", [&](Composition& c) { setLock(c, k, 1, on); return okStatus(); }, &why);
                };
                QVERIFY2(lock(true), qPrintable(name + why));
                // Unlock and edit in one step: refused, with the way out.
                QVERIFY2(!doc->apply("both", [&](Composition& c) {
                    setLock(c, k, 1, false);
                    if (k == LockKind::Chord) c.chords[kEditBar].symbol = "Am";
                    else c.tracks[1].notes[kEditBar * 3].pitch += 1;
                    return okStatus();
                }, &why), name);
                QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.lock_change_content"));
                QVERIFY2(why.contains("unlock first"), qPrintable(why));
                QVERIFY2(lock(false), qPrintable(name + why));
            }
    }

    void listeningAidsOfALockedTrack_data() { bothKinds(); }

    // MG-3938 AC-1 and AC-2 (and MG-3931 FR-009): mute, solo and group are stored, and Undo and Redo go over them.
    void listeningAidsOfALockedTrack() {
        QFETCH(bool, folder);
        QTemporaryDir dir;
        StudioDocument doc;
        QSignalSpy takenBack(&doc, &StudioDocument::editsTakenBack), undoRefused(&doc, &StudioDocument::undoRefused);
        QVERIFY(openLocked(doc, folder, dir.path()));
        std::vector<std::string> songs{dump(doc.comp())};
        const auto versions = [&] { return folder ? doc.historyEntries().size() : 0; };
        const auto before = versions();
        const std::vector<std::pair<const char*, Op>> aids = {
            {"mute", [](Composition& s) { s.tracks[1].muted = true; return okStatus(); }},
            {"solo", [](Composition& s) { s.tracks[1].solo = true; return okStatus(); }},
            {"group", [](Composition& s) { s.tracks[1].group = "Band"; return okStatus(); }},
        };
        QString why;
        for (const auto& [name, op] : aids) {
            QVERIFY2(doc.apply(name, op, &why), qPrintable(why));
            songs.push_back(dump(doc.comp()));
        }
        QTRY_VERIFY_WITH_TIMEOUT(!folder || !doc.dirty(), 10000);  // the folder stores by itself, after its delay
        QCOMPARE(dump(doc.comp()), songs.back());
        QCOMPARE(versions(), before + (folder ? 3 : 0));  // one version for each edit

        const auto backAndForward = [&](StudioDocument& d) {
            for (std::size_t i = songs.size() - 1; i-- > 0;) {
                d.undo();
                if (dump(d.comp()) != songs[i]) return false;
            }
            for (std::size_t i = 1; i < songs.size(); ++i) {
                d.redo();
                if (dump(d.comp()) != songs[i]) return false;
            }
            return true;
        };
        QVERIFY(backAndForward(doc));
        // A lock of something else and a mute in one step.
        const std::string start = dump(doc.comp());
        QVERIFY2(doc.apply("lock and unmute", [](Composition& s) {
            s.sections[0].locked = true;
            s.tracks[1].muted = false;
            return okStatus();
        }, &why), qPrintable(why));
        QTRY_VERIFY_WITH_TIMEOUT(!folder || !doc.dirty(), 10000);
        QVERIFY(!doc.comp().tracks[1].muted && doc.comp().sections[0].locked);
        doc.undo();
        QCOMPARE(dump(doc.comp()), start);
        QCOMPARE(takenBack.count(), 0);
        QCOMPARE(undoRefused.count(), 0);
        if (!folder) return;

        // Restore: the version that only has the mute, then the newest again.
        const QString muted = doc.historyEntries().at(doc.historyEntries().size() - before - 1).revision;
        QVERIFY2(doc.restoreVersion(muted, &why), qPrintable(why));
        QCOMPARE(dump(doc.comp()), songs[1]);
        doc.undo();
        QCOMPARE(dump(doc.comp()), start);
    }

    // The three edits are in the folder when it is opened again, and Undo still goes over them.
    void listeningAidsAfterReopening() {
        QTemporaryDir dir;
        std::string muted, start;
        {
            StudioDocument doc;
            QVERIFY(openLocked(doc, true, dir.path()));
            start = dump(doc.comp());
            QVERIFY(doc.apply("mute", [](Composition& s) { s.tracks[1].muted = true; return okStatus(); }));
            muted = dump(doc.comp());
            QTRY_VERIFY_WITH_TIMEOUT(!doc.dirty(), 10000);
        }
        StudioDocument again;
        QVERIFY(again.attachWorkspace(dir.path(), "Locks").ok());
        QCOMPARE(dump(again.comp()), muted);
        again.undo();
        QCOMPARE(dump(again.comp()), start);
        again.redo();
        QCOMPARE(dump(again.comp()), muted);
    }

    void restOfALockedTrack_data() { bothKinds(); }

    // MG-3938 AC-3: everything else of the track stays locked, alone and together with a mute.
    void restOfALockedTrack() {
        QFETCH(bool, folder);
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(openLocked(doc, folder, dir.path()));
        const std::string before = dump(doc.comp());
        const QString token = doc.revisionToken();
        const std::vector<std::pair<const char*, std::function<void(Track&)>>> music = {
            {"name", [](Track& t) { t.name = "Wide pad"; }},
            {"instrument", [](Track& t) { t.program = 5; }},
            {"channel", [](Track& t) { t.channel = 7; }},
            {"MIDI volume", [](Track& t) { t.controls.push_back({0, ControlType::ControlChange, 7, 40}); }},
            {"MIDI pan", [](Track& t) { t.controls.push_back({0, ControlType::ControlChange, 10, 20}); }},
            {"note", [](Track& t) { t.notes[0].pitch += 1; }},
            {"controller", [](Track& t) { t.controls.push_back({kBar, ControlType::ControlChange, 11, 90}); }},
        };
        for (const auto& [name, change] : music)
            for (const bool withMute : {false, true}) {
                QString why;
                const bool done = doc.apply(name, [&](Composition& s) {
                    change(s.tracks[1]);
                    if (withMute) s.tracks[1].muted = true;
                    return okStatus();
                }, &why);
                QVERIFY2(!done, name);
                QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.locked"));
                QVERIFY2(why.contains("track:Pad"), qPrintable(why));
                QCOMPARE(dump(doc.comp()), before);
            }
        QVERIFY(!folder || !doc.dirty());
        QCOMPARE(doc.revisionToken(), token);
    }

    void loadingOverALockedSong() {
        QTemporaryDir dir;
        Composition locked = song();
        for (auto& t : locked.tracks) t.locked = true;
        locked.sections[1].locked = true;
        Composition other = song();
        other.title = "Another song";
        other.tracks.pop_back();
        const QString project = dir.filePath("other.mgproj");
        QVERIFY(saveProject(project.toStdString(), other).ok());
        const std::string wanted = dump(loadProject(project.toStdString()).take());

        StudioDocument doc;  // New, Compose, Import and the library go through loadSong
        QSignalSpy loaded(&doc, &StudioDocument::songLoaded);
        doc.loadSong(locked, "load");
        doc.loadSong(other, "import");
        QCOMPARE(dump(doc.comp()), dump(other));
        doc.loadSong(locked, "load");
        doc.loadSong(Composition{}, "new");
        QVERIFY(doc.comp().tracks.empty());
        QCOMPARE(loaded.count(), 4);
        doc.loadSong(locked, "load");
        QVERIFY(doc.load(project).ok());
        QCOMPARE(dump(doc.comp()), wanted);
        // Recovery after a crash, over a locked song.
        const QString journal = dir.filePath("journal.jsonl");
        doc.setJournalPath(journal);
        QVERIFY(doc.autosave().ok());
        StudioDocument next;
        next.setJournalPath(journal);
        next.loadSong(locked, "load");
        QVERIFY(next.recover().ok());
        QCOMPARE(dump(next.comp()), wanted);
        // setComposition is an edit and says whether the song was taken.
        doc.loadSong(locked, "load");
        QVERIFY(!doc.setComposition(other, "replace"));
        QCOMPARE(dump(doc.comp()), dump(locked));
    }

    // The planted fault (the comparison through the check) leaves the first song on both sides.
    void comparingSongsWithDifferentLocks() {
        StudioDocument doc;
        TimelineComparisonPanel panel(&doc);
        Composition a = song(), b = song();
        a.tracks[1].locked = true;
        b.tracks[1].notes[0].pitch += 1;
        b.sections[1].locked = true;
        Composition later = b;
        later.tracks[0].notes[7].pitch += 5;
        later.sections.push_back({"Outro", "outro", 8, 4, 0.5, 0.5, false});
        panel.compareSongs(a, b, "a", "b");
        panel.compareSongs(b, a, "b", "a");
        panel.compareSongs(a, later, "a", "later");
        // The views draw the private copies: the longer song decides where the axis ends.
        QVERIFY(panel.afterView()->axisEnd() > panel.beforeView()->axisEnd());
        panel.compareSongs(later, a, "later", "a");
        QVERIFY(panel.beforeView()->axisEnd() > panel.afterView()->axisEnd());
    }

    // FR-007: nothing else can use the unchecked load. The key has one friend, and no other file names the function.
    void onlyTheComparisonLoadsWithoutTheCheck() {
        static_assert(!std::is_default_constructible_v<CompareLoadKey>);
        static_assert(!std::is_aggregate_v<CompareLoadKey>);
        QStringList users;
        const QDir src(QStringLiteral(MG_FIXTURE_DIR "/../../src"));
        QVERIFY(src.exists("gui/document.cpp"));
        QDirIterator files(src.path(), {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            QFile f(files.next());
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray text = f.readAll();
            if (text.contains("loadForComparisonWithoutLockCheck") || text.contains("CompareLoadKey")) users << src.relativeFilePath(f.fileName());
        }
        users.sort();
        QCOMPARE(users, (QStringList{"gui/document.cpp", "gui/document.h", "gui/timeline_compare_panel.cpp"}));
    }
};

MG_QTEST_MAIN(test_classic_lock_rule, TestClassicLockRule)
#include "test_classic_lock_rule.moc"
