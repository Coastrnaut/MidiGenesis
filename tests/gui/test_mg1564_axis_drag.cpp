// MG-1564 (backlog.cap_0197.ac03_drag_keeps_initial_axis): with More, Keep the first drag direction, three dragged notes keep
// their pitches when the hand slips down after going right, and their starts when it slips sideways after going up. Without
// it the same drag changes both, as before. Studio window, offscreen.
#include "mg_test_main.h"
#include "mg1564_window.h"

#include <QApplication>
#include <QMouseEvent>

using namespace mg;

namespace {

Composition threeNotes() {
    Composition c;
    c.title = "Axis";
    Track& t = mg1564::addTrack(c, "Lead", TrackRole::Lead);
    for (int i = 0; i < 3; ++i) mg1564::addNote(c, t, 480 + i * 480, 480, 60 + 2 * i);
    return c;
}

}  // namespace

class TestMg1564AxisDrag : public QObject {
    Q_OBJECT
private slots:
    void firstDirectionIsKept();
};

void TestMg1564AxisDrag::firstDirectionIsKept() {
    mg1564::Studio r(threeNotes());
    QVERIFY(r.ready(74));
    // All three notes by the second one, through the given points; how far start and pitch of every note went.
    const auto drag = [&](const std::vector<QPoint>& path, Qt::KeyboardModifiers held = {}) {
        const std::vector<Note> before = r.song().tracks[0].notes;
        QTest::keyClick(r.roll, Qt::Key_A, Qt::ControlModifier);
        const auto& vp = r.roll->viewport();
        const QPoint from(int(vp.xOfTick(before[1].start + 240)), int(vp.yOfPitch(before[1].pitch)) + 5);
        QTest::mousePress(r.roll, Qt::LeftButton, {}, from);
        for (const QPoint& p : path) {
            QMouseEvent move(QEvent::MouseMove, QPointF(from + p), r.roll->mapToGlobal(QPointF(from + p)), Qt::NoButton, Qt::LeftButton, held);
            QApplication::sendEvent(r.roll, &move);
        }
        QTest::mouseRelease(r.roll, Qt::LeftButton, held, from + path.back());
        const std::vector<Note>& after = r.song().tracks[0].notes;
        std::vector<std::pair<Tick, int>> went;
        for (const Note& b : before)
            for (const Note& a : after)
                if (a.id == b.id) went.push_back({a.start - b.start, a.pitch - b.pitch});
        return went;
    };
    const auto all = [](Tick ticks, int semitones) { return std::vector<std::pair<Tick, int>>(3, {ticks, semitones}); };
    const std::vector<QPoint> rightThenDown = {{7, 1}, {60, 5}, {60, 70}}, upThenRight = {{1, -8}, {70, -20}};
    const std::string song = r.json();

    QVERIFY(!r.roll->gesture().firstAxisLock());  // off at first
    QCOMPARE(drag(rightThenDown), all(480, -7));
    r.doc().undo();
    QCOMPARE(r.json(), song);

    QVERIFY(r.choose("rollKeepDragDirection"));
    QSignalSpy changed(&r.doc(), &gui::StudioDocument::changed);
    QCOMPARE(drag(rightThenDown), all(480, 0));  // planted fault "axis from the whole path" fails here
    QCOMPARE(changed.count(), 1);
    r.doc().undo();
    QCOMPARE(r.json(), song);
    QCOMPARE(drag(upThenRight), all(0, 2));
    r.doc().undo();
    QCOMPARE(drag(rightThenDown, Qt::ShiftModifier), all(480, 0));  // Shift does not choose again
    r.doc().undo();
    QCOMPARE(r.json(), song);

    QVERIFY(r.choose("rollKeepDragDirection"));  // and off again
    QCOMPARE(drag(rightThenDown), all(480, -7));
}

MG_QTEST_MAIN(test_mg1564_axis_drag, TestMg1564AxisDrag)
#include "test_mg1564_axis_drag.moc"
