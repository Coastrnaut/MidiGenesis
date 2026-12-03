// MG-520 piano key audition (offscreen studio, logical playback: no audio device, no speaker claim). A key plays
// through the active track's instrument via the shared transport and every stop path leaves nothing sounding.
// Also the MG-515 follow-up: the track panel program box refuses locked tracks.
#include "mg_test_main.h"
#include <QAction>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "editors.h"
#include "key_audition.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;
using mg::transport::TransportOwner;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
Composition piece() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track a;
    a.id = c.allocateId();
    a.name = "Strings";
    a.channel = 1;
    a.program = 48;
    for (int n = 0; n < 8; ++n) a.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n, 90});
    c.tracks.push_back(a);
    Track b = a;
    b.id = c.allocateId();
    b.name = "Locked piano";
    b.channel = 2;
    b.program = 0;
    b.locked = true;
    for (auto& n : b.notes) n.id = c.allocateId();
    c.tracks.push_back(b);
    return c;
}
bool silentNow(qt::TransportService* t) {
    QByteArray buf(4096, '\x7f');
    t->player()->source()->read(buf.data(), buf.size());
    return std::all_of(buf.begin(), buf.end(), [](char ch) { return ch == 0; });
}
bool idle(qt::TransportService* t) { return !t->isPlaying() && !t->isOwner(TransportOwner::InstrumentPreview) && silentNow(t); }
int undoDepth(StudioDocument* doc) {
    int n = 0;
    while (doc->canUndo()) { doc->undo(); ++n; }
    for (int i = 0; i < n; ++i) doc->redo();
    return n;
}
}  // namespace

class TestKeyAudition : public QObject {
    Q_OBJECT
private slots:
    void pressPlaysTheActiveInstrumentAndReleaseStops() {  // US1, FR-001, FR-002
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        auto* a = w.keyAuditioner();
        auto* t = w.transport();
        const auto before = w.document()->comp().tracks;
        const int undo = undoDepth(w.document());
        QVERIFY(a->press(60));
        QVERIFY(a->active());
        QVERIFY(t->isPlaying());
        QVERIFY(t->isOwner(TransportOwner::InstrumentPreview));
        QCOMPARE(t->snapshot().label, std::string(KeyAuditioner::kLabel));
        QVERIFY(t->snapshot().contentKey.find("program:48") != std::string::npos);
        QVERIFY(t->snapshot().contentKey.find("pitch:60") != std::string::npos);
        QVERIFY(t->player()->duration() <= KeyAuditioner::kMaxHoldSeconds + 2.0);  // finite (FR-004)
        a->release();
        QVERIFY(idle(t));
        QCOMPARE(a->lastStopReason(), QString("release"));
        // SC-002: the same key again reuses the rendered audio.
        const int renders = t->renderCount();
        for (int i = 0; i < 3; ++i) {
            QVERIFY(a->press(60));
            a->release();
        }
        QCOMPARE(t->renderCount(), renders);
        QVERIFY(!a->press(200));  // outside the keyboard range (analysis C1)
        QVERIFY(!a->press(-1));
        QVERIFY(!a->active());
        QCOMPARE(w.document()->comp().tracks, before);  // SC-003
        QCOMPARE(undoDepth(w.document()), undo);
        // The composition used for a drum track goes to the percussion channel.
        Composition drums = piece();
        drums.tracks[0].channel = kPercussionChannel;
        const Composition note = KeyAuditioner::noteComposition(drums, drums.tracks[0].id, 38);
        QCOMPARE(note.tracks.front().channel, kPercussionChannel);
        QCOMPARE(note.tracks.front().notes.front().pitch, 38);
    }

    void everyStopPathLeavesNothingSounding() {  // US2, FR-003, SC-001
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        w.pianoRoll()->setTrack(w.document()->comp().tracks[0].id);
        w.show();
        QCoreApplication::processEvents();
        auto* a = w.keyAuditioner();
        auto* kb = w.pianoKeyboard();
        auto* t = w.transport();
        kb->show();  // the offscreen centre is narrow; show the strip explicitly
        // focus loss
        QVERIFY(a->press(62));
        QFocusEvent out(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
        QCoreApplication::sendEvent(kb, &out);
        QVERIFY(idle(t));
        QCOMPARE(a->lastStopReason(), QString("focus_lost"));
        // Escape
        QVERIFY(a->press(62));
        QTest::keyClick(kb, Qt::Key_Escape);
        QVERIFY(idle(t));
        QCOMPARE(a->lastStopReason(), QString("escape"));
        // application deactivated (another program in front)
        QVERIFY(a->press(62));
        QApplicationStateChangeEvent inactive(Qt::ApplicationInactive);
        QCoreApplication::sendEvent(qApp, &inactive);
        QVERIFY(idle(t));
        QCOMPARE(a->lastStopReason(), QString("app_inactive"));
        // another transport owner (the song)
        QVERIFY(a->press(62));
        w.findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(!a->active());
        QCOMPARE(a->lastStopReason(), QString("preempted"));
        QVERIFY(t->isOwner(TransportOwner::Song));
        t->stop();
        // hidden (the strip is shown explicitly: in a very narrow centre it hides itself so the roll keeps its room)
        kb->show();
        QVERIFY(kb->isVisible());
        QVERIFY(a->press(62));
        kb->hide();
        QVERIFY(idle(t));
        QCOMPARE(a->lastStopReason(), QString("hidden"));
        // mouse glide and release outside the key (the press owner receives the release)
        kb->show();
        kb->setRowMapping(108, 8);
        const int y60 = kb->yOfPitch(60) + 2, y62 = kb->yOfPitch(62) + 2;
        QTest::mousePress(kb, Qt::LeftButton, {}, QPoint(10, y60));
        QCOMPARE(a->pitch(), 60);
        QMouseEvent move(QEvent::MouseMove, QPointF(10, y62), kb->mapToGlobal(QPointF(10, y62)), Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(kb, &move);
        QCOMPARE(a->pitch(), 62);
        QVERIFY(a->active());
        QTest::mouseRelease(kb, Qt::LeftButton, {}, QPoint(500, 2000));
        QVERIFY(idle(t));
        // destruction
        {
            auto* extra = new KeyAuditioner(w.document(), t, nullptr, nullptr);
            QVERIFY(extra->press(64));
            delete extra;
            QVERIFY(idle(t));
        }
    }

    void keyboardAccessAndShortcutOverride() {  // US3, FR-006, analysis I1
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        auto* a = w.keyAuditioner();
        auto* kb = w.pianoKeyboard();
        QCOMPARE(kb->objectName(), QString("pianoKeyboard"));
        QVERIFY(!kb->accessibleName().isEmpty());
        QCOMPARE(kb->focusPolicy(), Qt::StrongFocus);
        kb->setFocusedPitch(60);
        QVERIFY(kb->accessibleDescription().contains("C4 (60)"));
        QTest::keyClick(kb, Qt::Key_Up);
        QTest::keyClick(kb, Qt::Key_Up);
        QCOMPARE(kb->focusedPitch(), 62);
        QVERIFY(kb->accessibleDescription().contains("D4 (62)"));
        // Space is the studio's Play shortcut; while the strip has focus it plays the focused key instead.
        QKeyEvent ov(QEvent::ShortcutOverride, Qt::Key_Space, Qt::NoModifier, " ");
        QCoreApplication::sendEvent(kb, &ov);
        QVERIFY(ov.isAccepted());
        QSignalSpy started(a, &KeyAuditioner::started);
        QTest::keyPress(kb, Qt::Key_Space);
        QCOMPARE(a->pitch(), 62);
        QVERIFY(a->active());
        QVERIFY(!w.transport()->isOwner(TransportOwner::Song));  // the song was not toggled
        QKeyEvent repeat(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier, " ", true);  // auto-repeat
        QCoreApplication::sendEvent(kb, &repeat);
        QCOMPARE(started.count(), 1);
        QTest::keyRelease(kb, Qt::Key_Space);
        QVERIFY(idle(w.transport()));
        QTest::keyPress(kb, Qt::Key_Return);
        QVERIFY(a->active());
        QTest::keyRelease(kb, Qt::Key_Return);
        QVERIFY(!a->active());
    }

    void stripYieldsToTheRollWhenNarrow() {  // the roll always keeps its room
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QCoreApplication::processEvents();
        auto* kb = w.pianoKeyboard();
        QWidget* area = kb->parentWidget();
        area->resize(KeyAuditionStrip::kAutoHideWidth - 1, 300);
        QVERIFY(kb->isHidden());
        area->resize(KeyAuditionStrip::kAutoHideWidth + 200, 300);
        QVERIFY(!kb->isHidden());
    }

    void mappingsFollowTheRolls() {  // FR-005
        QTemporaryDir d;
        MainWindow w(opts(d));
        auto* kb = w.pianoKeyboard();
        // Legacy roll rows (the strip beside the studio roll uses the roll's own top pitch and row height).
        QCOMPARE(kb->pitchAtY(0), w.pianoRoll()->topPitch());
        QCOMPARE(kb->pitchAtY(w.pianoRoll()->noteHeight()), w.pianoRoll()->topPitch() - 1);
        kb->setRowMapping(100, 10);
        QCOMPARE(kb->pitchAtY(0), 100);
        QCOMPARE(kb->pitchAtY(9), 100);
        QCOMPARE(kb->pitchAtY(10), 99);
        QCOMPARE(kb->yOfPitch(99), 10);
        // MG-407 layered roll viewport.
        roll::Viewport vp;
        vp.rowHeight = 12;
        vp.scrollY = 12 * 40;
        kb->followViewport(vp);
        for (int y : {0, 5, 11, 12, 100, 333}) QCOMPARE(kb->pitchAtY(y), vp.pitchAtY(y));
        QCOMPARE(kb->pitchAtY(kb->yOfPitch(70)), 70);
        QCOMPARE(KeyAuditionStrip::keyName(61), QString("C#4 (61)"));
    }

    void lockedTrackProgramIsRefused() {  // US4, FR-008 (MG-515 follow-up)
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        auto* panel = w.trackPanel();
        auto* lockedBox = qobject_cast<QSpinBox*>(panel->cellWidget(1, TrackPanel::Program));
        auto* openBox = qobject_cast<QSpinBox*>(panel->cellWidget(0, TrackPanel::Program));
        QVERIFY(lockedBox && openBox);
        QVERIFY(!lockedBox->isEnabled());
        QVERIFY(openBox->isEnabled());
        const int undo = undoDepth(w.document());
        // Even a programmatic change of the locked box is refused by the shared edit.
        lockedBox->setValue(20);
        QCoreApplication::processEvents();
        QCOMPARE(w.document()->comp().tracks[1].program, 0);
        QCOMPARE(undoDepth(w.document()), undo);
        lockedBox = qobject_cast<QSpinBox*>(panel->cellWidget(1, TrackPanel::Program));  // rebuilt by the refresh
        QCOMPARE(lockedBox->value(), 0);
        QVERIFY(lockedBox->toolTip().contains("locked"));
        // Auditioning a locked track is allowed (it does not change the track).
        w.pianoRoll()->setTrack(w.document()->comp().tracks[1].id);
        QVERIFY(w.keyAuditioner()->press(60));
        w.keyAuditioner()->release();
        // An unlocked track changes as one undo step.
        openBox = qobject_cast<QSpinBox*>(panel->cellWidget(0, TrackPanel::Program));
        openBox->setValue(52);
        QCoreApplication::processEvents();
        QCOMPARE(w.document()->comp().tracks[0].program, 52);
        QCOMPARE(undoDepth(w.document()), undo + 1);
    }
    void lockedTrackChannelIsRefused() {  // MG-520 follow-up: the channel box refuses locked tracks like the program box
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        auto* panel = w.trackPanel();
        auto* lockedBox = qobject_cast<QSpinBox*>(panel->cellWidget(1, TrackPanel::Channel));
        auto* openBox = qobject_cast<QSpinBox*>(panel->cellWidget(0, TrackPanel::Channel));
        QVERIFY(lockedBox && openBox);
        QVERIFY(!lockedBox->isEnabled());
        QVERIFY(openBox->isEnabled());
        QVERIFY(lockedBox->toolTip().contains("locked"));
        const int undo = undoDepth(w.document());
        lockedBox->setValue(6);  // programmatic change: refused by the shared edit
        QCoreApplication::processEvents();
        QCOMPARE(w.document()->comp().tracks[1].channel, 2);
        QCOMPARE(undoDepth(w.document()), undo);
        QVERIFY(panel->lastError().contains("locked"));
        lockedBox = qobject_cast<QSpinBox*>(panel->cellWidget(1, TrackPanel::Channel));  // rebuilt by the refresh
        QCOMPARE(lockedBox->value(), 3);
        openBox = qobject_cast<QSpinBox*>(panel->cellWidget(0, TrackPanel::Channel));
        openBox->setValue(5);
        QCoreApplication::processEvents();
        QCOMPARE(w.document()->comp().tracks[0].channel, 4);
        QCOMPARE(undoDepth(w.document()), undo + 1);
    }
};

MG_QTEST_MAIN(test_key_audition, TestKeyAudition)
#include "test_key_audition.moc"
