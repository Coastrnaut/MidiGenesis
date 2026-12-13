// MG-416 layered-roll keyboard audible through the MG-520 key-audition / shared-transport path (offscreen studio,
// logical playback: no audio device, no speaker claim). A key press on the layered-roll keyboard makes the transport's
// instrument-preview owner play that pitch (label "key audition", the active track's program, the keyboard's
// velocity); release, Escape, focus loss, hide and destroying the keyboard leave nothing playing; another transport
// owner ends the audition and the later release is harmless; nothing edits the song.
#include "mg_test_main.h"
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "editors.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "roll_audition_bridge.h"

using namespace mg;
using namespace mg::gui;
using mg::transport::TransportOwner;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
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
    for (int n = 0; n < 4; ++n) a.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 60 + n, 90});
    c.tracks.push_back(a);
    return c;
}
bool silentNow(qt::TransportService* t) {
    QByteArray buf(4096, '\x7f');
    t->player()->source()->read(buf.data(), buf.size());
    return std::all_of(buf.begin(), buf.end(), [](char ch) { return ch == 0; });
}
bool idle(qt::TransportService* t) { return !t->isPlaying() && !t->isOwner(TransportOwner::InstrumentPreview) && silentNow(t); }

struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    LayeredRollWidget roll;
    std::unique_ptr<PianoKeyboardWidget> kb;
    std::unique_ptr<TransportAuditionOutput> out;
    Rig() {
        w = std::make_unique<MainWindow>(opts(dir));
        w->document()->setComposition(piece(), "test");
        QCoreApplication::processEvents();
        w->pianoRoll()->setTrack(w->document()->comp().tracks[0].id);
        roll.resize(300, 200);
        kb = std::make_unique<PianoKeyboardWidget>();
        kb->resize(64, 200);
        kb->attachRoll(&roll);
        out = std::make_unique<TransportAuditionOutput>(w->keyAuditioner());
        kb->setAuditionOutput(out.get());
        kb->show();
        QCoreApplication::processEvents();
    }
    ~Rig() {
        if (kb) kb->setAuditionOutput(nullptr);
    }
    QPoint keyPoint(int pitch) const {
        const roll::Viewport vp = kb->viewport();
        return QPoint(10, int(vp.yOfPitch(pitch) + vp.rowHeight / 2));
    }
    int visiblePitch() const { return roll::keyAtY(kb->viewport(), kb->height() / 2); }
};
}  // namespace

class TestLayeredRollAuditionBridge : public QObject {
    Q_OBJECT
private slots:
    void keyPlaysThroughSharedTransportAndReleaseStops() {
        Rig r;
        auto* t = r.w->transport();
        const auto before = r.w->document()->comp();
        const int p = r.visiblePitch();
        QVERIFY(p >= 0 && p <= 127);
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QCOMPARE(r.kb->audition().sounding(), p);
        QVERIFY(r.w->keyAuditioner()->active());
        QVERIFY(t->isPlaying());
        QVERIFY(t->isOwner(TransportOwner::InstrumentPreview));
        QCOMPARE(t->snapshot().label, std::string(KeyAuditioner::kLabel));
        QVERIFY(t->snapshot().contentKey.find("program:48") != std::string::npos);  // the active track's instrument
        QVERIFY(t->snapshot().contentKey.find("pitch:" + std::to_string(p) + "/") != std::string::npos);
        QVERIFY(t->snapshot().contentKey.find("velocity:" + std::to_string(roll::KeyAudition::kVelocity)) != std::string::npos);
        QVERIFY(r.out->lastError().isEmpty());
        QTest::mouseRelease(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QCOMPARE(r.kb->audition().sounding(), -1);
        QVERIFY(idle(t));
        QCOMPARE(r.w->keyAuditioner()->lastStopReason(), QString("release"));
        QCOMPARE(r.w->document()->comp().tracks, before.tracks);  // auditioning never edits
    }

    void draggedNoteSoundsWithTheActiveTrack() {  // MG-1560
        Rig r;
        auto* t = r.w->transport();
        auto* doc = r.w->document();
        const Track track = doc->comp().tracks[0];
        const Note note = track.notes[0];
        LayeredRollEditor editor(doc, &r.roll);
        QVERIFY(editor.setActiveTrack(track.id).ok());
        roll::Viewport vp = r.roll.viewport();
        vp.zoom = {1, 4};
        vp.rowHeight = 12;
        vp.scrollX = 0;
        vp.scrollY = std::int64_t(127 - note.pitch - 6) * vp.rowHeight;
        r.roll.setViewport(vp);
        r.roll.setAuditionOutput(r.out.get());
        r.roll.setHearMoves(true);
        const QPoint at(int(r.roll.viewport().xOfTick(note.start + note.duration / 2)), int(r.roll.viewport().yOfPitch(note.pitch)) + 6);
        const QPoint up = at - QPoint(0, vp.rowHeight);
        QTest::mousePress(&r.roll, Qt::LeftButton, {}, at);
        QMouseEvent move(QEvent::MouseMove, QPointF(up), r.roll.mapToGlobal(QPointF(up)), Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(&r.roll, &move);
        QVERIFY(t->isOwner(TransportOwner::InstrumentPreview));
        QVERIFY(t->snapshot().contentKey.find("program:48") != std::string::npos);
        QVERIFY(t->snapshot().contentKey.find("pitch:" + std::to_string(note.pitch + 1) + "/") != std::string::npos);
        QTest::keyClick(&r.roll, Qt::Key_Escape);
        QTest::mouseRelease(&r.roll, Qt::LeftButton, {}, up);
        QVERIFY(idle(t));
        QCOMPARE(doc->comp().tracks[0], track);
        r.roll.setAuditionOutput(nullptr);
    }

    void everyStopPathLeavesNothingPlaying() {
        Rig r;
        auto* t = r.w->transport();
        const int p = r.visiblePitch();
        // Escape
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(t->isPlaying());
        QTest::keyClick(r.kb.get(), Qt::Key_Escape);
        QVERIFY(idle(t));
        QTest::mouseRelease(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        // focus loss
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(t->isPlaying());
        QFocusEvent lost(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
        QCoreApplication::sendEvent(r.kb.get(), &lost);
        QVERIFY(idle(t));
        QTest::mouseRelease(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        // hide
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(t->isPlaying());
        r.kb->hide();
        QVERIFY(idle(t));
        r.kb->show();
        QCoreApplication::processEvents();
        // slide to another key: one note at a time, then release
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QTest::mouseMove(r.kb.get(), r.keyPoint(p - 1));
        QCOMPARE(r.w->keyAuditioner()->pitch(), p - 1);
        QVERIFY(t->snapshot().contentKey.find("pitch:" + std::to_string(p - 1) + "/") != std::string::npos);
        QTest::mouseRelease(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p - 1));
        QVERIFY(idle(t));
        // another transport owner (the song) ends the audition; the later release is harmless
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(r.w->keyAuditioner()->active());
        r.w->findChild<QAction*>("actionPlay")->trigger();
        QVERIFY(!r.w->keyAuditioner()->active());
        QTest::mouseRelease(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(t->isPlaying());  // the song keeps playing: the stale note-off did not stop it
        t->stop();
        t->release(TransportOwner::Song);
        // destroying the keyboard while a note sounds
        QTest::mousePress(r.kb.get(), Qt::LeftButton, {}, r.keyPoint(p));
        QVERIFY(r.w->keyAuditioner()->active());
        r.kb.reset();
        QVERIFY(idle(t));
    }

    void destroyedAuditionerIsSilentNoOp() {
        auto out = std::make_unique<TransportAuditionOutput>(nullptr);
        out->noteOn(60, 100);
        QVERIFY(!out->lastError().isEmpty());
        out->noteOff(60);  // nothing to stop, no crash
    }
};

MG_QTEST_MAIN(test_layered_roll_audition_bridge, TestLayeredRollAuditionBridge)
#include "test_layered_roll_audition_bridge.moc"
