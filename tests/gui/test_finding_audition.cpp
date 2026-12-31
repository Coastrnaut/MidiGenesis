// MG-3779: a located finding is auditioned before and after its repair, at its location, with the existing A/B audition
// (offscreen; the TransportService runs without an output device). Evidence class [LOGICAL]: the loaded material, the
// side labels, the start bar, the loop bars and the positions; no listening is claimed.
// Slot beforeAfterAtLocation (gui.critique.finding_audition_before_after): a hanging note in bar 3 with its repair
// preview; the panel loads A = the song and B = the repaired copy, both at bar 3, loops bars 3-4 with one bar either side,
// only that note's end differs, a switch keeps the position, the song is unchanged; a locked note and a song-wide finding
// are refused in words and the earlier audition stays; an empty song disables the button.
// MG-3794, on the studio window with a MIDI file whose note 72 of bar 1 is never ended: slot docked
// (gui.critique.finding_audition_docked): the menu command and Ctrl+Alt+F show and focus the docked panel, the finding is
// listed and auditioned, the Compare A/B and the panel never both hold a pair, the song is unchanged. Slot
// refreshesOnRevision (gui.critique.finding_audition_refreshes_on_revision): after an edit, an undo and another song the
// older pair is refused, the list is the new song's, and a finding that is gone can't be auditioned.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "ab_audition_controller.h"
#include "ab_audition_panel.h"
#include "compare_dock.h"
#include "context_inspector.h"
#include "document.h"
#include "finding_audition_panel.h"
#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/shell/view_session.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using exporter::AbSide;

namespace {

// 8 bars of quarter notes (bass and lead) at 120 BPM; lead note 9 (bar 3, beat 1) held to the end of bar 6: "hanging".
Composition song() {
    Composition c;
    c.title = "Finding audition";
    Track bass;
    bass.id = 1;
    bass.name = "Bass";
    bass.channel = 1;
    bass.role = TrackRole::Bass;
    Track lead;
    lead.id = 2;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    StableId id = 10;
    for (int i = 0; i < 32; ++i) {
        bass.notes.push_back({id++, Tick(i) * 480, 400, 40 + i % 5, 90});
        if (i < 8 || i > 8) lead.notes.push_back({id++, Tick(i) * 480, 400, 72 + i % 3, 90});
    }
    Note hanging{500, Tick(8) * 480, Tick(16) * 480, 76, 90};  // bar 3 beat 1 to the end of bar 6
    lead.notes.insert(lead.notes.begin() + 8, hanging);
    c.tracks = {bass, lead};
    c.nextId = 600;
    return c;
}

// The MG-1055 finding with its repair preview: end the note at bar 4 beat 1 (the repair touches bars 3-4).
analysis::Finding hangingFinding(const Composition& c) {
    analysis::Finding f;
    f.code = "note.hanging";
    f.severity = analysis::FindingSeverity::Hard;
    f.location = analysis::locateNotes(c, 1, {500}, Tick(8) * 480, Tick(16) * 480);
    f.message = "the note is held to the end of the track";
    f.extra["repair"] = Json(JsonObject{{"kind", Json("set_end")}, {"note_id", Json(std::int64_t(500))}, {"end_tick", Json(std::int64_t(12 * 480))},
                                        {"text", Json("end at bar 4 beat 1")}});
    return f;
}

bool atBarStart(const Composition& c, double seconds, int bar1) {
    const auto pos = c.timeMap.positionAtSeconds(seconds + 1e-4);
    return pos.bar + 1 == bar1 && pos.beat == 0;
}

const Note* noteById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

MainWindow::Options studio(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.autosaveDebounceMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

// One track, 480 ticks per quarter: note 72 on at tick 0 and never off, note 60 on every beat, note 72 again at tick
// 1920 to 2400. The import closes the first 72 at the end of the track and reports it. `bar`: where the held 72 starts.
QString hangingFile(QTemporaryDir& d, int bar = 1, int beats = 16) {
    QByteArray t;
    auto ev = [&t](int delta, int status, int a, int b) {
        if (delta >= 128) t.append(char(0x80 | (delta >> 7)));
        t.append(char(delta & 0x7f));
        t.append(char(status)).append(char(a)).append(char(b));
    };
    for (int beat = 0; beat < beats; ++beat) {
        const bool held = beat == 4 * (bar - 1);
        const int gap = beat == 0 ? 0 : 80;
        if (held) ev(gap, 0x90, 72, 90);  // never ended
        ev(held ? 0 : gap, 0x90, 60, 90);
        ev(400, 0x80, 60, 0);
    }
    t.append('\0').append('\xff').append('\x2f').append('\0');  // end of track
    QByteArray f("MThd\0\0\0\6\0\0\0\1\1\xe0", 14);
    f.append("MTrk");
    for (int s : {24, 16, 8, 0}) f.append(char((t.size() >> s) & 0xff));
    f.append(t);
    const QString path = d.filePath("hanging.mid");
    QFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(f) != f.size()) return {};
    return path;
}

int hangingRow(const FindingAuditionPanel& p) {
    for (int i = 0; i < p.findingsList()->count(); ++i)
        if (p.findingsList()->item(i)->text().contains("had no note-off")) return i;
    return -1;
}


// MG-4127: the person selects notes with Ctrl+A in the roll, presses Enter on a finding, then Alt+Left.
enum class Return { Keeps, Deleted, ChosenElse, Agree, SameTrack, ChosenKept, SecondFinding, DeletedTrack };

std::vector<StableId> sortedIds(std::vector<StableId> v) {
    std::sort(v.begin(), v.end());
    return v;
}

// Undo steps of the document, counted by undoing all of them; the same number is redone, so the song is as before.
int undoSteps(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo() && n < 100) {
        doc.undo();
        ++n;
    }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}

// What is stored of the view, as text: the view's own fields only, and no note (MG-4127 FR-006).
bool storesNoNotes(const shell::ViewSession& v) {
    const auto text = shell::encodeViewSession(v);
    if (!text.ok()) return false;
    std::set<std::string> names;
    const auto stored = Json::parse(text.value());
    if (!stored.ok()) return false;
    for (const auto& field : stored.value().asObject()) names.insert(field.first);
    return names == std::set<std::string>{"v", "workspace", "level", "zoomNum", "zoomDen", "rowHeight", "scrollX", "scrollY", "inspector", "hidden", "active"};
}

// How often the remembered notes are named in each file the studio has written (its settings, recovery, library and the song).
// Their numbers (kFarNote on) are like nothing else in these files. MG-4127 FR-006: the history lives in memory only.
constexpr StableId kFarNote = 987654321;
std::map<QString, int> filesNamingNotes(const QString& folder) {
    std::map<QString, int> out;
    QDirIterator it(folder, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.open(QIODevice::ReadOnly)) continue;
        if (const int n = int(f.readAll().count("98765432")); n > 0) out[f.fileName()] = n;
    }
    return out;
}

void returnFromFinding(Return mode) {
    QTemporaryDir d;
    MainWindow w(studio(d));
    w.resize(1600, 1000);
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    StudioShell* s = w.studioShell();
    QVERIFY(s->setLevel(shell::Level::Professional));
    QVERIFY(s->switchTo(shell::Workspace::Edit));
    QVERIFY(w.importMidiFile(hangingFile(d, 40, 44 * 4)).ok());
    StudioDocument* doc = w.document();
    QVERIFY(doc->apply("Add a part", [](Composition& c) {  // the part being worked on: two notes in bar 2
        Track t;
        t.id = c.allocateId();
        c.nextId = kFarNote;
        t.name = "Work";
        t.notes.push_back({c.allocateId(), 1920, 480, 64, 90});
        t.notes.push_back({c.allocateId(), 2400, 480, 67, 90});
        c.tracks.push_back(t);
        return okStatus();
    }));
    const int steps = undoSteps(*doc);
    QVERIFY(steps >= 1);
    if (mode == Return::Keeps) QVERIFY(w.saveProjectAs(d.filePath("song.mgproj")).ok());  // a saved song has a saved view
    const StableId found = doc->comp().tracks[0].id, work = doc->comp().tracks[1].id;
    auto* roll = w.findChild<LayeredRollWidget*>();
    auto* inspector = w.findChild<ContextInspectorPanel*>(QStringLiteral("contextInspector"));
    QVERIFY(roll && inspector);
    w.showPanel(QStringLiteral("dockInspector"));
    auto* panel = s->findingAudition();
    w.showPanel("dockFindingAudition");
    QTRY_VERIFY(panel->isVisible());
    const int row = hangingRow(*panel);
    QVERIFY(row >= 0);

    const bool same = mode == Return::SameTrack || mode == Return::ChosenKept;
    emit w.trackPanel()->trackActivated(same ? found : work);
    QCOMPARE(s->captureViewSession().activeTrack, same ? found : work);
    roll->setFocus();
    QTest::keyClick(roll, Qt::Key_A, Qt::ControlModifier);
    if (mode == Return::ChosenKept) roll->adoptSelection({doc->comp().tracks[0].notes[0].id, doc->comp().tracks[0].notes[1].id});
    const std::vector<StableId> chosen = sortedIds(roll->gesture().selectedIds());
    if (mode == Return::SameTrack) QVERIFY(chosen.size() > 2);
    else if (mode == Return::ChosenKept) QCOMPARE(chosen.size(), std::size_t(2));
    else QCOMPARE(chosen, sortedIds({doc->comp().tracks[1].notes[0].id, doc->comp().tracks[1].notes[1].id}));
    QCOMPARE(sortedIds(s->selection().notes()), chosen);
    const auto before = s->captureViewSession();
    const std::string music = toJson(doc->comp()).dump();
    const bool couldRedo = doc->canRedo();
    if (mode == Return::Keeps) QVERIFY(s->saveViewSession());
    const auto namedBefore = filesNamingNotes(d.path());

    // all three views name the same notes
    const auto agree = [&](const std::vector<StableId>& want) {
        const std::vector<StableId> inRoll = sortedIds(roll->gesture().selectedIds());
        const std::vector<StableId> shared = sortedIds(s->selection().notes());
        const std::vector<StableId> inInspector = sortedIds(inspector->currentSelection().notes);
        return inRoll == want && shared == want && inInspector == want;
    };
    panel->findingsList()->setFocus();
    panel->selectFinding(row);
    QTest::keyClick(panel->findingsList(), Qt::Key_Return);
    QCOMPARE(s->captureViewSession().activeTrack, found);
    if (same) {
        QVERIFY2(agree(chosen), "opening a finding of the same track dropped notes");
    } else {
        QVERIFY2(agree({}), "the roll, the shared selection and the inspector name different notes");  // AC-3
    }
    QVERIFY2(storesNoNotes(s->captureViewSession()), "at the finding the saved view names more than the view");  // FR-006

    std::vector<StableId> want = chosen;
    if (mode == Return::Deleted) {
        const StableId gone = chosen.front();
        QVERIFY(doc->apply("Delete a note", [gone](Composition& c) {
            for (auto& t : c.tracks) std::erase_if(t.notes, [gone](const auto& n) { return n.id == gone; });
            return okStatus();
        }));
        want.erase(want.begin());
    }
    if (mode == Return::SecondFinding) {  // a note chosen at the first finding, then a second finding opened from there
        const StableId atFirst = doc->comp().tracks[0].notes[4].id;
        roll->adoptSelection({atFirst});
        QVERIFY(agree({atFirst}));
        const auto firstFinding = s->captureViewSession();
        const Note& later = doc->comp().tracks[0].notes[80];  // bar 21, one note on every beat
        analysis::Finding second;
        second.code = "note.other";
        second.message = "another place";
        second.location = analysis::locateNotes(doc->comp(), 0, {later.id}, later.start, later.start + later.duration);
        panel->setSong(doc->comp(), {second});
        panel->findingsList()->setFocus();
        panel->selectFinding(0);
        QTest::keyClick(panel->findingsList(), Qt::Key_Return);
        QVERIFY(s->captureViewSession().scrollX != firstFinding.scrollX);
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);  // to the first finding: the note chosen there
        QCOMPARE(s->captureViewSession().activeTrack, found);
        QCOMPARE(s->captureViewSession().scrollX, firstFinding.scrollX);
        QVERIFY2(agree({atFirst}), "back at the first finding the note chosen there is not selected");
    }
    if (mode == Return::DeletedTrack) {  // the part with the remembered notes is deleted: none of them, the view returns
        QVERIFY(doc->apply("Delete a part", [work](Composition& c) {
            std::erase_if(c.tracks, [work](const Track& t) { return t.id == work; });
            return okStatus();
        }));
        QVERIFY(s->captureViewSession().scrollX != before.scrollX);
        want.clear();
    }
    if (mode == Return::ChosenElse) {  // the person chooses notes of the finding's track: their choice is kept
        roll->setFocus();
        QTest::keyClick(roll, Qt::Key_A, Qt::ControlModifier);
        QVERIFY(!roll->gesture().selectedIds().empty());
        want.clear();  // the restored scope leaves none of them, and the earlier notes are not forced back
    }
    if (mode == Return::ChosenKept) {  // the person chooses another note that is still editable after going back: it stays
        const StableId other = doc->comp().tracks[0].notes[2].id;
        roll->adoptSelection({other});
        want = {other};
    }
    QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(s->captureViewSession().activeTrack, same || mode == Return::DeletedTrack ? found : work);
    QCOMPARE(s->captureViewSession().scrollX, before.scrollX);
    QVERIFY2(agree(want), qPrintable(QString("after Alt+Left the roll holds %1 notes, %2 wanted")
                                         .arg(roll->gesture().selectedIds().size()).arg(want.size())));
    if (mode != Return::Deleted && mode != Return::DeletedTrack) {
        QCOMPARE(toJson(doc->comp()).dump(), music);  // restoring a selection is not an edit
        QCOMPARE(doc->canRedo(), couldRedo);
    }
    if (mode == Return::Keeps) {  // forward to the finding and back again: the notes come back again
        QTest::keyClick(roll, Qt::Key_Right, Qt::AltModifier);
        QVERIFY(agree({}));
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
        QVERIFY(agree(want));
        QVERIFY2(storesNoNotes(s->captureViewSession()), "after going back the saved view names more than the view");  // FR-006
        // FR-006: while the history holds these notes the view is saved for real, and no file of the studio names them more than before
        QVERIFY(s->saveViewSession());
        QVERIFY2(filesNamingNotes(d.path()) == namedBefore, "a file of the studio names the remembered notes");
        QCOMPARE(undoSteps(*doc), steps);  // FR-005, SC-004: opening the finding and going back made no undo step
    }
}
}  // namespace

class TestFindingAudition : public QObject {
    Q_OBJECT
private slots:
    void beforeAfterAtLocation() {
        qt::TransportService t(false);
        AbAuditionController ab(&t);
        FindingAuditionPanel panel(&ab);

        // Empty song: nothing to audition, the button is disabled.
        QVERIFY(!panel.auditionButton()->isEnabled());
        QVERIFY(panel.resultText().contains("nothing to audition"));

        const Composition s = song();
        const std::string before = toJson(s).dump();
        const analysis::Finding f = hangingFinding(s);
        QCOMPARE(f.location.position.substr(0, 2), std::string("3."));  // located in bar 3
        analysis::Finding wide = f;
        wide.location = analysis::songLocation(s);
        wide.location.startTick = wide.location.endTick = 0;  // song-wide, no ticks
        panel.setSong(s, {f, wide});
        QCOMPARE(panel.findingsList()->count(), 2);
        QVERIFY(panel.findingsList()->item(0)->text().contains("note.hanging") &&
                panel.findingsList()->item(0)->text().contains(QString::fromStdString(analysis::locationText(f.location))));
        QVERIFY(!panel.auditionButton()->isEnabled());
        panel.selectFinding(0);
        QVERIFY(panel.auditionButton()->isEnabled());

        // Audition: A = the song, B = the repaired copy, labelled, at bar 3, looping bars 3-4 with one bar either side.
        QTest::mouseClick(panel.auditionButton(), Qt::LeftButton);
        QVERIFY2(ab.loaded() && !ab.stale(), qPrintable(panel.resultText()));
        QCOMPARE(ab.sideLabel(AbSide::A), QString("before repair"));
        QCOMPARE(ab.sideLabel(AbSide::B), QString("after repair"));
        QCOMPARE(ab.active(), AbSide::A);
        QCOMPARE(toJson(ab.pair()->a).dump(), toJson(s).dump());
        const Note* na = noteById(ab.pair()->a, 500);
        const Note* nb = noteById(ab.pair()->b, 500);
        QVERIFY(na && nb && na->duration == Tick(16) * 480 && nb->start + nb->duration == Tick(12) * 480);
        {  // only the finding's note differs between the sides
            Composition b = ab.pair()->b;
            for (auto& tr : b.tracks)
                for (auto& n : tr.notes)
                    if (n.id == 500) n.duration = na->duration;
            QVERIFY(b.tracks.size() == ab.pair()->a.tracks.size());
            QVERIFY(b.tracks[0].notes == ab.pair()->a.tracks[0].notes);
            QVERIFY(b.tracks[1].notes == ab.pair()->a.tracks[1].notes);
        }
        QCOMPARE(ab.startBar(), 3);
        QVERIFY(atBarStart(s, ab.position(), 3));
        QCOMPARE(panel.loopFromBar(), 3);
        QCOMPARE(panel.loopToBar(), 4);
        QVERIFY(ab.loopRegion().has_value() && ab.loopRegion()->fromBar == 3 && ab.loopRegion()->toBar == 4 &&
                ab.loopRegion()->contextFromBar == 2 && ab.loopRegion()->contextToBar == 5);
        QVERIFY(panel.resultText().contains("note.hanging") && panel.resultText().contains("bars 3-4") &&
                panel.resultText().contains("before repair") && panel.resultText().contains("after repair"));
        qInfo().noquote() << "[LOGICAL]" << panel.resultText() << "|" << ab.describe();

        // Switch to B and back: the position stays at the finding's bar.
        const double pos = ab.position();
        QVERIFY(ab.switchTo(AbSide::B).ok());
        QCOMPARE(ab.active(), AbSide::B);
        QVERIFY(std::abs(ab.position() - pos) < 1e-6 && atBarStart(ab.pair()->b, ab.position(), 3));
        QVERIFY(ab.switchTo(AbSide::A).ok());
        QVERIFY(std::abs(ab.position() - pos) < 1e-6);

        // A song-wide finding is refused in words; the earlier audition stays loaded as it was.
        const std::string pairA = toJson(ab.pair()->a).dump(), pairB = toJson(ab.pair()->b).dump();
        panel.selectFinding(1);
        auto refused = panel.auditionSelected();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("finding.no_location"));
        QVERIFY(panel.resultText().contains("Nothing was loaded"));
        QVERIFY(ab.loaded() && toJson(ab.pair()->a).dump() == pairA && toJson(ab.pair()->b).dump() == pairB && ab.startBar() == 3);

        // A locked note: the repair's refusal (repair.locked), stated, nothing loaded.
        Composition locked = s;
        for (auto& n : locked.tracks[1].notes)
            if (n.id == 500) n.locked = true;
        panel.setSong(locked, {hangingFinding(locked)});
        panel.selectFinding(0);
        refused = panel.auditionSelected();
        QVERIFY(!refused.ok());
        QCOMPARE(refused.error().code, std::string("repair.locked"));
        QVERIFY(panel.resultText().contains("repair.locked") && panel.resultText().contains("Nothing was loaded"));
        QVERIFY(toJson(ab.pair()->b).dump() == pairB);

        // The song itself never changed.
        QCOMPARE(toJson(s).dump(), before);
    }

    // MG-3794 AC-1.
    void docked() {
        QTemporaryDir d;
        MainWindow w(studio(d));
        w.show();
        w.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        const QString file = hangingFile(d);
        QVERIFY(!file.isEmpty());
        QVERIFY(w.importMidiFile(file).ok());
        const std::string before = toJson(w.document()->comp()).dump();
        auto* panel = w.studioShell()->findingAudition();
        auto* dock = w.findChild<QDockWidget*>("dockFindingAudition");
        QVERIFY(panel && dock && dock->isAncestorOf(panel));
        dock->hide();
        QAction* show = w.findChild<QAction*>("actionShowFindingAudition");
        QVERIFY(show);
        QCOMPARE(w.keyActionMap()->keyboardPath("actionShowFindingAudition"), QString("Ctrl+Alt+F or Alt+V, P, A"));

        // The menu command, then the key.
        show->trigger();
        QTRY_VERIFY(panel->isVisible());
        QTRY_VERIFY(dock->isAncestorOf(QApplication::focusWidget()));
        dock->hide();
        QTest::keyClick(&w, Qt::Key_F, Qt::ControlModifier | Qt::AltModifier);
        QTRY_VERIFY(panel->isVisible());
        QTRY_VERIFY(dock->isAncestorOf(QApplication::focusWidget()));

        // The current song's finding, auditioned at its place.
        const int row = hangingRow(*panel);
        QVERIFY2(row >= 0, "the hanging note of the imported file is not listed");
        QVERIFY(!panel->auditionButton()->isEnabled());
        panel->selectFinding(row);
        QTest::mouseClick(panel->auditionButton(), Qt::LeftButton);
        AbAuditionController* own = panel->abPanel()->controller();
        QVERIFY2(own->loaded() && !own->stale(), qPrintable(panel->resultText()));
        QCOMPARE(toJson(own->pair()->a).dump(), before);
        QVERIFY(toJson(own->pair()->b).dump() != before);
        QCOMPARE(own->startBar(), 1);

        // A repair is only heard: no accept button and no accept key here.
        auto* accept = panel->findChild<QPushButton*>("abAuditionAccept");
        QVERIFY(accept && accept->isHidden());
        for (auto* key : panel->findChildren<QShortcut*>()) QVERIFY(!key->property("mgKeyId").toString().contains("accept", Qt::CaseInsensitive));

        // One pair at a time: the Compare A/B unloads this one, and the other way round.
        AbAuditionController* compare = w.studioShell()->compareDock()->abController();
        QVERIFY(compare != own && !compare->loaded());
        QVERIFY(compare->load(w.document()->comp(), w.document()->comp(), {}, "a", "b").ok());
        QVERIFY(compare->loaded() && !own->loaded());
        QCOMPARE(own->play().error().code, std::string("ab.not_loaded"));
        QVERIFY(panel->auditionSelected().ok());
        QVERIFY(own->loaded() && !compare->loaded());
        QVERIFY(own->switchTo(AbSide::B).ok());

        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        qInfo().noquote() << "[LOGICAL]" << panel->resultText();
    }

    // MG-3113: from bar 2 at zoom 1/4 on another track, Enter on the finding shows bar 40; Alt+Left brings the first view
    // back exactly; the song, the next undo step, the redo state and the selection are the same.
    void opensInRollAndReturns() {
        QTemporaryDir d;
        MainWindow w(studio(d));
        w.resize(1600, 1000);
        w.show();
        w.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(shell::Level::Professional));
        QVERIFY(s->switchTo(shell::Workspace::Edit));
        QVERIFY(w.importMidiFile(hangingFile(d, 40, 44 * 4)).ok());
        StudioDocument* doc = w.document();
        const std::string imported = toJson(doc->comp()).dump();
        QVERIFY(doc->apply("Add a part", [](Composition& c) {  // the step to undo, and the part being worked on
            Track t;
            t.id = c.allocateId();
            t.name = "Work";
            t.notes.push_back({c.allocateId(), 1920, 480, 64, 90});
            c.tracks.push_back(t);
            return okStatus();
        }));
        const StableId found = doc->comp().tracks[0].id, work = doc->comp().tracks[1].id;
        auto* roll = w.findChild<LayeredRollWidget*>();
        QVERIFY(roll);
        auto* panel = s->findingAudition();
        w.showPanel("dockFindingAudition");
        QTRY_VERIFY(panel->isVisible());
        const int row = hangingRow(*panel);
        QVERIFY(row >= 0);

        const auto lookAtBar2 = [&] {
            emit w.trackPanel()->trackActivated(work);
            roll::Viewport vp = roll->unfoldedViewport();
            vp.zoom = roll::Zoom{1, 4};
            vp.scrollX = vp.absX(1920);
            roll->restoreUnfoldedViewport(vp);
        };
        const auto barAtLeft = [&] { return doc->comp().timeMap.positionAt(roll->unfoldedViewport().firstTickAtX(0)).bar + 1; };
        lookAtBar2();
        const auto first = s->captureViewSession();
        QCOMPARE(barAtLeft(), 2);
        QCOMPARE(first.activeTrack, work);
        const std::string music = toJson(doc->comp()).dump();
        const auto selection = s->selection().tracks();
        QVERIFY(doc->canUndo() && !doc->canRedo());

        // Enter, with no rest before it; then Alt+Left from the list.
        panel->findingsList()->setFocus();
        panel->selectFinding(row);
        QCOMPARE(barAtLeft(), 2);  // choosing a finding does not move the view
        QTest::keyClick(panel->findingsList(), Qt::Key_Return);
        QCOMPARE(barAtLeft(), 40);
        const auto shown = s->captureViewSession();
        QCOMPARE(shown.activeTrack, found);
        QVERIFY(shown.zoomNum == 1 && shown.zoomDen == 4);
        const std::int64_t y = roll->unfoldedViewport().yOfPitch(72);
        QVERIFY(y >= 0 && y < roll->unfoldedViewport().height);  // the finding's note is in sight
        const auto back = [&] {
            const auto v = s->captureViewSession();
            return v.activeTrack == first.activeTrack && v.zoomNum == 1 && v.zoomDen == 4 && v.scrollX == first.scrollX && v.scrollY == first.scrollY;
        };
        QTest::keyClick(panel->findingsList(), Qt::Key_Left, Qt::AltModifier);
        QVERIFY2(back(), qPrintable(QString("Alt+Left shows bar %1").arg(barAtLeft())));

        // The same with the mouse.
        QListWidget* list = panel->findingsList();
        const QPoint at = list->visualItemRect(list->item(row)).center();
        QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, at);
        QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, at);
        QCOMPARE(barAtLeft(), 40);
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
        QVERIFY(back());

        QCOMPARE(toJson(doc->comp()).dump(), music);
        QCOMPARE(s->selection().tracks(), selection);
        QVERIFY(doc->canUndo() && !doc->canRedo());

        // A finding without a place: said in words, the view stays.
        analysis::Finding nowhere;
        nowhere.code = "song.any";
        panel->setSong(doc->comp(), {nowhere});
        panel->selectFinding(0);
        QCOMPARE(panel->openSelected().error().code, std::string("finding.no_location"));
        QVERIFY(panel->resultText().contains("no place in the song"));
        QVERIFY(back());

        doc->undo();  // still the step from before
        QCOMPARE(toJson(doc->comp()).dump(), imported);
    }

    // MG-4127 AC-1: back from a finding of another track, the two notes selected before are selected again, in the roll
    // and in the shared selection; the song and its undo are unchanged. Planted: with the scope change alone (no notes
    // kept with the place), the roll holds none after Alt+Left.
    void returnKeepsNotes() { returnFromFinding(Return::Keeps); }
    // MG-4127 AC-2: a note deleted while the finding is shown is left out; a note chosen meanwhile is not overridden.
    void returnLeavesOutDeleted() {
        returnFromFinding(Return::Deleted);
        if (QTest::currentTestFailed()) return;
        returnFromFinding(Return::ChosenElse);
    }
    // MG-4127 AC-3: while the finding is shown, the roll, the shared selection and the inspector name the same notes;
    // a finding of the same track drops nothing. Planted: without the announcement the shared selection and the
    // inspector still name two notes while the roll shows none.
    // MG-4127 AC-3 (T013): a note the person chose while the finding was shown, still editable after going back, stays
    // selected and is not replaced by the remembered notes. Planted (spec-handover planted-4127-force.patch, studio_shell.cpp): the
    // remembered notes are always restored and the person's choice is lost.
    void returnKeepsNewChoice() { returnFromFinding(Return::ChosenKept); }

    // MG-4127 edge case 3 (T018): a second finding opened from the first; each of two returns selects what was selected before
    // that step. Planted (planted-4127-second-return-forgets.patch): the note brought back at the first finding counts as a
    // new choice, so the second return selects nothing.
    void twoFindingsTwoReturns() { returnFromFinding(Return::SecondFinding); }
    // MG-4127 edge case 4 (T019): the part with the remembered notes is deleted while the finding is shown: none of them is
    // selected and the view returns. Planted (planted-4127-deleted-track-view-stays.patch): the view stays at the finding.
    void returnWithoutDeletedTrack() { returnFromFinding(Return::DeletedTrack); }

    void rollAndInspectorAgree() {
        returnFromFinding(Return::Agree);
        if (QTest::currentTestFailed()) return;
        returnFromFinding(Return::SameTrack);
    }

    // MG-3794 AC-2.
    void refreshesOnRevision() {
        QTemporaryDir d;
        MainWindow w(studio(d));
        w.show();
        QVERIFY(w.importMidiFile(hangingFile(d)).ok());
        auto* panel = w.studioShell()->findingAudition();
        w.showPanel("dockFindingAudition");
        QTRY_VERIFY(panel->isVisible());
        AbAuditionController* ab = panel->abPanel()->controller();
        StudioDocument* doc = w.document();
        const auto edit = [doc](const std::function<void(Track&)>& change) {
            return doc->apply("edit", [&change](Composition& c) {
                change(c.tracks[0]);
                return okStatus();
            });
        };
        const auto hanging = [](Track& t) -> Note& {
            return *std::find_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.pitch == 72; });
        };
        panel->selectFinding(hangingRow(*panel));
        QVERIFY(panel->auditionSelected().ok());
        QVERIFY(ab->play().ok());

        // A change notice with the same song keeps the pair and the choice.
        emit doc->changed();
        panel->refreshNow();
        QVERIFY(!ab->stale() && panel->selectedFinding() == hangingRow(*panel));

        // An edit elsewhere: stale at once, refused; the finding is still there and stays chosen.
        QVERIFY(edit([](Track& t) { t.notes.back().velocity = 33; }));
        QVERIFY(ab->stale() && !ab->playing());
        QCOMPARE(ab->play().error().code, std::string("ab.stale"));
        QCOMPARE(ab->switchTo(AbSide::B).error().code, std::string("ab.stale"));
        QTRY_VERIFY(!panel->refreshPending());
        QVERIFY(panel->resultText().contains("The song changed"));
        QCOMPARE(panel->selectedFinding(), hangingRow(*panel));
        QVERIFY(panel->auditionSelected().ok());
        QCOMPARE(toJson(ab->pair()->a).dump(), toJson(doc->comp()).dump());

        // Undo: the older pair is refused; an audition asked at once is made from the song shown now.
        doc->undo();
        QVERIFY(ab->stale() && panel->refreshPending());
        QVERIFY(panel->auditionSelected().ok());
        QCOMPARE(toJson(ab->pair()->a).dump(), toJson(doc->comp()).dump());

        // The note is ended by hand: its finding is gone, nothing is chosen, and an audition asked at once is refused.
        QVERIFY(edit([&hanging](Track& t) { hanging(t).duration = 480; }));
        QCOMPARE(panel->auditionSelected().error().code, std::string("finding.none"));
        QVERIFY(ab->stale());
        QCOMPARE(panel->selectedFinding(), -1);
        QVERIFY(!panel->auditionButton()->isEnabled());

        // Hidden, another song: nothing is worked out until the panel is shown; then the list is the new song's.
        auto* dock = w.findChild<QDockWidget*>("dockFindingAudition");
        dock->hide();
        doc->loadSong(song(), "another song");
        QTest::qWait(250);
        QVERIFY(panel->refreshPending());
        w.showPanel("dockFindingAudition");
        QTRY_VERIFY(!panel->refreshPending());
        QCOMPARE(hangingRow(*panel), -1);  // this song has no import details: not estimable
        QVERIFY(panel->findingsList()->count() > 0 && panel->findingsList()->item(0)->text().contains("not estimable"));

        // Undo back to the imported song finds its details again.
        for (int i = 0; i < 3 && hangingRow(*panel) < 0; ++i) {
            doc->undo();
            panel->refreshNow();
        }
        QVERIFY(hangingRow(*panel) >= 0);
    }
};

MG_QTEST_MAIN(test_finding_audition, TestFindingAudition)
#include "test_finding_audition.moc"
