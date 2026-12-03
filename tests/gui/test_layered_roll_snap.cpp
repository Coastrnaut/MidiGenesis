// MG-417 grid and snap through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// With snapping on, a drag puts the pressed note exactly on the grid; Alt bypasses snapping for the gesture; Right/Left
// nudge by one grid position; division lines are drawn only when snapping is on; a quantize preview is read-only
// (overlay + summary text) and applying it is one undo step; the default (snap off) keeps raw-delta editing.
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
    StableId A = 0, a1 = 0, a2 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        Track& a = mtf::fxTrack(song, "A");
        A = a.id;
        a.notes = {mtf::fxNote(song, 130, 200, 60), mtf::fxNote(song, 1000, 333, 64)};
        a1 = a.notes[0].id;
        a2 = a.notes[1].id;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks per pixel, 8 px rows, pitch 72 at the top
    }
    // Inside the note body: since MG-421 the first 4 px of a note (>= 8 px wide) are its start handle.
    QPoint at(Tick t, int pitch) const { return QPoint(int(view.viewport().xOfTick(t)) + 6, int(view.viewport().yOfPitch(pitch) + 3)); }
    const Note* note(StableId id) const {
        for (const auto& n : doc.comp().tracks[0].notes)
            if (n.id == id) return &n;
        return nullptr;
    }
    void snapOn() { view.setSnapSettings({true, noteDivision(16)}); }
};

void moveWith(QWidget* w, QPoint p, Qt::KeyboardModifiers mods) {
    QMouseEvent e(QEvent::MouseMove, QPointF(p), w->mapToGlobal(QPointF(p)), Qt::NoButton, Qt::LeftButton, mods);
    QApplication::sendEvent(w, &e);
}

int dashedGridLineBatches(const DrawList& dl) {
    int n = 0;
    for (const auto& b : dl.batches)
        if (b.layer == DrawLayer::Grid && b.kind == CmdKind::Lines && dl.styles[b.style].outline == Outline::Dashed) ++n;
    return n;
}

}  // namespace

class TestLayeredRollSnap : public QObject {
    Q_OBJECT
private slots:
    void defaultIsUnsnapped();
    void snappedDragLandsOnGrid();
    void altBypassesSnapping();
    void gridNudgeWithKeys();
    void divisionLinesAndText();
    void quantizePreviewThenApply();
};

void TestLayeredRollSnap::defaultIsUnsnapped() {
    Rig r;
    QVERIFY(!r.view.snapSettings().enabled);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(130, 60));
    QTest::mouseMove(&r.view, r.at(130, 60) + QPoint(50, 0));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(130, 60) + QPoint(50, 0));
    QCOMPARE(r.note(r.a1)->start, Tick(530));  // raw 400-tick delta, as before MG-417
}

void TestLayeredRollSnap::snappedDragLandsOnGrid() {
    Rig r;
    r.snapOn();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const QPoint p0 = r.at(130, 60);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p0);
    for (int dx : {5, 40, -20, 90, 17, 50}) QTest::mouseMove(&r.view, p0 + QPoint(dx, 0));  // wander: preview only
    QCOMPARE(changed.count(), 0);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p0 + QPoint(50, 0));  // +400 ticks -> 530 -> 480
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.note(r.a1)->start, Tick(480));
    // Resize: the end snaps (1333 + 160 = 1493 -> 1440).
    const QPoint e0(int(r.view.viewport().xOfTick(1333)) - 1, int(r.view.viewport().yOfPitch(64) + 3));
    QTest::mousePress(&r.view, Qt::LeftButton, {}, e0);
    QTest::mouseMove(&r.view, e0 + QPoint(20, 0));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, e0 + QPoint(20, 0));
    QCOMPARE(r.note(r.a2)->start + r.note(r.a2)->duration, Tick(1440));
}

void TestLayeredRollSnap::altBypassesSnapping() {
    Rig r;
    r.snapOn();
    const QPoint p0 = r.at(130, 60);
    QTest::mousePress(&r.view, Qt::LeftButton, Qt::AltModifier, p0);
    moveWith(&r.view, p0 + QPoint(50, 0), Qt::AltModifier);
    QTest::mouseRelease(&r.view, Qt::LeftButton, Qt::AltModifier, p0 + QPoint(50, 0));
    QCOMPARE(r.note(r.a1)->start, Tick(530));
    QVERIFY(r.view.snapSettings().enabled);  // the override lasted one gesture only
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(530, 60));
    QTest::mouseMove(&r.view, r.at(530, 60) + QPoint(10, 0));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(530, 60) + QPoint(10, 0));  // 610 -> 600
    QCOMPARE(r.note(r.a1)->start, Tick(600));
}

void TestLayeredRollSnap::gridNudgeWithKeys() {
    Rig r;
    r.snapOn();
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(130, 60));
    QTest::keyClick(&r.view, Qt::Key_Right);
    QCOMPARE(r.note(r.a1)->start, Tick(240));
    QTest::keyClick(&r.view, Qt::Key_Right);
    QCOMPARE(r.note(r.a1)->start, Tick(360));
    QTest::keyClick(&r.view, Qt::Key_Left);
    QCOMPARE(r.note(r.a1)->start, Tick(240));  // exact round trip on the grid
    r.view.setSnapSettings({false, noteDivision(16)});
    QTest::keyClick(&r.view, Qt::Key_Right);  // snap off: one beat as before
    QCOMPARE(r.note(r.a1)->start, Tick(720));
}

void TestLayeredRollSnap::divisionLinesAndText() {
    Rig r;
    QCOMPARE(dashedGridLineBatches(r.view.currentDrawList()), 0);
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Grid 1/16, snap off")));
    r.snapOn();
    QCOMPARE(dashedGridLineBatches(r.view.currentDrawList()), 1);  // 1/16 = 15 px at 8 ticks/px
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Grid 1/16, snap on")));
    r.view.setSnapSettings({true, noteDivision(64)});  // 30 ticks = 3 px: too dense, omitted
    QCOMPARE(dashedGridLineBatches(r.view.currentDrawList()), 0);
    r.view.setSnapSettings({true, noteDivision(8, 3, 2)});
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Grid 1/8 triplet, snap on")));
}

void TestLayeredRollSnap::quantizePreviewThenApply() {
    Rig r;
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    auto none = r.editor->previewQuantize({});
    QVERIFY(!none.ok() && none.error().code == "pianoroll.empty_selection");
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QuantizeOptions o;
    o.division = noteDivision(16);
    auto p = r.editor->previewQuantize(o);
    QVERIFY(p.ok());
    QCOMPARE(p.value().changes.size(), std::size_t(2));
    QCOMPARE(changed.count(), 0);
    QCOMPARE(toJson(r.doc.comp()).dump(), before);  // preview is read-only
    QCOMPARE(r.view.quantizePreviewChanges().size(), std::size_t(2));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Quantize preview: quantize to 1/16: 2 notes move")));
    int outlined = 0;
    for (const auto& b : r.view.currentDrawList().batches)
        if (b.layer == DrawLayer::Overlay)
            for (const auto& rc : b.rects) outlined += (rc.noteId == r.a1 || rc.noteId == r.a2) ? 1 : 0;
    QCOMPARE(outlined, 2);
    r.editor->cancelQuantize();  // cancel: preview gone, song unchanged, nothing to apply
    QVERIFY(!r.editor->hasQuantizePreview());
    QVERIFY(r.view.quantizePreviewChanges().empty());
    QVERIFY(!r.view.accessibleDescription().contains(QStringLiteral("Quantize preview")));
    QVERIFY(!r.editor->applyQuantize().ok());
    QCOMPARE(changed.count(), 0);
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
    QVERIFY(r.editor->previewQuantize(o).ok());
    QVERIFY(r.editor->applyQuantize().ok());
    QCOMPARE(changed.count(), 1);  // one edit
    QCOMPARE(r.note(r.a1)->start, Tick(120));
    QCOMPARE(r.note(r.a2)->start, Tick(960));
    QVERIFY(r.view.quantizePreviewChanges().empty());
    QVERIFY(!r.editor->applyQuantize().ok());  // no preview left
    r.doc.undo();  // one undo step restores the song exactly
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
    // A song change discards an open preview.
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QVERIFY(r.editor->previewQuantize(o).ok());
    r.doc.redo();  // re-applies the quantize: a song change
    QVERIFY(!r.editor->hasQuantizePreview());
    QVERIFY(r.view.quantizePreviewChanges().empty());
}

MG_QTEST_MAIN(test_layered_roll_snap, TestLayeredRollSnap)
#include "test_layered_roll_snap.moc"
