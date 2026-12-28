// MG-4461: closing the studio asks about a recorded take that was neither kept nor discarded (real window, mock MIDI input, offscreen).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "mainwindow.h"
#include "midi_recorder.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "take_review_dialog.h"

using namespace mg;
using namespace mg::gui;
using mg::qt::MockMidiInputPort;

namespace {
MainWindow::Options opts(QTemporaryDir& d, MockMidiInputPort** mock, const QString& folder, int autosaveMs) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = autosaveMs;
    o.audioDevice = false;
    o.workspaceDir = folder;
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
    c.title = "Morning song";
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Piano";
    a.notes.push_back({c.allocateId(), 0, 240, 48, 80});
    c.tracks.push_back(a);
    return c;
}

// A person who answers the question about the take, once for each close, and notes what stands there.
struct Person {
    QString press;  // the words on a button; "Enter" or "Escape" for the key
    QStringList asked;
    QTimer watch;
    Person() {
        QObject::connect(&watch, &QTimer::timeout, &watch, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box->objectName() != QLatin1String("recordedTakeDropBox")) return;
            asked << box->text();
            if (press == QLatin1String("Enter") || press == QLatin1String("Escape")) {
                QTest::keyClick(box, press == QLatin1String("Enter") ? Qt::Key_Return : Qt::Key_Escape);
                return;
            }
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove('&') == press) {
                    b->click();
                    return;
                }
            asked << QStringLiteral("no button \"%1\"").arg(press);
            box->reject();
        });
        watch.start(20);
    }
};

struct Studio {
    QTemporaryDir d;
    bool folder;
    MockMidiInputPort* mock = nullptr;
    std::unique_ptr<MainWindow> w;
    Person person;
    int saveAsked = 0, saveAnswer = 0;  // the question about an unsaved song: 0 save, 2 cancel
    explicit Studio(bool inFolder, int autosaveMs = 0) : folder(inFolder) {
        w = std::make_unique<MainWindow>(opts(d, &mock, folder ? d.filePath("Morning song") : QString(), autosaveMs));
        w->show();
        w->document()->setComposition(piece(), "test");
        if (!folder) (void)w->document()->save(file());
        w->setCloseDecider([this] { ++saveAsked; return saveAnswer; });
        (void)w->midiInput()->choose("Keys A");
        w->pianoRoll()->setTrack(piano());
        press("actionRecordArm");
    }
    QString file() const { return d.filePath("morning.mgproj"); }
    StableId piano() const { return w->document()->comp().tracks[0].id; }
    MidiRecorder* rec() const { return w->midiRecorder(); }
    void press(const char* action) { w->findChild<QAction*>(QLatin1String(action))->trigger(); }
    void note(int pitch, int on, int off, int velocity) {
        const auto o = rec()->originMs();
        mock->inject(midi::live::packShort(0x90, pitch, velocity), o + on);
        mock->inject(midi::live::packShort(0x80, pitch, 0), o + off);
    }
    void playThree() {  // off the beat, so that a quantized take differs from the one played
        press("actionRecord");
        note(60, 30, 400, 100);
        note(62, 540, 900, 90);
        note(64, 1070, 1400, 80);
        QCoreApplication::processEvents();
    }
    QString status() const { return w->statusBar()->currentMessage(); }
    std::string notes() const { return toJson(w->document()->comp()).dump(); }
    std::string reopened() {
        w.reset();
        StudioDocument doc;
        const Status st = folder ? doc.attachWorkspace(d.filePath("Morning song"), {}) : doc.load(file());
        return st.ok() ? toJson(doc.comp()).dump() : st.error().message;
    }
};
}  // namespace

class TestCloseAsksAboutATake : public QObject {
    Q_OBJECT
private slots:
    void waitingTakeIsAskedAbout_data() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("song file") << false;
        QTest::newRow("song folder") << true;
    }
    void waitingTakeIsAskedAbout() {  // FR-001, SC-001, and Discard
        QFETCH(bool, folder);
        Studio s(folder);
        const std::string before = s.notes();
        s.playThree();
        s.press("actionRecord");
        QVERIFY(s.rec()->hasPendingTake());
        s.person.press = "Go back";
        const bool closed = s.w->close();
        QCOMPARE(s.person.asked.size(), 1);
        QVERIFY(!closed);
        QVERIFY2(s.person.asked[0].contains("3 recorded note") && s.person.asked[0].contains("Piano"), qPrintable(s.person.asked[0]));
        s.person.press = "Discard recording";
        QVERIFY(s.w->close());
        QCOMPARE(s.person.asked.size(), 2);
        QCOMPARE(s.saveAsked, 0);
        QCOMPARE(s.reopened(), before);
    }

    void goBackKeepsTheTake_data() {
        QTest::addColumn<QString>("way");
        for (const char* way : {"Go back", "Enter", "Escape"}) QTest::newRow(way) << QString::fromLatin1(way);
    }
    void goBackKeepsTheTake() {  // FR-002, SC-003
        QFETCH(QString, way);
        Studio s(true);
        s.playThree();
        s.press("actionRecord");
        s.w->takeReviewDialog()->close();  // out of the way: Go back shows it again
        s.person.press = way;
        QVERIFY(!s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        QVERIFY(s.w->isVisible() && s.w->document()->attached());
        QCOMPARE(s.rec()->pendingTake().size(), std::size_t(3));
        QVERIFY(s.w->takeReviewDialog()->isVisible());
        QVERIFY2(s.status().contains("a recording waits"), qPrintable(s.status()));
        s.w->takeReviewDialog()->findChild<QAbstractButton*>("takeKeep")->click();
        QCOMPARE(s.w->document()->comp().tracks[0].notes.size(), std::size_t(4));
        QVERIFY(s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
    }

    void keepPutsTheNotesInTheSong_data() { waitingTakeIsAskedAbout_data(); }
    void keepPutsTheNotesInTheSong() {  // FR-003, SC-002
        QFETCH(bool, folder);
        Studio s(folder);
        s.playThree();
        s.press("actionRecord");
        const std::vector<Note> take = s.rec()->pendingTake();
        s.person.press = "Keep recording";
        QVERIFY(s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        QCOMPARE(s.saveAsked, folder ? 0 : 1);  // the song outside a folder is unsaved now and is asked about after the take
        const std::string now = s.notes();
        const auto& notes = s.w->document()->comp().tracks[0].notes;
        QCOMPARE(notes.size(), std::size_t(4));
        for (const Note& t : take)
            QVERIFY(std::any_of(notes.begin(), notes.end(), [&](const Note& n) {
                return n.start == t.start && n.duration == t.duration && n.pitch == t.pitch && n.velocity == t.velocity;
            }));
        QCOMPARE(s.reopened(), now);
    }

    void refusedKeepStaysOpen() {  // FR-004
        Studio s(true);
        s.playThree();
        s.press("actionRecord");
        QVERIFY(s.w->document()->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        s.person.press = "Keep recording";
        QVERIFY(!s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        QVERIFY(s.w->isVisible() && s.w->document()->attached());
        QCOMPARE(s.rec()->pendingTake().size(), std::size_t(3));
        QVERIFY(s.w->takeReviewDialog()->isVisible());
        QVERIFY2(s.status().contains("the recording was not kept") && s.status().contains("locked"), qPrintable(s.status()));
        s.person.press = "Discard recording";
        QVERIFY(s.w->close());
    }

    void runningRecordingIsStoppedAndAskedAbout_data() { waitingTakeIsAskedAbout_data(); }
    void runningRecordingIsStoppedAndAskedAbout() {  // FR-005, SC-001
        QFETCH(bool, folder);
        Studio s(folder);
        s.playThree();
        QVERIFY(s.rec()->recording());
        s.person.press = "Go back";
        QVERIFY(!s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        QVERIFY(!s.rec()->recording());
        QCOMPARE(s.rec()->pendingTake().size(), std::size_t(3));
        s.person.press = "Discard recording";
        QVERIFY(s.w->close());
    }

    void emptyRecordingAsksNothing() {  // FR-005: no note, and the count-in
        for (const bool countIn : {false, true}) {
            Studio s(true);
            if (countIn) s.press("actionCountIn1");
            s.press("actionRecord");
            QVERIFY(s.rec()->recording());
            QVERIFY(s.w->close());
            QCOMPARE(s.person.asked.size(), 0);
        }
    }

    void noTakeNoQuestion() {  // FR-006, SC-004
        for (const bool folder : {false, true}) {
            Studio s(folder);
            QVERIFY(s.w->close());
            QCOMPARE(s.person.asked.size(), 0);
            QCOMPARE(s.saveAsked, 0);
        }
    }

    void saveFailsAfterKeep_data() {
        QTest::addColumn<int>("autosaveMs");
        QTest::newRow("stored at once") << 0;
        QTest::newRow("stored after a moment") << 5000;
    }
    void saveFailsAfterKeep() {  // the song folder can't be written: the notes are once in the song or once in the take, never lost or doubled
        QFETCH(int, autosaveMs);
        Studio s(true, autosaveMs);
        QVERIFY(s.w->document()->flushAutosave());
        s.playThree();
        s.press("actionRecord");
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&s.w->document()->workspaceService()->store());
        QVERIFY(sql);
        sql->setStatementHookForTest([](const ws::StatementInfo& i) -> std::optional<Error> {
            if (i.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
            return std::nullopt;
        });
        s.person.press = "Keep recording";
        s.saveAnswer = 2;  // stay
        QVERIFY(!s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        QVERIFY(s.w->isVisible());
        QCOMPARE(s.w->document()->comp().tracks[0].notes.size(), std::size_t(4));
        QVERIFY2(!s.rec()->hasPendingTake(), qPrintable(s.status()));
        QVERIFY2(s.status().contains("Not closed") && s.status().contains("simulated I/O error"), qPrintable(s.status()));
        sql->setStatementHookForTest({});
        QVERIFY(s.w->close());
        QCOMPARE(s.person.asked.size(), 1);
        const std::string now = s.notes();
        QCOMPARE(s.reopened(), now);
    }

    void keptTakeStaysAfterCancel() {  // a later question is cancelled: the kept notes stay as one step, and no old take is shown
        Studio s(false);
        const std::string before = s.notes();
        s.playThree();
        s.press("actionRecord");
        s.person.press = "Keep recording";
        s.saveAnswer = 2;
        QVERIFY(!s.w->close());
        QCOMPARE(s.saveAsked, 1);
        QCOMPARE(s.w->document()->comp().tracks[0].notes.size(), std::size_t(4));
        QVERIFY(!s.rec()->hasPendingTake());
        QVERIFY(!s.w->takeReviewDialog()->isVisible());
        s.w->document()->undo();
        QCOMPARE(s.notes(), before);
    }
};

MG_QTEST_MAIN(test_close_asks_about_a_take, TestCloseAsksAboutATake)
#include "test_close_asks_about_a_take.moc"
