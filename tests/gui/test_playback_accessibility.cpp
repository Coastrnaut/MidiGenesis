// MG-525 playback accessibility. Covers keyboard transport (return to start, previous/next bar, announce position),
// a transport status that never takes focus and whose text is its accessible name, throttled announcements, and focus
// left where it was during playback updates. A mock clock drives the status refresh. No screen-reader speech is claimed:
// the test counts the announcements the label sends.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "editors.h"
#include "mainwindow.h"
#include "transport_status.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
// 8 bars of 4/4 at 120 BPM (one bar = 2 s): one note per bar on track "Keys".
Composition song() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 1800, 60 + b, 90});
    c.tracks.push_back(t);
    return c;
}
double position(MainWindow& w) { return w.transport()->snapshot().position; }
}  // namespace

class TestPlaybackAccessibility : public QObject {
    Q_OBJECT
private slots:
    void keyboardTransportMovesByBars() {  // US1, FR-001, FR-002, SC-003
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        for (const char* name : {"actionReturnToStart", "actionPreviousBar", "actionNextBar", "actionAnnouncePosition"})
            QVERIFY2(w.findChild<QAction*>(name), name);
        QCOMPARE(w.findChild<QAction*>("actionReturnToStart")->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Home));
        QCOMPARE(w.findChild<QAction*>("actionPreviousBar")->shortcut(), QKeySequence(Qt::Key_BracketLeft));
        QCOMPARE(w.findChild<QAction*>("actionNextBar")->shortcut(), QKeySequence(Qt::Key_BracketRight));
        QCOMPARE(w.findChild<QAction*>("actionAnnouncePosition")->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space));
        // Nothing loaded yet: a bar step loads the song paused at bar 2, nothing sounds.
        QVERIFY(w.stepBar(1).ok());
        QVERIFY(w.transport()->isOwner(transport::TransportOwner::Song));
        QVERIFY(!w.transport()->isPlaying());
        QCOMPARE(position(w), 2.0);
        auto* status = w.transportStatus();
        status->refresh();
        QVERIFY2(status->text().contains("bar 2, beat 1 of 8"), qPrintable(status->text()));
        QVERIFY(w.findChild<QAction*>("actionNextBar")->isEnabled());
        w.findChild<QAction*>("actionNextBar")->trigger();
        QCOMPARE(position(w), 4.0);  // bar 3
        w.findChild<QAction*>("actionPreviousBar")->trigger();
        QCOMPARE(position(w), 2.0);  // bar 2
        w.findChild<QAction*>("actionReturnToStart")->trigger();
        QCOMPARE(position(w), 0.0);  // bar 1
        w.findChild<QAction*>("actionPreviousBar")->trigger();
        QCOMPARE(position(w), 0.0);  // clamped at the start
        for (int i = 0; i < 20; ++i) QVERIFY(w.stepBar(1).ok());
        QCOMPARE(position(w), 14.0);  // clamped at bar 8 (the last bar start)
        status->refresh();
        QVERIFY2(status->text().contains("bar 8, beat 1 of 8"), qPrintable(status->text()));
        // Playing continues across a bar step.
        w.returnToStart();
        w.togglePlayback();
        QVERIFY(w.transport()->isPlaying());
        QVERIFY(w.stepBar(1).ok());
        QVERIFY(w.transport()->isPlaying());
        QVERIFY(position(w) >= 2.0 && position(w) < 2.5);
        // The song is never changed by transport commands.
        QCOMPARE(w.document()->comp().tracks[0].notes.size(), std::size_t(8));
        // Empty song: nothing to play.
        w.transport()->stop();
        w.document()->setComposition(Composition{}, "empty");
        QVERIFY(!w.stepBar(1).ok());
        status->refresh();
        QVERIFY(status->text().contains("nothing to play"));
    }

    void statusIsNamedAndNeverFocused() {  // US2, FR-003, FR-004
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* status = w.transportStatus();
        QVERIFY(status);
        QCOMPARE(status->objectName(), QString("transportStatus"));
        QCOMPARE(status->focusPolicy(), Qt::NoFocus);
        QCOMPARE(status->accessibleDescription(), QString("Transport status"));
        QVERIFY(status->accessibleName().isEmpty());  // MG-529 label policy: the text is the spoken name
        status->refresh();
        QVERIFY2(status->text().startsWith("Stopped"), qPrintable(status->text()));
        w.pianoRoll()->setTrack(0);
        status->refresh();
        QVERIFY2(status->text().contains("no track"), qPrintable(status->text()));
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        status->refresh();
        QVERIFY2(status->text().contains("track Keys"), qPrintable(status->text()));
        w.togglePlayback();
        status->refresh();
        QVERIFY2(status->text().startsWith("Playing"), qPrintable(status->text()));
        w.togglePlayback();
        status->refresh();
        QVERIFY2(status->text().startsWith("Paused"), qPrintable(status->text()));
    }

    void focusNeverMovesDuringPlayback() {  // US3, FR-004, SC-001
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.activateWindow();
        auto* status = w.transportStatus();
        qint64 now = 0;
        status->setClock([&now] { return now; });
        QLineEdit edit(&w);  // a text field that is typing
        for (QWidget* target : std::initializer_list<QWidget*>{w.trackPanel(), w.pianoRoll(), &edit}) {
            target->setFocus(Qt::OtherFocusReason);
            QCoreApplication::processEvents();
            QWidget* focused = QApplication::focusWidget();
            w.returnToStart();
            w.togglePlayback();
            for (int step = 0; step < 12; ++step) {  // 3 s of playback updates
                now += TransportStatusLabel::kRefreshMs;
                w.transport()->seek(double(now % 16000) / 1000.0);
                status->refresh();
                QCoreApplication::processEvents();
                QCOMPARE(QApplication::focusWidget(), focused);
            }
            w.stopPlayback();
            status->refresh();
            QCOMPARE(QApplication::focusWidget(), focused);
        }
    }

    void announcementsAreThrottled() {  // US3, FR-005, SC-002
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* status = w.transportStatus();
        qint64 now = 0;
        status->setClock([&now] { return now; });
        status->refresh();
        const int before = status->announcements();
        w.togglePlayback();  // state change: announced at once
        status->refresh();
        QCOMPARE(status->announcements(), before + 1);
        // 3 s of playing with the position changing every refresh (every beat is new text).
        for (int step = 0; step < 12; ++step) {
            now += TransportStatusLabel::kRefreshMs;
            w.transport()->seek(double(now) / 1000.0);
            status->refresh();
        }
        const int during = status->announcements() - before - 1;
        QVERIFY2(during <= 3, qPrintable(QString::number(during)));  // at most one per second of play
        QVERIFY(during >= 2);                                         // but it does keep the listener informed
        // Unchanged text never announces.
        const int steady = status->announcements();
        for (int i = 0; i < 8; ++i) {
            now += 2000;
            status->refresh();
        }
        QVERIFY(status->announcements() <= steady + 1);  // at most the playhead's own advance
        w.stopPlayback();
        status->refresh();
        const int afterStop = status->announcements();
        now += 5000;
        status->refresh();
        QCOMPARE(status->announcements(), afterStop);  // stopped and unchanged: silent
    }

    void statusNamesAnAuditionOwner() {  // T010, spec Edge Cases
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        QVERIFY(w.keyAuditioner()->press(64));
        auto* status = w.transportStatus();
        status->refresh();
        QVERIFY2(status->text().contains("instrument preview"), qPrintable(status->text()));
        QVERIFY(!status->text().contains("bar "));
        w.keyAuditioner()->release();
        QVERIFY(w.stepBar(1).ok());  // a bar step takes the transport back for the song (loaded paused)
        status->refresh();
        QVERIFY2(status->text().contains("bar 2"), qPrintable(status->text()));
    }

    void announcePositionOnce() {  // US4, FR-006
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* status = w.transportStatus();
        status->refresh();
        const int before = status->announcements();
        w.findChild<QAction*>("actionAnnouncePosition")->trigger();
        QCOMPARE(status->announcements(), before + 1);
        QVERIFY(w.statusText().contains("bar 1"));
    }
};

MG_QTEST_MAIN(test_playback_accessibility, TestPlaybackAccessibility)
#include "test_playback_accessibility.moc"
