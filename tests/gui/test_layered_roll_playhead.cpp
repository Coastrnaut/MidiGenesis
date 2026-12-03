// MG-428 playhead synchronization through real widgets (offscreen): LayeredRollWidget bound to a StudioDocument, a
// logical MG-512 TransportService (no device) and RollTransportBridge. The roll shows the song transport position at
// the exact tick; another owner does not move it; F / G / Ctrl+L / Ctrl+Shift+L / Shift+double-click produce exactly
// one request each; a manual Shift+wheel scroll while playing suspends follow and F resumes it; 1,000 playhead
// updates with follow, loop and seeks leave the song bytes, the undo state and the document change count untouched.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QWheelEvent>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "pianoroll_transport.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    qt::TransportService transport{false};
    std::unique_ptr<gui::RollTransportBridge> bridge;
    Rig() {
        Track& t = mtf::fxTrack(song, "Lead");
        for (int i = 0; i < 32; ++i) t.notes.push_back(mtf::fxNote(song, Tick(i) * 480, 480, 60 + (i % 12)));
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(800, 300);
        view.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        view.setSong(&doc.comp());
        Viewport vp = view.viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 8};  // 800 px = 6400 ticks
        vp.scrollY = std::int64_t(127 - 76) * vp.rowHeight;
        view.setViewport(vp);
        bridge = std::make_unique<gui::RollTransportBridge>(&transport, &view, &doc.comp());
    }
    bool loadSong() {
        if (!transport.claimAndLoad(transport::TransportOwner::Song, QStringLiteral("song"), QStringLiteral("song-key"), doc.comp()).ok())
            return false;
        // Logical playback (no device): start and pause so the player holds a position that seeks can move.
        if (!transport.play().ok()) return false;
        transport.pause();
        return true;
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
};

void key(QWidget* w, int k, Qt::KeyboardModifiers m = Qt::NoModifier) {
    QKeyEvent e(QEvent::KeyPress, k, m);
    QApplication::sendEvent(w, &e);
}

}  // namespace

class TestLayeredRollPlayhead : public QObject {
    Q_OBJECT
private slots:
    void playheadFollowsSongTransport();
    void requestsAreSingleAndRefusedWithoutSong();
    void manualScrollSuspendsFollow();
    void noFrameDrivenScoreWrites();
};

void TestLayeredRollPlayhead::playheadFollowsSongTransport() {
    Rig r;
    QVERIFY(!r.view.playhead().visible);
    QVERIFY(r.loadSong());
    r.transport.seek(2.0);  // 120 BPM, 480 PPQ: tick 1920
    r.bridge->refresh();
    QVERIFY(r.view.playhead().visible);
    QCOMPARE(r.view.playhead().tick, Tick(1920));
    QVERIFY(r.view.playheadText().startsWith(QStringLiteral("Playhead 2.1.0")));
    // Overlay line at the tick's x.
    const DrawList dl = r.view.currentDrawList();
    bool line = false;
    for (const DrawBatch& b : dl.batches)
        if (b.layer == DrawLayer::Overlay && b.kind == CmdKind::Lines)
            for (const LineCmd& l : b.lines) line = line || l.x1 == r.view.viewport().xOfTick(1920);
    QVERIFY(line);
    // Loop band from the transport loop.
    r.transport.setLoop(1.0, 3.0);
    r.bridge->refresh();
    QCOMPARE(r.view.playhead().loop.begin, Tick(960));
    QCOMPARE(r.view.playhead().loop.end, Tick(2880));
    // Another owner does not move the roll's playhead.
    Composition one = r.doc.comp();
    QVERIFY(r.transport.claimAndLoad(transport::TransportOwner::InstrumentPreview, QStringLiteral("preview"), QStringLiteral("k2"), one).ok());
    const Tick lastSong = r.view.playhead().tick;  // where the song transport was when it was preempted
    r.transport.seek(5.0);  // moves the preview, not the song
    r.bridge->refresh();
    QCOMPARE(r.view.playhead().tick, lastSong);
    QVERIFY(!r.view.playhead().playing);
}

void TestLayeredRollPlayhead::requestsAreSingleAndRefusedWithoutSong() {
    Rig r;
    QSignalSpy seeks(&r.view, &gui::LayeredRollWidget::seekRequested);
    QSignalSpy loops(&r.view, &gui::LayeredRollWidget::loopRequested);
    QSignalSpy clears(&r.view, &gui::LayeredRollWidget::loopClearRequested);
    r.view.setFocus();
    // Without a song in the transport: one request, refused with a status text.
    key(&r.view, Qt::Key_G);
    QCOMPARE(seeks.count(), 1);
    QVERIFY(r.bridge->lastRefusal().startsWith(QStringLiteral("Nothing to play")));
    QVERIFY(r.view.statusText().startsWith(QStringLiteral("Nothing to play")));
    QVERIFY(r.loadSong());
    // G seeks to the view's left edge (no note cursor): one request.
    key(&r.view, Qt::Key_G);
    QCOMPARE(seeks.count(), 2);
    QVERIFY(r.bridge->lastRefusal().isEmpty());
    // Shift+double-click at x = 400 seeks to tick 3200 (snap off): one request, transport moved.
    QTest::mouseDClick(&r.view, Qt::LeftButton, Qt::ShiftModifier, QPoint(400, 100));
    QCOMPARE(seeks.count(), 3);
    QCOMPARE(seeks.last().at(0).value<mg::Tick>(), Tick(3200) + r.view.viewport().scrollX * 8);
    QCOMPARE(r.view.playhead().tick, Tick(3200) + r.view.viewport().scrollX * 8);
    // Ctrl+L without a selection: no request; with a selection: one request with the span.
    key(&r.view, Qt::Key_L, Qt::ControlModifier);
    QCOMPARE(loops.count(), 0);
    const StableId first = r.doc.comp().tracks[0].notes[0].id, second = r.doc.comp().tracks[0].notes[1].id;
    r.view.adoptSelection({first, second});
    key(&r.view, Qt::Key_L, Qt::ControlModifier);
    QCOMPARE(loops.count(), 1);
    QCOMPARE(r.view.playhead().loop.begin, Tick(0));
    QCOMPARE(r.view.playhead().loop.end, Tick(960));
    key(&r.view, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(clears.count(), 1);
    QVERIFY(r.view.playhead().loop.empty());
}

void TestLayeredRollPlayhead::manualScrollSuspendsFollow() {
    Rig r;
    PlayheadView p;
    p.visible = true;
    p.playing = true;
    p.tick = 0;
    r.view.setPlayhead(p);
    QVERIFY(r.view.followController().active());
    // Playing past the right edge pages the view.
    p.tick = 6000;  // x = 750 > 90% of 800
    r.view.setPlayhead(p);
    QVERIFY(r.view.viewport().scrollX > 0);
    QVERIFY(r.view.viewport().xOfTick(p.tick) >= 0 && r.view.viewport().xOfTick(p.tick) < 720);
    // Manual horizontal wheel scroll while playing suspends follow.
    QWheelEvent wheel(QPointF(200, 100), QPointF(200, 100), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::ShiftModifier,
                      Qt::NoScrollPhase, false);
    QApplication::sendEvent(&r.view, &wheel);
    QVERIFY(r.view.followController().suspended());
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Follow paused (you scrolled). Press F to follow again.")));
    const std::int64_t held = r.view.viewport().scrollX;
    for (int i = 0; i < 50; ++i) {
        p.tick += 400;
        r.view.setPlayhead(p);
        QCOMPARE(r.view.viewport().scrollX, held);  // no automatic scroll while suspended
    }
    // F resumes and brings the playhead back into view.
    r.view.setFocus();
    key(&r.view, Qt::Key_F);
    QVERIFY(r.view.followController().active());
    const std::int64_t x = r.view.viewport().xOfTick(p.tick);
    QVERIFY(x >= 0 && x < 720);
}

void TestLayeredRollPlayhead::noFrameDrivenScoreWrites() {
    Rig r;
    QVERIFY(r.loadSong());
    const std::string before = r.json();
    const bool undoBefore = r.doc.canUndo();
    QSignalSpy changes(&r.doc, &gui::StudioDocument::changed);
    QSignalSpy edits(&r.view, &gui::LayeredRollWidget::editApplied);
    PlayheadView p;
    p.visible = true;
    p.playing = true;
    QElapsedTimer clock;
    clock.start();
    for (int i = 0; i < 1000; ++i) {
        p.tick = Tick(i) * 37;
        if (i % 100 == 0) p.loop = {Tick(i), Tick(i) + 1920};
        r.view.setPlayhead(p);
        if (i % 250 == 0) {
            r.view.setFocus();
            key(&r.view, Qt::Key_G);  // seek through the bridge
        }
        if (i % 333 == 0) (void)r.view.grab();  // real paint with the overlay
    }
    // NFR-002: measured, not asserted (4 seeks and 4 synchronous raster grabs included; other repaints are deferred).
    qInfo("MG-428 timing: 1000 playhead updates handled in %lld ms (offscreen platform)", clock.elapsed());
    QCOMPARE(r.json(), before);
    QCOMPARE(r.doc.canUndo(), undoBefore);
    QCOMPARE(changes.count(), 0);
    QCOMPARE(edits.count(), 0);
}

MG_QTEST_MAIN(test_layered_roll_playhead, TestLayeredRollPlayhead)
#include "test_layered_roll_playhead.moc"
