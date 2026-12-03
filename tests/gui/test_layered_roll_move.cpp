// MG-421 move and resize through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// Shift during a drag constrains the move to the dominant axis; the start handle changes the start with the end fixed;
// every completed drag is one document change and one undo step; Escape, focus loss and a tool change during a drag leave the
// document (revision token, undo state) unchanged and restore the selection from before the press; hovering a handle
// shows a horizontal resize cursor and a hint; Alt+Shift / Alt+Ctrl arrows resize the end / start edge; a locked note
// is refused.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    StableId A = 0, n0 = 0, n1 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    explicit Rig(bool lockN1 = false, bool snap = false) {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        song.tracks[0].notes = {mtf::fxNote(song, 960, 480, 64), mtf::fxNote(song, 1600, 320, 62)};
        song.tracks[0].notes[1].locked = lockN1;
        song.tracks[1].notes = {mtf::fxNote(song, 0, 480, 66)};
        n0 = song.tracks[0].notes[0].id;
        n1 = song.tracks[0].notes[1].id;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks/px, 8 px rows, pitch 72 at the top
        view.setSnapSettings({snap, noteDivision(16)});
    }
    const Note* note(StableId id) const {
        for (const auto& t : doc.comp().tracks)
            for (const auto& n : t.notes)
                if (n.id == id) return &n;
        return nullptr;
    }
    QPoint body(StableId id) const {
        const Note* n = note(id);
        return QPoint(int(view.viewport().xOfTick(n->start + n->duration / 2)), int(view.viewport().yOfPitch(n->pitch) + 3));
    }
    QPoint startEdge(StableId id) const {
        const Note* n = note(id);
        return QPoint(int(view.viewport().xOfTick(n->start)) + 1, int(view.viewport().yOfPitch(n->pitch) + 3));
    }
    void moveTo(QPoint p, Qt::MouseButtons buttons, Qt::KeyboardModifiers mods) {
        QMouseEvent ev(QEvent::MouseMove, QPointF(p), view.mapToGlobal(QPointF(p)), Qt::NoButton, buttons, mods);
        QApplication::sendEvent(&view, &ev);
    }
};

}  // namespace

class TestLayeredRollMove : public QObject {
    Q_OBJECT
private slots:
    void shiftConstrainsToDominantAxis();
    void startHandleKeepsEnd();
    void escapeAndFocusLossRestoreOriginal();
    void hoverShowsResizeHandle();
    void keyboardEdgeResize();
    void lockedNoteRefused();
};

void TestLayeredRollMove::shiftConstrainsToDominantAxis() {
    Rig r;
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const QPoint p = r.body(r.n0);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
    r.moveTo(p + QPoint(80, 10), Qt::LeftButton, Qt::ShiftModifier);  // +640 ticks, ~1 row down -> time only
    QCOMPARE(changed.count(), 0);
    QVERIFY(r.view.statusText().contains(QStringLiteral("time only")));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Move 1 note")));
    QTest::mouseRelease(&r.view, Qt::LeftButton, Qt::ShiftModifier, p + QPoint(80, 10));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.n0)->start, Tick(1600));
    QCOMPARE(r.note(r.n0)->pitch, 64);
    // Pitch only: mostly vertical.
    const QPoint q = r.body(r.n0);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, q);
    r.moveTo(q + QPoint(5, -16), Qt::LeftButton, Qt::ShiftModifier);
    QTest::mouseRelease(&r.view, Qt::LeftButton, Qt::ShiftModifier, q + QPoint(5, -16));
    QCOMPARE(changed.count(), 2);
    QCOMPARE(r.note(r.n0)->start, Tick(1600));
    QCOMPARE(r.note(r.n0)->pitch, 66);
    r.doc.undo();  // one undo step per gesture
    QCOMPARE(r.note(r.n0)->pitch, 64);
}

void TestLayeredRollMove::startHandleKeepsEnd() {
    Rig r;
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const QPoint p = r.startEdge(r.n0);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
    r.moveTo(p - QPoint(30, 0), Qt::LeftButton, {});
    QVERIFY(r.view.statusText().contains(QStringLiteral("Resize start of 1 note: -240 ticks")));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p - QPoint(30, 0));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.n0)->start, Tick(720));
    QCOMPARE(r.note(r.n0)->duration, Tick(720));  // end 1440 unchanged
    // Dragging the start past the end stops one tick before it.
    const QPoint s = r.startEdge(r.n0);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, s);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, s + QPoint(200, 0));
    QCOMPARE(changed.count(), 2);
    QCOMPARE(r.note(r.n0)->duration, Tick(1));
    QCOMPARE(r.note(r.n0)->start + r.note(r.n0)->duration, Tick(1440));
}

void TestLayeredRollMove::escapeAndFocusLossRestoreOriginal() {
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n0));  // selection {n0}
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n0});
    const std::string before = toJson(r.doc.comp()).dump();
    const QString revision = r.doc.revisionToken();
    const bool undoable = r.doc.canUndo();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QSignalSpy selection(&r.view, &gui::LayeredRollWidget::selectionChanged);
    for (int way = 0; way < 3; ++way) {
        const QPoint p = r.body(r.n1);  // unselected: the press selects it
        QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
        r.moveTo(p + QPoint(40, -8), Qt::LeftButton, {});
        QVERIFY(r.view.gesture().dragging());
        if (way == 0) {
            QTest::keyClick(&r.view, Qt::Key_Escape);
        } else if (way == 1) {
            QFocusEvent lost(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
            QApplication::sendEvent(&r.view, &lost);
        } else {
            r.view.setTool(RollTool::Select);  // a tool change also cancels
        }
        QVERIFY(!r.view.gesture().pressed());
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p + QPoint(40, -8));
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n0});  // pre-press selection restored
        QCOMPARE(changed.count(), 0);
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(r.doc.revisionToken(), revision);
        QCOMPARE(r.doc.canUndo(), undoable);
    }
    QVERIFY(selection.count() >= 6);  // press changed it, cancel changed it back (three times)
}

void TestLayeredRollMove::hoverShowsResizeHandle() {
    Rig r;
    r.moveTo(r.startEdge(r.n0), Qt::NoButton, {});
    QCOMPARE(r.view.cursor().shape(), Qt::SizeHorCursor);
    QVERIFY(r.view.statusText().contains(QStringLiteral("start")));
    r.moveTo(r.body(r.n0), Qt::NoButton, {});
    QCOMPARE(r.view.cursor().shape(), Qt::ArrowCursor);
    const Note* n = r.note(r.n0);
    r.moveTo(QPoint(int(r.view.viewport().xOfTick(n->start + n->duration)) - 2, r.body(r.n0).y()), Qt::NoButton, {});
    QCOMPARE(r.view.cursor().shape(), Qt::SizeHorCursor);
    QVERIFY(r.view.statusText().contains(QStringLiteral("end")));
}

void TestLayeredRollMove::keyboardEdgeResize() {
    Rig r(false, true);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n0));
    QTest::keyClick(&r.view, Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.n0)->duration, Tick(600));
    QTest::keyClick(&r.view, Qt::Key_Left, Qt::AltModifier | Qt::ControlModifier);
    QCOMPARE(changed.count(), 2);
    QCOMPARE(r.note(r.n0)->start, Tick(840));
    QCOMPARE(r.note(r.n0)->start + r.note(r.n0)->duration, Tick(1560));
    r.doc.undo();
    QCOMPARE(r.note(r.n0)->start, Tick(960));
}

void TestLayeredRollMove::lockedNoteRefused() {
    Rig r(true);
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    const QPoint p = r.startEdge(r.n1);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
    r.moveTo(p - QPoint(20, 0), Qt::LeftButton, {});
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p - QPoint(20, 0));
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.note_locked"));
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

MG_QTEST_MAIN(test_layered_roll_move, TestLayeredRollMove)
#include "test_layered_roll_move.moc"
