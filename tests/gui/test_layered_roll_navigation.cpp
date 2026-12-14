// MG-418 zoom and pan through real widget input (offscreen). CTest runs this binary at Qt display scale factors 1,
// 1.25, 1.5 and 2 (QT_SCALE_FACTOR, emulated by Qt; no physical monitor). Wheel events carry fractional logical
// positions as at fractional scales; the roll floors them. Checks: Ctrl+wheel time zoom keeps the anchor tick in the
// anchor pixel, Alt+wheel keeps the anchor pitch row, plain/Shift wheel scroll by 3 rows / 48 px and back exactly,
// fine wheels equal notched ones, keyboard zoom/scroll/fit, the piano keyboard follows, the song never changes.
#include "mg_test_main.h"
#include <QtTest>
#include <QSignalSpy>
#include <QWheelEvent>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    mtf::MultiTrack f = mtf::multiTrack();
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    gui::PianoKeyboardWidget kb;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        doc.setComposition(f.song, QStringLiteral("fixture"));
        view.resize(320, 200);
        kb.resize(64, 200);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(f.b);
        kb.attachRoll(&view);
        view.setViewport(mtf::multiTrackView());
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
    void wheel(QPointF pos, QPoint angle, Qt::KeyboardModifiers mods) {
        QWheelEvent e(pos, view.mapToGlobal(pos), QPoint(), angle, Qt::NoButton, mods, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&view, &e);
    }
    bool keyboardAligned() const {
        const Viewport rv = view.viewport();
        for (const KeyRow& k : kb.currentLayout().keys)
            if (k.y != rv.yOfPitch(k.pitch) || k.h != rv.rowHeight) return false;
        return true;
    }
};

// Wheel events with a time and a gesture phase, as a device sends them.
struct WheelView : gui::LayeredRollWidget {
    WheelView() {
        resize(320, 200);
        setViewport(mtf::multiTrackView());
    }
    void wheel(quint64 ms, QPoint angle, Qt::KeyboardModifiers mods, Qt::ScrollPhase phase = Qt::NoScrollPhase) {
        QWheelEvent e(QPointF(100, 100), QPointF(100, 100), QPoint(), angle, Qt::NoButton, mods, phase, false);
        e.setTimestamp(ms);
        wheelEvent(&e);
    }
};

bool sameZoom(const Viewport& a, const Viewport& b) { return a.zoom == b.zoom && a.rowHeight == b.rowHeight; }

bool anchoredH(const Viewport& before, const Viewport& after, std::int64_t ax) {
    const Tick t = before.firstTickAtX(ax);
    const TickRange span = after.pixelSpan(ax);
    return (t >= span.begin && t < span.end) || after.xOfTick(t) == ax;
}

}  // namespace

class TestLayeredRollNavigation : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        const QByteArray f = qgetenv("QT_SCALE_FACTOR");
        qInfo("display scale factor: %s, device pixel ratio %.2f", f.isEmpty() ? "1 (default)" : f.constData(),
              qApp->devicePixelRatio());
        if (!f.isEmpty()) QCOMPARE(qApp->devicePixelRatio(), f.toDouble());  // the emulated scale is really in effect
    }
    void ctrlWheelZoomsTimeAtPointer();
    void altWheelZoomsRowsAtPointer();
    void wheelScrollsAndReturnsExactly();
    void fineWheelEqualsNotch();
    void keyboardZoomScrollAndFit();
    void emptySongNothingToFit();
    void wheelZoomDuringDragCommitsOnce();
    void keyboardZoomAnchorsAtPointerOverRoll();
    void scrollResidueDoesNotZoom();
};

void TestLayeredRollNavigation::ctrlWheelZoomsTimeAtPointer() {
    Rig r;
    const std::string before = r.json();
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Zoom: 1 px per 8 ticks, rows 8 px")));
    for (double x : {3.4, 117.6, 250.0, 318.9}) {
        // MG-1566 FR-006: steps at one pointer keep the time that was under it before the first step (no drift from the
        // rounding of each step), so every step is checked against that first view.
        const Viewport first = r.view.viewport();
        for (int dir : {1, 1, -1, -1, -1}) {
            const Viewport vp = r.view.viewport();
            r.wheel(QPointF(x, 50.5), QPoint(0, 120 * dir), Qt::ControlModifier);
            const Viewport now = r.view.viewport();
            QVERIFY(!(now.zoom == vp.zoom));
            QCOMPARE(now.scrollY, vp.scrollY);
            QVERIFY(anchoredH(first, now, std::int64_t(std::floor(x))));  // floored logical pixel is the anchor
            // Each step on its own also keeps the time that was under the pointer within 2 px of it (a loose step bound).
            const std::int64_t ax = std::int64_t(std::floor(x));
            QVERIFY(std::llabs(std::int64_t(now.xOfTick(vp.firstTickAtX(ax))) - ax) <= 2);
        }
    }
    QCOMPARE(r.json(), before);
}

void TestLayeredRollNavigation::altWheelZoomsRowsAtPointer() {
    Rig r;
    for (double y : {5.5, 99.2, 180.7}) {
        for (int dir : {1, 1, -1}) {
            const Viewport vp = r.view.viewport();
            const int pitch = vp.pitchAtY(std::int64_t(std::floor(y)));
            r.wheel(QPointF(40.3, y), QPoint(0, 120 * dir), Qt::AltModifier);
            const Viewport now = r.view.viewport();
            QVERIFY(now.rowHeight != vp.rowHeight);
            QCOMPARE(now.pitchAtY(std::int64_t(std::floor(y))), pitch);
            QVERIFY(r.keyboardAligned());  // the piano keyboard follows
        }
    }
}

void TestLayeredRollNavigation::wheelScrollsAndReturnsExactly() {
    Rig r;
    const Viewport start = r.view.viewport();
    r.wheel(QPointF(10, 10), QPoint(0, -120), {});
    QCOMPARE(r.view.viewport().scrollY, start.scrollY + 3 * start.rowHeight);
    QVERIFY(r.keyboardAligned());
    r.wheel(QPointF(10, 10), QPoint(0, -120), Qt::ShiftModifier);
    QCOMPARE(r.view.viewport().scrollX, start.scrollX + 48);
    r.wheel(QPointF(10, 10), QPoint(0, 120), Qt::ShiftModifier);
    r.wheel(QPointF(10, 10), QPoint(0, 120), {});
    QVERIFY(r.view.viewport() == start);
}

void TestLayeredRollNavigation::fineWheelEqualsNotch() {
    for (Qt::KeyboardModifiers m : {Qt::KeyboardModifiers(), Qt::KeyboardModifiers(Qt::ShiftModifier),
                                    Qt::KeyboardModifiers(Qt::ControlModifier), Qt::KeyboardModifiers(Qt::AltModifier)}) {
        Rig a, b;
        a.wheel(QPointF(77.5, 66.5), QPoint(0, -120), m);
        for (int i = 0; i < 8; ++i) b.wheel(QPointF(77.5, 66.5), QPoint(0, -15), m);
        QVERIFY(a.view.viewport() == b.view.viewport());
    }
}

void TestLayeredRollNavigation::keyboardZoomScrollAndFit() {
    Rig r;
    const std::string before = r.json();
    QCursor::setPos(-5000, -5000);  // pointer away from the roll: keyboard zoom anchors at the centre
    const Viewport v0 = r.view.viewport();
    QTest::keyClick(&r.view, Qt::Key_Equal, Qt::ControlModifier);
    const Viewport v1 = r.view.viewport();
    QCOMPARE(nearestZoomIndex(v1.zoom), nearestZoomIndex(v0.zoom) + 1);
    QVERIFY(anchoredH(v0, v1, r.view.width() / 2));
    QTest::keyClick(&r.view, Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(r.view.viewport().zoom, v0.zoom);
    QTest::keyClick(&r.view, Qt::Key_Equal, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.view.viewport().rowHeight, 10);
    QTest::keyClick(&r.view, Qt::Key_Minus, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.view.viewport().rowHeight, 8);
    const Viewport s0 = r.view.viewport();
    QTest::keyClick(&r.view, Qt::Key_PageDown);
    QCOMPARE(r.view.viewport().scrollY, s0.scrollY + 12 * 8);
    QTest::keyClick(&r.view, Qt::Key_PageUp);
    QTest::keyClick(&r.view, Qt::Key_PageDown, Qt::ControlModifier);
    QCOMPARE(r.view.viewport().scrollX, s0.scrollX + r.view.width());
    QTest::keyClick(&r.view, Qt::Key_PageUp, Qt::ControlModifier);
    QVERIFY(r.view.viewport() == s0);
    QCOMPARE(r.json(), before);  // Ctrl+= never changed velocities
    // X fits the song: every note of every track fully visible.
    QTest::keyClick(&r.view, Qt::Key_X);
    const Viewport fx = r.view.viewport();
    for (const auto& t : r.editor->scene()->tracks())
        for (const auto& n : t.items) {
            const PixelRect rc = fx.noteRect(n);
            QVERIFY(rc.x >= 0 && rc.x + rc.w <= fx.width && rc.y >= 0 && rc.y + rc.h <= fx.height);
        }
    QVERIFY(r.keyboardAligned());
    // Z fits the selection (all notes of the active track B).
    r.view.gesture().selectAll(*r.editor->scene());
    QVERIFY(!r.view.gesture().selectedIds().empty());
    QTest::keyClick(&r.view, Qt::Key_Z);
    const Viewport fz = r.view.viewport();
    for (StableId id : r.view.gesture().selectedIds()) {
        const PixelRect rc = fz.noteRect(*r.editor->scene()->findNote(id));
        QVERIFY(rc.x >= 0 && rc.x + rc.w <= fz.width && rc.y >= 0 && rc.y + rc.h <= fz.height);
    }
    QCOMPARE(r.json(), before);
}

void TestLayeredRollNavigation::emptySongNothingToFit() {
    gui::StudioDocument doc;
    Composition empty;
    mtf::fxTrack(empty, "A");
    doc.setComposition(empty, QStringLiteral("empty"));
    gui::LayeredRollWidget view;
    view.resize(320, 200);
    gui::LayeredRollEditor editor(&doc, &view);
    view.setViewport(mtf::multiTrackView());
    const Viewport before = view.viewport();
    QTest::keyClick(&view, Qt::Key_X);
    QVERIFY(view.viewport() == before);
    QCOMPARE(view.statusText(), QStringLiteral("Nothing to fit."));
    QTest::keyClick(&view, Qt::Key_Z);
    QVERIFY(view.viewport() == before);
}

void TestLayeredRollNavigation::wheelZoomDuringDragCommitsOnce() {
    Rig r;
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const NoteItem* n = nullptr;
    for (const auto& t : r.editor->scene()->tracks())
        if (t.trackId == r.f.b) n = &t.items.front();
    QVERIFY(n);
    const Viewport vp = r.view.viewport();
    const QPoint p0(int(vp.xOfTick(n->start)) + 2, int(vp.yOfPitch(n->pitch) + 3));
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p0);
    QTest::mouseMove(&r.view, p0 + QPoint(20, 0));
    r.wheel(QPointF(p0 + QPoint(20, 0)), QPoint(0, 120), Qt::ControlModifier);  // zoom while dragging
    QCOMPARE(changed.count(), 0);  // zooming commits nothing
    QTest::mouseMove(&r.view, p0 + QPoint(30, 0));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p0 + QPoint(30, 0));
    QCOMPARE(changed.count(), 1);  // the drag is still one edit
}

void TestLayeredRollNavigation::keyboardZoomAnchorsAtPointerOverRoll() {
    Rig r;
    r.view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&r.view));
    const QPoint local(57, 40);
    QCursor::setPos(r.view.mapToGlobal(local));
    if (r.view.mapFromGlobal(QCursor::pos()) != local) QSKIP("the platform cannot place the pointer");
    const Viewport v0 = r.view.viewport();
    QTest::keyClick(&r.view, Qt::Key_Equal, Qt::ControlModifier);
    QVERIFY(anchoredH(v0, r.view.viewport(), local.x()));
}

// MG-1562 FR-001: Ctrl or Alt pressed while a scroll is still running does not zoom.
void TestLayeredRollNavigation::scrollResidueDoesNotZoom() {
    const QPoint down(0, -120);
    {
        WheelView v;
        Viewport at = v.viewport();
        v.wheel(1000, down, {});
        for (quint64 ms : {1050, 1180, 1330}) {  // never more than 150 ms of rest
            const Viewport was = v.viewport();
            v.wheel(ms, down, Qt::ControlModifier);
            QVERIFY(sameZoom(v.viewport(), was));
            QCOMPARE(v.viewport().scrollY, was.scrollY + 3 * was.rowHeight);  // the scroll goes on
        }
        at = v.viewport();
        v.wheel(1481, down, Qt::ControlModifier);  // 151 ms: a new movement
        QVERIFY(!(v.viewport().zoom == at.zoom));
        at = v.viewport();
        v.wheel(1500, down, Qt::ControlModifier);  // a running zoom stays a zoom
        QVERIFY(!(v.viewport().zoom == at.zoom));
    }
    {   // Alt turns the wheel axis on Windows; a horizontal scroll stays horizontal.
        WheelView v;
        const Viewport at = v.viewport();
        v.wheel(1000, down, {});
        v.wheel(1040, QPoint(-120, 0), Qt::AltModifier);
        QVERIFY(sameZoom(v.viewport(), at));
        QCOMPARE(v.viewport().scrollY, at.scrollY + 6 * at.rowHeight);
        QCOMPARE(v.viewport().scrollX, at.scrollX);
        v.wheel(1080, down, Qt::ShiftModifier);
        v.wheel(1120, down, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY(sameZoom(v.viewport(), at));
        QCOMPARE(v.viewport().scrollX, at.scrollX + 2 * 48);
        v.wheel(2000, QPoint(120, 0), Qt::AltModifier);
        QVERIFY(v.viewport().rowHeight != at.rowHeight);
    }
    {   // A device that reports its gesture: the phase decides, not the time.
        WheelView v;
        const Viewport at = v.viewport();
        v.wheel(1000, down, {}, Qt::ScrollBegin);
        v.wheel(1400, down, Qt::ControlModifier, Qt::ScrollUpdate);
        v.wheel(1800, down, Qt::ControlModifier, Qt::ScrollMomentum);
        v.wheel(1810, QPoint(), Qt::ControlModifier, Qt::ScrollEnd);
        QVERIFY(sameZoom(v.viewport(), at));
        v.wheel(1820, down, Qt::ControlModifier, Qt::ScrollBegin);
        QVERIFY(!(v.viewport().zoom == at.zoom));
    }
    {   // No time given: every event counts as new.
        WheelView v;
        const Viewport at = v.viewport();
        v.wheel(0, down, {});
        v.wheel(0, down, Qt::ControlModifier);
        QVERIFY(!(v.viewport().zoom == at.zoom));
    }
}

MG_QTEST_MAIN(test_layered_roll_navigation, TestLayeredRollNavigation)
#include "test_layered_roll_navigation.moc"
