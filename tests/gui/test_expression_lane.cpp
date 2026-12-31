// MG-424 expression lanes through real widget input (offscreen): ExpressionLaneWidget under a LayeredRollWidget +
// LayeredRollEditor + StudioDocument. Drawing a CC 11 line writes grid points as one document change (other events
// untouched, canonical order, undo exact); sustain writes only 0/127; pitch bend clamps at 8191; reserved controllers
// cannot be chosen; Alt-drag erases a span; Escape cancels; keys 1-6 set the selection's articulation; a locked track
// refuses.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "expression_lane.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

constexpr int kH = 128;  // controller value = 127 - y

struct Rig {
    Composition song;
    StableId A = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    gui::ExpressionLaneWidget lane;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    explicit Rig(bool lockA = false) {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        song.tracks[0].notes = {mtf::fxNote(song, 0, 240, 64), mtf::fxNote(song, 480, 240, 62)};
        song.tracks[0].controls = {{0, ControlType::ProgramChange, 3, 0}, {240, ControlType::ControlChange, 7, 90}};
        song.tracks[0].locked = lockA;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks per pixel
        view.setSnapSettings({true, noteDivision(16)});
        lane.resize(320, kH);
        lane.attachRoll(&view);
    }
    const Track& a() const { return doc.comp().tracks[0]; }
    void moveTo(QPoint p, Qt::KeyboardModifiers mods = {}) {
        QMouseEvent ev(QEvent::MouseMove, QPointF(p), lane.mapToGlobal(QPointF(p)), Qt::NoButton, Qt::LeftButton, mods);
        QApplication::sendEvent(&lane, &ev);
    }
    void draw(QPoint from, QPoint to, Qt::KeyboardModifiers mods = {}) {
        QTest::mousePress(&lane, Qt::LeftButton, mods, from);
        moveTo(to, mods);
        QTest::mouseRelease(&lane, Qt::LeftButton, mods, to);
    }
};

}  // namespace

class TestExpressionLane : public QObject {
    Q_OBJECT
private slots:
    void drawControllerLine();
    void sustainBendAndReserved();
    void eraseAndCancel();
    void articulationKeys();
    void lockedTrackRefused();
    void shiftDragDrawsARamp();
};

void TestExpressionLane::drawControllerLine() {
    Rig r;
    QCOMPARE(r.lane.lane(), controllerLane(11));
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mousePress(&r.lane, Qt::LeftButton, {}, QPoint(0, 127 - 20));
    r.moveTo(QPoint(60, 127 - 100));
    QCOMPARE(changed.count(), 0);  // preview only
    QCOMPARE(r.lane.preview().size(), std::size_t(5));
    QTest::mouseRelease(&r.lane, Qt::LeftButton, {}, QPoint(60, 127 - 100));
    QCOMPARE(changed.count(), 1);
    const std::vector<LaneValue> want = {{0, 20}, {120, 40}, {240, 60}, {360, 80}, {480, 100}};
    QCOMPARE(laneValues(r.a(), controllerLane(11)), want);
    QCOMPARE(laneValues(r.a(), controllerLane(7)), (std::vector<LaneValue>{{240, 90}}));  // other lane untouched
    QCOMPARE(r.a().controls.front().type, ControlType::ProgramChange);                    // program change untouched
    QVERIFY(controlsCanonical(r.a()));
    QCOMPARE(r.a().notes, r.song.tracks[0].notes);
    QVERIFY(r.lane.accessibleDescription().contains(QStringLiteral("CC 11 lane")));
    QVERIFY(r.lane.accessibleDescription().contains(QStringLiteral("5 point")));
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

void TestExpressionLane::sustainBendAndReserved() {
    Rig r;
    QSignalSpy refusedLane(&r.lane, &gui::ExpressionLaneWidget::statusChanged);
    const Status s = r.lane.setLane(controllerLane(0));
    QVERIFY(!s.ok());
    QCOMPARE(QString::fromStdString(s.error().code), QStringLiteral("pianoroll.controller_reserved"));
    QCOMPARE(r.lane.lane(), controllerLane(11));  // unchanged
    QVERIFY(!r.lane.setLane(controllerLane(120)).ok());
    QVERIFY(r.lane.setLane(sustainLane()).ok());
    r.draw(QPoint(0, 127 - 10), QPoint(60, 127 - 120));
    for (const auto& v : laneValues(r.a(), sustainLane())) QVERIFY(v.value == 0 || v.value == 127);
    QCOMPARE(laneValues(r.a(), sustainLane()).front().value, 0);
    QCOMPARE(laneValues(r.a(), sustainLane()).back().value, 127);
    QVERIFY(r.lane.setLane(pitchBendLane()).ok());
    QTest::mouseClick(&r.lane, Qt::LeftButton, {}, QPoint(30, -5));  // above the lane: maximum
    QCOMPARE(laneValues(r.a(), pitchBendLane()), (std::vector<LaneValue>{{240, 8191}}));
    // [ and ] cycle through the standard lanes.
    QTest::keyClick(&r.lane, Qt::Key_BracketRight);
    QCOMPARE(r.lane.lane(), pressureLane());
}

void TestExpressionLane::eraseAndCancel() {
    Rig r;
    r.draw(QPoint(0, 127 - 20), QPoint(60, 127 - 100));
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    r.draw(QPoint(10, 50), QPoint(40, 50), Qt::AltModifier);  // ticks 80..320: erases 120 and 240
    QCOMPARE(changed.count(), 1);
    QCOMPARE(laneValues(r.a(), controllerLane(11)), (std::vector<LaneValue>{{0, 20}, {360, 80}, {480, 100}}));
    const std::string before = toJson(r.doc.comp()).dump();
    QTest::mousePress(&r.lane, Qt::LeftButton, {}, QPoint(5, 10));
    r.moveTo(QPoint(50, 100));
    QVERIFY(r.lane.drawing());
    QTest::keyClick(&r.lane, Qt::Key_Escape);
    QVERIFY(!r.lane.drawing());
    QTest::mouseRelease(&r.lane, Qt::LeftButton, {}, QPoint(50, 100));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

void TestExpressionLane::articulationKeys() {
    Rig r;
    QVERIFY(r.lane.setLane(articulationLane()).ok());
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.lane, Qt::Key_2);  // staccato
    QCOMPARE(changed.count(), 1);
    for (const auto& n : r.a().notes) QCOMPARE(n.articulation, Articulation::Staccato);
    QCOMPARE(r.a().notes[0].velocity, r.song.tracks[0].notes[0].velocity);
    QTest::keyClick(&r.lane, Qt::Key_2);  // no change: refused as no-op, no document change
    QCOMPARE(changed.count(), 1);
}

void TestExpressionLane::lockedTrackRefused() {
    Rig r(true);
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    r.draw(QPoint(0, 50), QPoint(60, 50));
    QCOMPARE(refused.count(), 1);
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

// MG-1533 FR-001, FR-002: Shift-drag writes a point at every grid step, also where the value stays the same; the plain drag of
// the same two places leaves those out. It is one change, and one Undo takes it back.
void TestExpressionLane::shiftDragDrawsARamp() {
    const QPoint from(0, 127 - 60), to(60, 127 - 62);
    Rig plain;
    plain.draw(from, to);
    QCOMPARE(laneValues(plain.a(), controllerLane(11)), (std::vector<LaneValue>{{0, 60}, {120, 61}, {360, 62}}));
    Rig r;
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    r.draw(from, to, Qt::ShiftModifier);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(laneValues(r.a(), controllerLane(11)), (std::vector<LaneValue>{{0, 60}, {120, 61}, {240, 61}, {360, 62}, {480, 62}}));
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
    // Downwards on the pitch bend lane: every step is there and none goes back up.
    QVERIFY(r.lane.setLane(pitchBendLane()).ok());
    r.draw(QPoint(0, 20), QPoint(60, 100), Qt::ShiftModifier);
    const auto bend = laneValues(r.a(), pitchBendLane());
    QCOMPARE(bend.size(), std::size_t(5));
    for (std::size_t i = 1; i < bend.size(); ++i) QVERIFY(bend[i].tick == Tick(120) * Tick(i) && bend[i].value < bend[i - 1].value);
}

MG_QTEST_MAIN(test_expression_lane, TestExpressionLane)
#include "test_expression_lane.moc"
