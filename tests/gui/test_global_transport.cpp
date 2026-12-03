// MG-396 global transport in the Studio 2.0 shell header (--shell=studio2): one bar outside the workspace pages bound
// to the single transport; Play/Pause, Stop, Return to start and Loop dispatch the same commands as the Transport menu
// and its keys; workspace and level switches never stop, restart or rewind playback; the readout (position, tempo, key,
// meter) equals the Qt-free calculation; seek and loop act only on the loaded song; nothing plays by itself.
// Logical transport (no audio device): actual sound output is not checked here.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QSlider>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "editors.h"
#include "global_transport_bar.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
Composition song() {
    Composition c;
    c.title = "Transport";
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(480 * 8, 90);
    c.timeMap.setMeter(4, 3, 4);
    c.key = KeySignature{2, "minor"};
    c.keyChanges = {{2, KeySignature{7, "major"}}};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 32; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i % 5;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
}  // namespace

class TestGlobalTransport : public QObject {
    Q_OBJECT
private slots:
    void oneBarInTheHeader();
    void buttonsMenusAndKeysAreOneCommand();
    void survivesWorkspaceAndLevelChanges();
    void readoutMatchesTheSong();
    void returnToStartSeekAndLoop();
    void nothingPlaysByItself();
};

void TestGlobalTransport::oneBarInTheHeader() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    GlobalTransportBar* bar = s->transportBar();
    QVERIFY(bar);
    QVERIFY(w.findChildren<GlobalTransportBar*>().size() == 1);
    QVERIFY(w.findChild<QWidget*>("shellHeader")->isAncestorOf(bar));
    QVERIFY(!s->pages()->isAncestorOf(bar));
    for (QWidget* c : std::initializer_list<QWidget*>{bar->playButton(), bar->stopButton(), bar->startButton(), bar->loopButton(), bar->seekSlider()})
        QVERIFY2(!c->accessibleName().isEmpty(), qPrintable(c->objectName()));
    QCOMPARE(w.findChild<QAction*>("actionTransportLoop")->shortcut(), QKeySequence("Ctrl+L"));
    // MG-596: the second Transport > Return to start entry is retired; the To start button keeps the command id.
    QVERIFY(!w.findChild<QAction*>("actionTransportToStart"));
    QVERIFY(w.presentation()->dispatcher().has("actionTransportToStart"));
    QVERIFY(w.presentation()->dispatcher().has("actionPlay") && w.presentation()->dispatcher().has("actionStop"));
}

void TestGlobalTransport::buttonsMenusAndKeysAreOneCommand() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    GlobalTransportBar* bar = w.studioShell()->transportBar();
    auto& log = w.presentation()->dispatcher().log();
    QTest::mouseClick(bar->playButton(), Qt::LeftButton);
    QVERIFY(w.transport()->isPlaying());
    QCOMPARE(QString::fromStdString(log.back().id), QString("actionPlay"));
    QVERIFY(log.back().source == shell::CommandSource::Button);
    QCOMPARE(bar->playButton()->text(), QString("Pause"));
    QTest::mouseClick(bar->playButton(), Qt::LeftButton);  // pause
    QVERIFY(!w.transport()->isPlaying());
    w.findChild<QAction*>("actionPlay")->trigger();  // menu path resumes
    QVERIFY(w.transport()->isPlaying());
    QCOMPARE(QString::fromStdString(log.back().id), QString("actionPlay"));
    QTest::mouseClick(bar->stopButton(), Qt::LeftButton);
    QVERIFY(!w.transport()->isPlaying());
    QCOMPARE(QString::fromStdString(log.back().id), QString("actionStop"));
    QCOMPARE(bar->playButton()->text(), QString("Play"));
}

void TestGlobalTransport::survivesWorkspaceAndLevelChanges() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    StudioShell* s = w.studioShell();
    GlobalTransportBar* bar = s->transportBar();
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    double last = w.transport()->snapshot().position;
    int switches = 0;
    for (Level l : {Level::Simple, Level::Professional}) {
        QVERIFY(s->setLevel(l));
        ++switches;
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(s->switchTo(ws));
            QTest::qWait(20);
            ++switches;
            QCOMPARE(s->transportBar(), bar);
            QVERIFY(bar->isVisible());
            QVERIFY2(w.transport()->isPlaying(), "a view change stopped playback");
            const double pos = w.transport()->snapshot().position;
            QVERIFY2(pos >= last, "a view change rewound the playhead");
            last = pos;
            bar->refresh();
            QCOMPARE(bar->positionLabel()->text(), QString::fromStdString(bar->readout().position));
            QCOMPARE(bar->readout().state, std::string("Playing"));
        }
    }
    QVERIFY(switches >= 10);
    // Stop in one workspace is stop everywhere
    QVERIFY(s->switchTo(Workspace::Arrange));
    QTest::keyClick(&w, Qt::Key_Period);
    settle();
    QVERIFY(!w.transport()->isPlaying());
    QVERIFY(s->switchTo(Workspace::Compose));
    QVERIFY(!w.transport()->isPlaying());
    bar->refresh();
    QCOMPARE(bar->readout().state, std::string("Stopped"));
}

void TestGlobalTransport::readoutMatchesTheSong() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.document()->setComposition(song(), "seed");
    GlobalTransportBar* bar = w.studioShell()->transportBar();
    w.findChild<QAction*>("actionPlay")->trigger();
    w.findChild<QAction*>("actionPlay")->trigger();  // pause: the position stays where we seek it
    for (double sec : {0.0, 1.0, 4.0 + 1e-6, 6.5, 10.0}) {
        w.transport()->seek(sec);
        bar->refresh();
        const auto expected = shell::transportReadout(w.document()->comp(), w.transport()->snapshot());
        QCOMPARE(bar->readout().position, expected.position);
        QCOMPARE(bar->positionLabel()->text(), QString::fromStdString(expected.position));
        QCOMPARE(bar->tempoLabel()->text(), QString::fromStdString(expected.tempo));
        QCOMPARE(bar->keyLabel()->text(), QString::fromStdString(expected.key));
        QCOMPARE(bar->meterLabel()->text(), QString::fromStdString(expected.meter));
    }
    w.transport()->seek(0.0);
    bar->refresh();
    QCOMPARE(bar->keyLabel()->text(), QString("D minor"));
    QCOMPARE(bar->tempoLabel()->text(), QString("120 BPM"));
    w.transport()->seek(4.0 + 1e-6);  // bar 3: key change to G major, 90 BPM
    bar->refresh();
    QCOMPARE(bar->positionLabel()->text(), QString("3.1.0"));
    QCOMPARE(bar->keyLabel()->text(), QString("G major"));
    QCOMPARE(bar->tempoLabel()->text(), QString("90 BPM"));
    QVERIFY(bar->accessibleDescription().contains("3.1.0"));
}

void TestGlobalTransport::returnToStartSeekAndLoop() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    GlobalTransportBar* bar = s->transportBar();
    w.document()->setComposition(song(), "seed");
    // not loaded: loop refused with a reason, seek disabled
    bar->refresh();
    QVERIFY(!bar->seekSlider()->isEnabled());
    QVERIFY(!w.presentation()->dispatch("actionTransportLoop", shell::CommandSource::Button));
    QCOMPARE(QString::fromStdString(w.presentation()->dispatcher().log().back().code), QString("shell.transport.not_loaded"));
    w.findChild<QAction*>("actionPlay")->trigger();
    w.findChild<QAction*>("actionPlay")->trigger();  // paused, loaded
    bar->refresh();
    QVERIFY(bar->seekSlider()->isEnabled());
    // seek with the keyboard on the slider moves the playhead
    const double before = w.transport()->snapshot().position;
    bar->seekSlider()->setFocus();
    QTest::keyClick(bar->seekSlider(), Qt::Key_PageUp);
    settle();
    QVERIFY(w.transport()->snapshot().position > before);
    QTest::mouseClick(bar->startButton(), Qt::LeftButton);
    QCOMPARE(w.transport()->snapshot().position, 0.0);
    // loop: whole song (no selection) rounded up to whole bars, then off
    QTest::mouseClick(bar->loopButton(), Qt::LeftButton);
    auto snap = w.transport()->snapshot();
    const auto expected = shell::loopRange(w.document()->comp(), std::nullopt);
    QVERIFY(expected.ok());
    QCOMPARE(snap.loopStart, expected->start);
    QCOMPARE(snap.loopEnd, std::min(expected->end, snap.duration));  // clamped to the loaded audio
    QVERIFY(snap.loopEnd > expected->end - 1.0);                      // within the last bar
    QVERIFY(bar->loopButton()->isChecked());
    w.findChild<QAction*>("actionTransportLoop")->trigger();  // menu path turns it off
    snap = w.transport()->snapshot();
    QVERIFY(!(snap.loopEnd > snap.loopStart));
    QVERIFY(!bar->loopButton()->isChecked());
    // with a bar selection in the classic timeline the loop covers exactly those bars
    w.timeline()->setSelection(1920, 3840);
    QTest::keyClick(&w, Qt::Key_L, Qt::ControlModifier);
    settle();
    snap = w.transport()->snapshot();
    const auto sel = shell::loopRange(w.document()->comp(), std::make_pair(Tick(1920), Tick(3840)));
    QCOMPARE(snap.loopStart, sel->start);
    QCOMPARE(snap.loopEnd, sel->end);
    w.findChild<QAction*>("actionStop")->trigger();
}

void TestGlobalTransport::nothingPlaysByItself() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    for (Level l : {Level::Professional, Level::Simple}) {
        QVERIFY(s->setLevel(l));
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(s->switchTo(ws));
            QVERIFY(!w.transport()->isPlaying());
        }
    }
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch += 1; return okStatus(); }));
    settle();
    QVERIFY(!w.transport()->isPlaying());
    s->transportBar()->refresh();
    QCOMPARE(s->transportBar()->readout().state, std::string("Stopped"));
}

MG_QTEST_MAIN(test_global_transport, TestGlobalTransport)
#include "test_global_transport.moc"
