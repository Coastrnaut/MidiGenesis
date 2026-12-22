// MG-2218 sound cues of the layered roll in the studio window (offscreen, no sound device; nobody judged how they sound).
// N and Shift+N step over a note, a rest and a locked place: three different sounds are loaded into the cue player, the
// place is said as text, and the song, its undo history, the shared transport and its position stay as they were. With the
// cues off nothing plays and the text is still there. The choice is off at first and kept for the next window. No cue plays
// while the transport plays.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/region_locks.h"
#include "pianoroll_raster.h"
#include "roll_sound_cues.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::roll::PlaceKind;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}

// Beat 1 a note, beat 2 empty, beat 3 a locked region, beat 4 a note.
Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    t.notes.push_back({c.allocateId(), 1440, 480, 62, 90});
    c.tracks.push_back(t);
    RegionLock l;
    l.id = "rl1";
    l.start = 960;
    l.end = 1440;
    l.reason = "keep the gap";
    (void)setRegionLocks(c, {l});
    return c;
}
void load(MainWindow& w) {
    QString error;
    QVERIFY2(w.document()->apply("Song", [](Composition& c) { c = song(); return okStatus(); }, &error), qPrintable(error));
}
}  // namespace

class TestRollSoundCues : public QObject {
    Q_OBJECT
private slots:
    void walkPlaysThreeCues();
    void offPlaysNothingAndTheChoiceIsKept();
    void silentWhileTheSongPlays();
};

void TestRollSoundCues::walkPlaysThreeCues() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    load(w);
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    RollSoundCues* cues = w.rollSoundCues();
    QAction* command = w.findChild<QAction*>("actionRollSoundCues");
    QVERIFY(roll && cues && command);
    command->trigger();
    QVERIFY(cues->enabled() && command->isChecked());
    const std::string before = toJson(w.document()->comp()).dump();
    const int loads = w.transport()->loadCount();

    QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(roll->statusText(), QStringLiteral("Bar 1 beat 1: note C4 (60)."));
    QCOMPARE(cues->last(), std::optional(PlaceKind::Note));
    const QByteArray note = cues->player()->source()->pcm();
    QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(roll->statusText(), QStringLiteral("Bar 1 beat 2: rest."));
    QVERIFY(roll->accessibleDescription().contains(QStringLiteral("Bar 1 beat 2: rest.")));
    QCOMPARE(cues->last(), std::optional(PlaceKind::Rest));
    const QByteArray rest = cues->player()->source()->pcm();
    QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(roll->statusText(), QStringLiteral("Bar 1 beat 3: locked."));
    QCOMPARE(cues->last(), std::optional(PlaceKind::Locked));
    const QByteArray locked = cues->player()->source()->pcm();
    QVERIFY(note != rest && rest != locked && note != locked);
    QCOMPARE(cues->played(), 3);
    QTest::keyClick(roll, Qt::Key_N, Qt::ShiftModifier);
    QCOMPARE(roll->statusText(), QStringLiteral("Bar 1 beat 2: rest."));

    // The note cursor of Ctrl+Right has its cue too, and N goes on from there; at the end nothing moves or sounds.
    QTest::keyClick(roll, Qt::Key_Right, Qt::ControlModifier);
    QCOMPARE(cues->played(), 5);
    QCOMPARE(cues->last(), std::optional(PlaceKind::Note));
    QTRY_VERIFY(!cues->player()->isPlaying());  // the cue ends by itself
    for (int i = 0; i < 6; ++i) QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(roll->statusText(), QStringLiteral("Already at the end of the song."));

    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    QCOMPARE(w.transport()->loadCount(), loads);
}

void TestRollSoundCues::offPlaysNothingAndTheChoiceIsKept() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        load(w);
        LayeredRollWidget* roll = w.studioShell()->layeredRoll();
        QVERIFY(!w.rollSoundCues()->enabled());  // off at first
        for (int i = 0; i < 3; ++i) QTest::keyClick(roll, Qt::Key_N);
        QCOMPARE(w.rollSoundCues()->played(), 0);
        QCOMPARE(roll->statusText(), QStringLiteral("Bar 1 beat 3: locked."));
        w.findChild<QAction*>("actionRollSoundCues")->trigger();
    }
    {
        MainWindow w(opts(d));
        QVERIFY(w.rollSoundCues()->enabled());
        QVERIFY(w.findChild<QAction*>("actionRollSoundCues")->isChecked());
        w.findChild<QAction*>("actionRollSoundCues")->trigger();
        QVERIFY(!w.rollSoundCues()->enabled());
    }
    MainWindow w(opts(d));
    QVERIFY(!w.rollSoundCues()->enabled());
}

void TestRollSoundCues::silentWhileTheSongPlays() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    load(w);
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    w.rollSoundCues()->setEnabled(true);
    qt::TransportService* t = w.transport();
    QVERIFY(t->claimAndLoad(transport::TransportOwner::Song, "song", "test", w.document()->comp()).ok());
    QVERIFY(t->play().ok());
    QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(w.rollSoundCues()->played(), 0);
    QVERIFY(!roll->statusText().isEmpty());
    t->pause();
    t->seek(0.5);
    QTest::keyClick(roll, Qt::Key_N);
    QCOMPARE(w.rollSoundCues()->played(), 1);
    QVERIFY(t->isOwner(transport::TransportOwner::Song));  // the paused song keeps the transport and its place
    QCOMPARE(t->snapshot().position, 0.5);
}

MG_QTEST_MAIN(test_roll_sound_cues, TestRollSoundCues)
#include "test_roll_sound_cues.moc"
