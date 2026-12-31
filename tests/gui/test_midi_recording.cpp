// MG-522 MIDI recording (MOCK input through MG-521's MockMidiInputPort; no device, no driver; real-device recording is
// owner-pending). Explicit record arm, takes captured from input timestamps, quantize preview, one document step per
// kept take (one workspace version when attached), exact undo, and no change to locked material.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "mainwindow.h"
#include "midi_recorder.h"
#include "midigenesis/qt/midi_devices.h"
#include "take_review_dialog.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MockMidiInputPort;

namespace {
MainWindow::Options opts(QTemporaryDir& d, MockMidiInputPort** mock, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = workspace;
    o.midiInputPortFactory = [mock] {
        auto p = std::make_unique<MockMidiInputPort>();
        p->setDevices({"Keys A"});
        *mock = p.get();
        return std::unique_ptr<qt::MidiInputPort>(std::move(p));
    };
    return o;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Piano";
    a.notes.push_back({c.allocateId(), 0, 240, 48, 80});
    Note locked{c.allocateId(), 1920, 480, 50, 80};
    locked.locked = true;
    a.notes.push_back(locked);
    c.tracks.push_back(a);
    Track b;
    b.id = c.allocateId();
    b.name = "Locked strings";
    b.channel = 1;
    b.locked = true;
    b.notes.push_back({c.allocateId(), 0, 480, 60, 80});
    c.tracks.push_back(b);
    return c;
}
std::string json(StudioDocument* d) { return toJson(d->comp()).dump(); }
// Walks the whole undo history and back. Undoing past the step that created the armed track clears the arm (the
// track no longer exists then), so the helper re-arms the same track afterwards; the song is unchanged either way.
MidiRecorder* gRecorder = nullptr;
int undoDepth(StudioDocument* doc) {
    const StableId armed = gRecorder ? gRecorder->armedTrack() : 0;
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    if (armed && gRecorder && !gRecorder->armed()) gRecorder->arm(armed);
    return n;
}
qint64 tokenSequence(const QString& token) { return token.section('-', 1, 1).toLongLong(); }  // "w1-<sequence>-<hash>"
void play(MockMidiInputPort* m, std::int64_t origin, int pitch, std::int64_t onMs, std::int64_t offMs, int vel = 100) {
    m->inject(midi::live::packShort(0x90, pitch, vel), origin + onMs);
    m->inject(midi::live::packShort(0x80, pitch, 0), origin + offMs);
}
// Records three notes (0-400, 500-900, 1000-1400 ms) into the armed track and stops.
void recordTake(MainWindow& w, MockMidiInputPort* mock) {
    auto* rec = w.midiRecorder();
    QString err;
    QVERIFY2(rec->start(&err), qPrintable(err));
    const auto o = rec->originMs();
    play(mock, o, 60, 0, 400);
    play(mock, o, 62, 500, 900, 90);
    play(mock, o, 64, 1000, 1400, 80);
    QCoreApplication::processEvents();
    QVERIFY(rec->stop());
}
// MG-5279: the window with a song of three tracks, the input connected, and the person's menu actions and review buttons.
struct Desk {
    QTemporaryDir d;
    MockMidiInputPort* mock = nullptr;
    MainWindow w{opts(d, &mock)};
    StudioDocument* doc = w.document();
    MidiRecorder* rec = w.midiRecorder();
    StableId piano = 0, bass = 0;
    Desk() {
        gRecorder = rec;
        Composition c = piece();
        c.title = "First song";
        c.tracks[0].notes.pop_back();  // no locked note: the track can be deleted
        Track b;
        b.id = c.allocateId();
        b.name = "Bass";
        b.channel = 2;
        c.tracks.push_back(b);
        piano = c.tracks[0].id;
        bass = b.id;
        doc->setComposition(c, "test");
        (void)w.midiInput()->choose("Keys A");
    }
    void press(const char* action) { w.findChild<QAction*>(QLatin1String(action))->trigger(); }
    void arm(StableId track) {  // the menu's switch: off first when a track is armed
        if (rec->armed()) press("actionRecordArm");
        w.pianoRoll()->setTrack(track);
        press("actionRecordArm");
    }
    void playThree() {
        press("actionRecord");
        const auto o = rec->originMs();
        play(mock, o, 60, 0, 400);
        play(mock, o, 62, 500, 900, 90);
        play(mock, o, 64, 1000, 1400, 80);
        QCoreApplication::processEvents();
    }
    StableId add(const QString& name) {
        StableId id = 0;
        (void)doc->apply("add track", [&](Composition& c) {
            Track t;
            id = t.id = c.allocateId();
            t.name = name.toStdString();
            t.channel = 3;
            c.tracks.push_back(t);
            return okStatus();
        });
        return id;
    }
    bool shown(const char* button) {
        const auto* b = review()->findChild<QPushButton*>(QLatin1String(button));
        return b && b->isVisible();
    }
    QWidget* review() { return w.takeReviewDialog(); }
    void click(const char* button) {
        if (auto* b = review()->findChild<QPushButton*>(QLatin1String(button))) b->click();
    }
    QString said() {
        QStringList all;
        for (const QLabel* l : review()->findChildren<QLabel*>()) all << l->text();
        return all.join(QLatin1Char('\n'));
    }
    std::size_t notes(StableId track) const {
        for (const auto& t : doc->comp().tracks)
            if (t.id == track) return t.notes.size();
        return 999;
    }
};
}  // namespace

class TestMidiRecording : public QObject {
    Q_OBJECT
private slots:
    void countInPlaysClickThenTakeStarts() {  // MG-1573 (CAP-0204 AC-1): click sink, delayed origin, stop during count-in
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        const std::string before = json(w.document());
        auto* rec = w.midiRecorder();
        QCOMPARE(rec->countIn().bars, 0);  // default off: MG-522 behaviour unchanged
        QVERIFY(w.findChild<QAction*>("actionCountIn1"));
        QVERIFY(w.findChild<QAction*>("actionCountInDrums"));
        w.findChild<QAction*>("actionCountIn1")->trigger();
        QCOMPARE(rec->countIn().bars, 1);
        int clicks = -1, stops = 0;
        rec->setClickSink([&](const Composition& c) { clicks = c.tracks.empty() ? 0 : int(c.tracks[0].notes.size()); return true; },
                          [&] { ++stops; });
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        QString err;
        const std::int64_t pressed = w.midiInput()->clockMs();
        QVERIFY2(rec->start(&err), qPrintable(err));
        QCOMPARE(clicks, 4);  // 1 bar of 4/4
        QCOMPARE(rec->countInMs(), std::int64_t(2000));
        QVERIFY(rec->originMs() >= pressed + 2000);
        QVERIFY(rec->statusText().contains("Count-in: 1 bar"));
        QVERIFY(rec->inCountIn());
        play(mock, pressed, 70, 10, 200);  // played during the count-in
        QCoreApplication::processEvents();
        QVERIFY(!rec->stop(&err));  // stopped during the count-in: nothing kept
        QVERIFY(err.contains("count-in"));
        QCOMPARE(stops, 1);
        QVERIFY(!rec->hasPendingTake());
        QCOMPARE(json(w.document()), before);
        w.findChild<QAction*>("actionCountIn0")->trigger();
        QCOMPARE(rec->countIn().bars, 0);
    }

    void armAndStartAreExplicit() {  // US1, FR-001, FR-002, SC-001
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        const std::string before = json(w.document());
        auto* rec = w.midiRecorder();
        QString err;
        QVERIFY(!rec->armed());
        QVERIFY(!rec->start(&err));  // nothing armed
        QVERIFY(err.contains("Arm a track first"));
        QVERIFY(!rec->arm(w.document()->comp().tracks[1].id, &err));  // locked track
        QVERIFY(err.contains("locked"));
        QVERIFY(!rec->arm(987654, &err));
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id, &err));
        QVERIFY(!rec->start(&err));  // no connected input
        QVERIFY(err.contains("Choose a MIDI input first"));
        // Playing without Record captures nothing.
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        play(mock, 0, 72, 0, 100);
        QCoreApplication::processEvents();
        QVERIFY(!rec->hasPendingTake());
        QCOMPARE(json(w.document()), before);
        QVERIFY(rec->start(&err));
        QVERIFY(rec->recording());
        QVERIFY(!rec->start(&err));  // already recording
        rec->disarm();               // disarming while recording stops first
        QVERIFY(!rec->recording());
        QVERIFY(!rec->armed());
        QCOMPARE(json(w.document()), before);
    }

    void recordsTimestampsIntoTheArmedTrack() {  // US1, FR-003, FR-004, SC-004
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        const std::string before = json(w.document());
        const int undo = undoDepth(w.document());
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        QVERIFY(w.midiRecorder()->arm(w.document()->comp().tracks[0].id));
        recordTake(w, mock);
        const auto& take = w.midiRecorder()->pendingTake();
        QCOMPARE(int(take.size()), 3);
        QCOMPARE(take[0].start, Tick(0));
        QCOMPARE(take[1].start, Tick(480));
        QCOMPARE(take[2].start, Tick(960));
        QCOMPARE(take[0].duration, Tick(384));
        QCOMPARE(take[1].velocity, 90);
        QCOMPARE(json(w.document()), before);  // a pending take changes nothing
        QCOMPARE(undoDepth(w.document()), undo);
        // A key held at stop ends at the stop time.
        w.midiRecorder()->discard();
        auto* rec = w.midiRecorder();
        QVERIFY(rec->start());
        mock->inject(midi::live::packShort(0x90, 67, 100), rec->originMs() + 200);
        QCoreApplication::processEvents();
        QVERIFY(rec->stop());
        QCOMPARE(int(rec->pendingTake().size()), 1);
        QVERIFY(rec->pendingTake()[0].duration >= 1);
        // An empty take leaves nothing pending.
        rec->discard();
        QVERIFY(rec->start());
        QString err;
        QVERIFY(!rec->stop(&err));
        QVERIFY(err.contains("Nothing was recorded"));
        QVERIFY(!rec->hasPendingTake());
    }

    void previewKeepAndExactUndo() {  // US2, FR-005..FR-007, FR-009, SC-002
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        auto* doc = w.document();
        const std::string before = json(doc);
        const int undo = undoDepth(doc);
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(doc->comp().tracks[0].id));
        rec->setStartTickProvider([] { return Tick(15); });  // off-grid start so quantizing moves notes
        recordTake(w, mock);
        const auto q = rec->quantizedPreview(240, 100);
        QCOMPARE(q[0].start, Tick(0));
        QCOMPARE(q[1].start, Tick(480));
        QCOMPARE(rec->pendingTake()[1].start, Tick(495));  // raw take unchanged by the preview
        QCOMPARE(json(doc), before);                       // preview never edits the song
        // Discard: nothing changes.
        rec->discard();
        QVERIFY(!rec->hasPendingTake());
        QCOMPARE(json(doc), before);
        QCOMPARE(undoDepth(doc), undo);
        // Keep (raw): exactly one step that adds exactly the take.
        recordTake(w, mock);
        QString keepErr;
        QVERIFY2(rec->keep(false, 240, 100, &keepErr), qPrintable(keepErr));
        QCOMPARE(undoDepth(doc), undo + 1);
        QCOMPARE(int(doc->comp().tracks[0].notes.size()), 2 + 3);
        QVERIFY(!rec->hasPendingTake());
        doc->undo();
        QCOMPARE(json(doc), before);  // byte-exact undo
        // Keep quantized adds the quantized onsets.
        recordTake(w, mock);
        QVERIFY(rec->keep(true, 240, 100));
        bool found480 = false;
        for (const auto& n : doc->comp().tracks[0].notes) found480 = found480 || (n.start == 480 && n.pitch == 62);
        QVERIFY(found480);
        doc->undo();
        QCOMPARE(json(doc), before);
    }

    void lockedMaterialIsNeverChanged() {  // US3, FR-008, SC-003
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        auto* doc = w.document();
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        const StableId piano = doc->comp().tracks[0].id;
        QVERIFY(rec->arm(piano));
        // Locked notes on the target track and the locked track stay byte-identical after a kept take.
        const Note lockedNote = doc->comp().tracks[0].notes[1];
        const Track lockedTrack = doc->comp().tracks[1];
        recordTake(w, mock);
        QVERIFY(rec->keep(false, 240, 100));
        bool kept = false;
        for (const auto& n : doc->comp().tracks[0].notes) kept = kept || n == lockedNote;
        QVERIFY(kept);
        QVERIFY(doc->comp().tracks[1] == lockedTrack);
        // The armed track is locked after arming: start and keep are refused, the song is unchanged.
        recordTake(w, mock);  // pending take
        const int undo = undoDepth(doc) + 1;  // measured before locking (the helper re-arms, which a locked track refuses)
        QVERIFY(doc->apply("lock", [piano](Composition& c) {
            for (auto& t : c.tracks)
                if (t.id == piano) t.locked = true;
            return okStatus();
        }));
        const std::string lockedJson = json(doc);
        QString err;
        QVERIFY(!rec->keep(false, 240, 100, &err));
        QVERIFY(err.contains("locked"));
        QVERIFY(rec->hasPendingTake());  // still reviewable; nothing written
        rec->discard();
        QVERIFY(!rec->start(&err));
        QVERIFY(err.contains("locked"));
        QCOMPARE(json(doc), lockedJson);
        QCOMPARE(undoDepth(doc), undo);  // no step besides the lock itself
    }

    void inputLostKeepsTheTakeForReview() {  // FR-010
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        const std::string before = json(w.document());
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        QVERIFY(rec->start());
        play(mock, rec->originMs(), 60, 0, 300);
        mock->inject(midi::live::packShort(0x90, 64, 100), rec->originMs() + 400);  // still held when the cable goes
        QCoreApplication::processEvents();
        mock->unplug();
        QTRY_VERIFY(!rec->recording());
        QVERIFY(rec->hasPendingTake());
        QVERIFY(rec->inputLost());
        QCOMPARE(int(rec->pendingTake().size()), 2);
        QVERIFY(rec->statusText().contains("input lost"));
        QCOMPARE(json(w.document()), before);  // nothing kept automatically
    }

    void songEditedWhileTakePendingAndTrackDeleted() {  // edge cases
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        auto* doc = w.document();
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(doc->comp().tracks[0].id));
        recordTake(w, mock);
        QVERIFY(doc->apply("rename", [](Composition& c) { c.title = "Edited meanwhile"; return okStatus(); }));
        const int undo = undoDepth(doc);
        QVERIFY(rec->keep(false, 240, 100));  // added to the current song as one step
        QCOMPARE(QString::fromStdString(doc->comp().title), QString("Edited meanwhile"));
        QCOMPARE(undoDepth(doc), undo + 1);
        // The armed track holds a locked note, so it cannot be deleted, and it stays armed.
        const auto deleteFirst = [](Composition& c) { c.tracks.erase(c.tracks.begin()); return okStatus(); };
        QVERIFY(!doc->apply("delete track", deleteFirst));
        QCOMPARE(int(doc->comp().tracks.size()), 2);
        QVERIFY(rec->armed());
        // Deleting the armed track clears the arm.
        QVERIFY(doc->apply("unlock", [](Composition& c) { for (auto& n : c.tracks[0].notes) n.locked = false; return okStatus(); }));
        QVERIFY(rec->armed());
        QVERIFY(doc->apply("delete track", deleteFirst));
        QVERIFY(!rec->armed());
    }

    void attachedWorkspaceOneVersionPerTake() {  // FR-006, FR-007 in a song workspace (MG-327 bridge)
        QTemporaryDir d;
        QTemporaryDir ws;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock, ws.path()));
        gRecorder = w.midiRecorder();
        auto* doc = w.document();
        QVERIFY(doc->attached());
        doc->setComposition(piece(), "seed");
        const std::string before = json(doc);
        const qint64 seq = tokenSequence(doc->revisionToken());
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(doc->comp().tracks[0].id));
        recordTake(w, mock);
        QCOMPARE(tokenSequence(doc->revisionToken()), seq);  // pending: no version
        QVERIFY(rec->keep(false, 240, 100));
        QCOMPARE(tokenSequence(doc->revisionToken()), seq + 1);  // exactly one version
        auto hist = doc->workspaceService()->history("main", 1);  // T014: labelled, authored by the person
        QVERIFY(hist.ok() && !hist.value().empty());
        QCOMPARE(QString::fromStdString(hist.value().front().record.reason), QString("Record notes"));
        QCOMPARE(QString::fromStdString(hist.value().front().record.author), QString("user"));
        QCOMPARE(int(doc->comp().tracks[0].notes.size()), 5);
        doc->undo();  // an appended version that restores the earlier content
        QCOMPARE(json(doc), before);
    }

    void takeStartsAtTheSongPlayhead() {  // T013, spec Assumptions
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        auto* rec = w.midiRecorder();
        QVERIFY(rec->arm(w.document()->comp().tracks[0].id));
        w.togglePlayback();  // the song takes the transport (logical playback, no device)
        QVERIFY(w.transport()->isOwner(transport::TransportOwner::Song));
        w.transport()->pause();
        w.transport()->seek(1.0);  // 1 s at 120 BPM = tick 960
        recordTake(w, mock);
        QCOMPARE(rec->pendingStartTick(), Tick(960));
        QCOMPARE(rec->pendingTake()[0].start, Tick(960));
        rec->discard();
        w.transport()->release(transport::TransportOwner::Song);  // no song owner: takes start at the beginning
        recordTake(w, mock);
        QCOMPARE(rec->pendingStartTick(), Tick(0));
    }

    void menuAndReviewDialog() {  // US4, FR-011
        QTemporaryDir d;
        MockMidiInputPort* mock = nullptr;
        MainWindow w(opts(d, &mock));
        gRecorder = w.midiRecorder();
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        auto* arm = w.findChild<QAction*>("actionRecordArm");
        auto* record = w.findChild<QAction*>("actionRecord");
        QVERIFY(arm && record);
        QVERIFY(arm->isCheckable());
        QCOMPARE(record->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
        QVERIFY(w.midiInput()->choose("Keys A").ok());
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        arm->trigger();  // arms the roll's active track
        QVERIFY(arm->isChecked());
        QCOMPARE(w.midiRecorder()->armedTrack(), w.document()->comp().tracks[0].id);
        record->trigger();  // start
        QVERIFY(w.midiRecorder()->recording());
        QVERIFY(w.statusText().contains("Recording into Piano"));
        play(mock, w.midiRecorder()->originMs(), 60, 0, 400);
        QCoreApplication::processEvents();
        record->trigger();  // stop -> review
        auto* dlg = w.takeReviewDialog();
        QVERIFY(dlg && dlg->isVisible());
        for (const char* name : {"takeQuantizeGrid", "takeQuantizeStrength", "takePreview", "takeKeep", "takeKeepQuantized", "takeDiscard"})
            QVERIFY2(dlg->findChild<QWidget*>(name), name);
        QCOMPARE(dlg->findChild<QComboBox*>("takeQuantizeGrid")->currentText(), QString("1/16"));
        QCOMPARE(dlg->findChild<QSpinBox*>("takeQuantizeStrength")->value(), 100);
        const auto defects = namingDefects(dlg);
        for (const auto& df : defects) qWarning("%s %s", qPrintable(df.rule), qPrintable(df.path));
        QVERIFY(defects.isEmpty());
        const int undo = undoDepth(w.document());
        dlg->findChild<QPushButton*>("takeKeep")->click();
        QCOMPARE(undoDepth(w.document()), undo + 1);
        QVERIFY(!dlg->isVisible());
        arm->trigger();  // disarm
        QVERIFY(!w.midiRecorder()->armed());
    }

    void keptAfterDisarm() {  // MG-5279 US1, FR-001..FR-003, FR-007
        Desk s;
        s.arm(s.piano);
        const std::string before = json(s.doc);
        // Switched off while the recording runs: it ends, waits, and is kept as one step.
        s.playThree();
        s.press("actionRecordArm");
        QVERIFY(!s.rec->armed() && !s.rec->recording() && s.rec->hasPendingTake());
        s.click("takeKeep");
        QVERIFY2(!s.rec->hasPendingTake(), qPrintable(s.said()));
        QCOMPARE(s.notes(s.piano), std::size_t(1 + 3));
        QVERIFY(!s.rec->armed());
        s.doc->undo();
        QCOMPARE(json(s.doc), before);
        // Switched off while the take waits: kept quantized.
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        s.press("actionRecordArm");
        QVERIFY(!s.rec->armed() && s.rec->hasPendingTake());
        s.click("takeKeepQuantized");
        QVERIFY2(!s.rec->hasPendingTake(), qPrintable(s.said()));
        QCOMPARE(s.notes(s.piano), std::size_t(1 + 3));
        QVERIFY(!s.rec->armed());
    }

    void keptAfterArmingAnother() {  // MG-5279 US2, FR-002, FR-003, FR-006
        Desk s;
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        s.arm(s.bass);
        QCOMPARE(s.rec->armedTrack(), s.bass);
        s.click("takeKeep");
        QCOMPARE(s.notes(s.piano), std::size_t(1 + 3));
        QCOMPARE(s.notes(s.bass), std::size_t(0));
        QCOMPARE(s.rec->armedTrack(), s.bass);
        // Another track armed while the recording runs: the text at its end names the track of the take.
        s.arm(s.piano);
        s.playThree();
        QVERIFY(s.rec->arm(s.bass));
        s.press("actionRecord");
        QVERIFY2(s.rec->statusText().contains("Piano") && !s.rec->statusText().contains("Bass"), qPrintable(s.rec->statusText()));
        s.click("takeKeep");
        QCOMPARE(s.notes(s.piano), std::size_t(1 + 6));
        QCOMPARE(s.notes(s.bass), std::size_t(0));
    }

    void waitsWhenGoneOrLocked() {  // MG-5279 US3, FR-004, FR-005
        Desk s;
        const auto refused = [&s](const char* words) {
            const std::string before = json(s.doc);
            s.click("takeKeep");
            return s.said().contains(QLatin1String(words)) && json(s.doc) == before && s.rec->pendingTake().size() == 3 ? QString() : s.said();
        };
        const auto keptNow = [&s] {
            s.click("takeKeep");
            const bool ok = !s.rec->hasPendingTake() && s.notes(s.piano) == 1 + 3;
            s.doc->undo();
            return ok ? QString() : s.said();
        };
        // The track is deleted; Undo brings it back. Another track is armed meanwhile and gets nothing.
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        QVERIFY(s.doc->apply("delete track", [](Composition& c) { c.tracks.erase(c.tracks.begin()); return okStatus(); }));
        s.arm(s.bass);
        QCOMPARE(refused("The track \"Piano\" is no longer in the song. The recording waits: bring the track back with Undo or Redo, or arm another one"), QString());
        s.doc->undo();
        QCOMPARE(keptNow(), QString());
        // The track is locked, then unlocked.
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        QVERIFY(s.doc->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        s.press("actionRecordArm");
        QCOMPARE(refused("The track is locked: the recording was not written."), QString());
        s.doc->undo();
        QCOMPARE(keptNow(), QString());
        // Another song with a track of the same number; Undo brings the first one back.
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        Composition other = piece();
        other.title = "Second song";
        QVERIFY(s.doc->loadSong(other, "open").ok());
        QCOMPARE(s.doc->comp().tracks[0].id, s.piano);
        QCOMPARE(refused("This recording was played for \"First song\", and another song is open now."), QString());
        s.doc->undo();
        QCOMPARE(QString::fromStdString(s.doc->comp().title), QStringLiteral("First song"));
        QCOMPARE(keptNow(), QString());
    }

    // MG-5279 FR-008: Undo takes the take's track out, and the next new track gets its number.
    void newTrackWithTheSameNumber_data() {
        QTest::addColumn<QString>("name");
        QTest::newRow("another name") << "Strings";
        QTest::newRow("the same name") << "Lead";
    }
    void newTrackWithTheSameNumber() {
        QFETCH(QString, name);
        Desk s;
        const StableId lead = s.add("Lead");
        s.arm(lead);
        s.playThree();
        s.press("actionRecord");
        s.doc->undo();
        QCOMPARE(s.notes(lead), std::size_t(999));
        s.doc->redo();  // the very state of before: it is the take's track again
        QVERIFY(!s.shown("takeUseArmed"));
        s.click("takeKeep");
        QVERIFY2(!s.rec->hasPendingTake(), qPrintable(s.said()));
        QCOMPARE(s.notes(lead), std::size_t(3));
        s.doc->undo();

        s.arm(lead);
        s.playThree();
        s.press("actionRecord");
        s.doc->undo();
        QCOMPARE(s.add(name), lead);
        const std::string before = json(s.doc);
        s.click("takeKeep");
        QCOMPARE(json(s.doc), before);
        QCOMPARE(s.rec->pendingTake().size(), std::size_t(3));
        QVERIFY2(s.said().contains("The track \"Lead\" is no longer in the song. The recording waits: bring the track back with Undo or Redo, or arm another one"), qPrintable(s.said()));
        // The way on that the text names: nothing is written before Keep is pressed again.
        QVERIFY(s.shown("takeUseArmed"));
        s.click("takeUseArmed");
        QVERIFY2(s.said().contains("Arm a track first"), qPrintable(s.said()));
        s.arm(s.bass);
        s.click("takeUseArmed");
        QCOMPARE(json(s.doc), before);
        QVERIFY2(s.said().contains("The recording is now for the track \"Bass\""), qPrintable(s.said()));
        QVERIFY(!s.shown("takeUseArmed"));
        s.click("takeKeep");
        QVERIFY2(!s.rec->hasPendingTake(), qPrintable(s.said()));
        QCOMPARE(s.notes(s.bass), std::size_t(3));
        QCOMPARE(s.notes(lead), std::size_t(0));
    }

    // MG-5279 FR-009: the project file comes back as a new version of a song folder. It isn't certain that this is the
    // song of the take, so the person says where the notes go.
    void keptInAnotherSong() {
        Desk s;
        const QString file = s.d.filePath("first.mgproj");
        QVERIFY(s.doc->save(file).ok());
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        s.doc->setOtherSongQuestion({});  // MG-4499: the window would ask about the take first; here it goes on waiting
        QVERIFY(s.doc->attachWorkspace(s.d.filePath("Folder song"), "Folder song").ok());
        QVERIFY(s.doc->load(file).ok());
        s.click("takeKeep");
        QVERIFY2(s.said().contains("another song is open now"), qPrintable(s.said()));
        QCOMPARE(s.notes(s.piano), std::size_t(1));
        s.arm(s.piano);
        s.click("takeUseArmed");
        s.click("takeKeep");
        QVERIFY2(!s.rec->hasPendingTake(), qPrintable(s.said()));
        QCOMPARE(s.notes(s.piano), std::size_t(1 + 3));
    }

    void keptWithTheBeatsOfAnotherSong() {  // MG-5279 FR-009: a song with other ticks for a beat
        Desk s;
        s.arm(s.piano);
        s.playThree();
        s.press("actionRecord");
        const std::vector<Note> take = s.rec->pendingTake();
        Composition fine = piece();
        fine.title = "Fine song";
        fine.timeMap = TimeMap{960};
        QVERIFY(s.doc->loadSong(fine, "open").ok());
        s.arm(fine.tracks[0].id);
        const auto before = s.doc->comp().tracks[0].notes;
        s.click("takeKeep");
        s.click("takeUseArmed");
        QCOMPARE(s.rec->pendingTake().size(), take.size());
        QCOMPARE(s.rec->pendingTake()[1].duration, take[1].duration * 2);  // the same beats
        s.click("takeKeep");
        QCOMPARE(s.doc->comp().tracks[0].notes.size(), before.size() + 3);
    }
};

MG_QTEST_MAIN(test_midi_recording, TestMidiRecording)
#include "test_midi_recording.moc"
