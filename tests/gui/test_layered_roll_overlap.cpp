// MG-415 overlap selection through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor +
// StudioDocument. A press on overlapping notes opens the "Overlapping notes" list instead of editing a guessed note;
// the list is operated with the keyboard only (Down/Up/Tab/Shift+Tab with wrap, Home/End, Enter, Escape); the
// highlighted candidate is outlined in the roll; a repeated click cycles; picking changes nothing in the song; after
// picking, a drag moves only the picked note; a song change closes the list.
#include "mg_test_main.h"
#include <QListWidget>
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
    StableId A = 0, B = 0, a1 = 0, a2 = 0, a3 = 0, b1 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        Track& a = mtf::fxTrack(song, "A");
        A = a.id;
        a.notes = {mtf::fxNote(song, 0, 480, 60), mtf::fxNote(song, 0, 480, 60), mtf::fxNote(song, 240, 480, 60)};
        a1 = a.notes[0].id; a2 = a.notes[1].id; a3 = a.notes[2].id;
        Track& b = mtf::fxTrack(song, "B");
        B = b.id;
        b.notes = {mtf::fxNote(song, 0, 480, 60)};
        b1 = b.notes[0].id;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());
    }
    QPoint at(std::int64_t x, int pitch) const { return QPoint(int(x), int(view.viewport().yOfPitch(pitch) + 3)); }
    QListWidget* list() const { return view.pickListWidget(); }
    std::string json() const { return toJson(doc.comp()).dump(); }
    StableId highlighted() const { return list()->currentItem()->data(Qt::UserRole).toULongLong(); }
};

}  // namespace

class TestLayeredRollOverlap : public QObject {
    Q_OBJECT
private slots:
    void keyboardOnlyPickThenDragEditsOnlyPicked();
    void escapeCancels();
    void tabHomeEndAndHighlight();
    void repeatedClickCycles();
    void songChangeClosesList();
};

void TestLayeredRollOverlap::keyboardOnlyPickThenDragEditsOnlyPicked() {
    Rig r;
    const std::string before = r.json();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(10, 60));
    QTest::mouseMove(&r.view, r.at(50, 60));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(50, 60));
    QCOMPARE(changed.count(), 0);  // no ambiguous edit
    QVERIFY(!r.list()->isHidden());
    QCOMPARE(r.list()->objectName(), QStringLiteral("overlapPickList"));
    QCOMPARE(r.list()->accessibleName(), QStringLiteral("Overlapping notes"));
    QCOMPARE(r.list()->count(), 2);  // focus mode: only A's two duplicates (B is context)
    QVERIFY(r.list()->item(0)->text().contains(QStringLiteral("C4 (60)")));
    QCOMPARE(r.highlighted(), r.a2);  // front-most first
    QVERIFY(r.view.gesture().selection().empty());
    QTest::keyClick(r.list(), Qt::Key_Down);
    QCOMPARE(r.highlighted(), r.a1);
    QTest::keyClick(r.list(), Qt::Key_Down);  // wraps
    QCOMPARE(r.highlighted(), r.a2);
    QTest::keyClick(r.list(), Qt::Key_Up);    // wraps backwards
    QCOMPARE(r.highlighted(), r.a1);
    QTest::keyClick(r.list(), Qt::Key_Return);
    QVERIFY(r.list()->isHidden());
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.a1});
    QCOMPARE(r.json(), before);  // picking changed nothing
    // Now unambiguous: the drag moves only the picked note.
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(10, 60));
    QVERIFY(r.list()->isHidden());
    QTest::mouseMove(&r.view, r.at(30, 60));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(30, 60));
    QCOMPARE(changed.count(), 1);
    const Composition& now = r.doc.comp();
    int moved = 0;
    for (const auto& n : now.tracks[0].notes) {
        if (n.id == r.a1) { QCOMPARE(n.start, Tick(160)); ++moved; }
        if (n.id == r.a2) QCOMPARE(n.start, Tick(0));
    }
    QCOMPARE(moved, 1);
    QVERIFY(now.tracks[1] == r.song.tracks[1]);
}

void TestLayeredRollOverlap::escapeCancels() {
    Rig r;
    const std::string before = r.json();
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(40, 60));  // A: a1, a2, a3
    QVERIFY(!r.list()->isHidden());
    QCOMPARE(r.list()->count(), 3);
    QTest::keyClick(r.list(), Qt::Key_Escape);
    QVERIFY(r.list()->isHidden());
    QVERIFY(r.view.gesture().selection().empty());
    QCOMPARE(r.json(), before);
}

void TestLayeredRollOverlap::tabHomeEndAndHighlight() {
    Rig r;
    r.editor->setMultiTrack({r.A, r.B});  // duplicates across tracks join the list
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(10, 60));
    QCOMPARE(r.list()->count(), 3);
    QTest::keyClick(r.list(), Qt::Key_End);
    QCOMPARE(r.highlighted(), r.b1);
    QTest::keyClick(r.list(), Qt::Key_Home);
    QCOMPARE(r.highlighted(), r.a2);
    QTest::keyClick(r.list(), Qt::Key_Tab);
    QCOMPARE(r.highlighted(), r.a1);
    QTest::keyClick(r.list(), Qt::Key_Backtab);
    QCOMPARE(r.highlighted(), r.a2);
    // The highlighted candidate is outlined in the roll (Overlay layer, note identity kept).
    bool outlined = false;
    for (const auto& b : r.view.currentDrawList().batches)
        if (b.layer == DrawLayer::Overlay)
            for (const auto& rc : b.rects) outlined = outlined || rc.noteId == r.a2;
    QVERIFY(outlined);
    QTest::keyClick(r.list(), Qt::Key_End);
    QTest::keyClick(r.list(), Qt::Key_Enter);
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.b1});
}

void TestLayeredRollOverlap::repeatedClickCycles() {
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(10, 60));
    QCOMPARE(r.highlighted(), r.a2);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(10, 60));  // same spot: next candidate
    QVERIFY(!r.list()->isHidden());
    QCOMPARE(r.highlighted(), r.a1);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(200, 60));  // elsewhere: list closes
    QVERIFY(r.list()->isHidden());
}

void TestLayeredRollOverlap::songChangeClosesList() {
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(10, 60));
    QVERIFY(!r.list()->isHidden());
    Composition changedSong = r.doc.comp();
    changedSong.title = "changed";
    r.doc.setComposition(changedSong, QStringLiteral("other edit"));
    QVERIFY(r.list()->isHidden());
    QVERIFY(r.view.gesture().selection().empty());
}

MG_QTEST_MAIN(test_layered_roll_overlap, TestLayeredRollOverlap)
#include "test_layered_roll_overlap.moc"
