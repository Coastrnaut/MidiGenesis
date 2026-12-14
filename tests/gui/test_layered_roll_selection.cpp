// MG-419 selection tools through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// Lasso (plain / Shift / Ctrl), Alt time range, Shift-click, keyboard cursor commands, Escape; after every change the
// count is drawn (label text) and in the accessible description; the selection is published to and adopted from the
// shared selection model (including a timeline range); the song never changes.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>
#include <set>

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
    StableId A = 0, B = 0, a0 = 0, a1 = 0, a2 = 0, a3 = 0, b0 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        Track& a = song.tracks[0];
        A = a.id;
        a.notes = {mtf::fxNote(song, 0, 240, 60), mtf::fxNote(song, 480, 240, 62), mtf::fxNote(song, 960, 240, 64),
                   mtf::fxNote(song, 1440, 240, 65)};
        a0 = a.notes[0].id; a1 = a.notes[1].id; a2 = a.notes[2].id; a3 = a.notes[3].id;
        Track& b = song.tracks[1];
        B = b.id;
        b.notes = {mtf::fxNote(song, 240, 240, 67)};
        b0 = b.notes[0].id;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks/px, 8 px rows, pitch 72 at the top
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
    std::set<StableId> sel() const {
        const auto v = view.gesture().selectedIds();
        return {v.begin(), v.end()};
    }
    void drag(QPoint from, QPoint to, Qt::KeyboardModifiers m) {
        QTest::mousePress(&view, Qt::LeftButton, m, from);
        QMouseEvent mv(QEvent::MouseMove, QPointF(to), view.mapToGlobal(QPointF(to)), Qt::NoButton, Qt::LeftButton, m);
        QApplication::sendEvent(&view, &mv);
        QTest::mouseRelease(&view, Qt::LeftButton, m, to);
    }
    // The count is drawn as label text and stated in the accessible description and the status text.
    bool countVisible(const QString& expect) const {
        bool drawn = false;
        const DrawList dl = view.currentDrawList();
        for (const auto& b : dl.batches)
            if (b.layer == DrawLayer::Label && b.kind == CmdKind::Texts)
                for (const auto& tx : b.texts) drawn |= QString::fromStdString(tx.text) == expect;
        return drawn && view.selectionText() == expect && view.accessibleDescription().contains(expect);
    }
};

QString many(int n, int tracks, std::initializer_list<StableId> ids) {
    QString s = QStringLiteral("%1 %2 selected in %3 %4").arg(n).arg(n == 1 ? "note" : "notes").arg(tracks).arg(tracks == 1 ? "track" : "tracks");
    // F6-8: the ids are joined with QStringList instead of a loop with a `first` flag. Clang 18.1.3 at -O2 compiled
    // that loop (internal linkage, call sites with 1, 2 and 4 ids) so that the end of its second iteration was
    // `unreachable` in the IR (not at -O1, not in a standalone copy), and the test jumped into a cleanup pad and
    // crashed in _Unwind_Resume. The text is unchanged: "<n> notes selected in <t> track: id, id".
    QStringList parts;
    for (StableId id : ids) parts << QString::number(id);
    if (!parts.isEmpty()) s += QStringLiteral(": ") + parts.join(QStringLiteral(", "));
    return s;
}

}  // namespace

class TestLayeredRollSelection : public QObject {
    Q_OBJECT
private slots:
    void lassoModesAndRange();
    void clicksAndEscape();
    void keyboardSelection();
    void sharedSelectionRoundTrip();
};

void TestLayeredRollSelection::lassoModesAndRange() {
    Rig r;
    const std::string before = r.json();
    QVERIFY(r.countVisible(QStringLiteral("No notes selected")));
    r.drag(QPoint(130, 110), QPoint(1, 78), {});  // pitches 59..63, ticks 8..1047: a0, a1
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1}));
    QVERIFY(r.countVisible(many(2, 1, {r.a0, r.a1})));
    r.drag(QPoint(300, 10), QPoint(115, 75), Qt::ShiftModifier);  // adds a2, a3 (context b0 never)
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1, r.a2, r.a3}));
    QVERIFY(r.countVisible(many(4, 1, {r.a0, r.a1, r.a2, r.a3})));
    r.drag(QPoint(155, 100), QPoint(55, 66), Qt::ControlModifier);  // toggles a1, a2 off
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a3}));
    // While dragging, the lasso rectangle is drawn (dashed overlay); a range spans the full height.
    auto dashedOverlay = [&r]() {
        std::vector<RectCmd> out;
        const DrawList dl = r.view.currentDrawList();
        for (const auto& b : dl.batches)
            if (b.layer == DrawLayer::Overlay && b.kind == CmdKind::Rects && dl.styles[b.style].outline == Outline::Dashed)
                out.insert(out.end(), b.rects.begin(), b.rects.end());
        return out;
    };
    QTest::mousePress(&r.view, Qt::LeftButton, Qt::AltModifier, QPoint(100, 115));
    QMouseEvent mv(QEvent::MouseMove, QPointF(170, 60), r.view.mapToGlobal(QPointF(170, 60)), Qt::NoButton, Qt::LeftButton, Qt::AltModifier);
    QApplication::sendEvent(&r.view, &mv);
    const auto during = dashedOverlay();
    QCOMPARE(during.size(), std::size_t(1));
    QCOMPARE(during[0].x, 100);
    QCOMPARE(during[0].w, 71);
    QCOMPARE(during[0].y, 0);
    QCOMPARE(during[0].h, r.view.height());
    QTest::mouseRelease(&r.view, Qt::LeftButton, Qt::AltModifier, QPoint(170, 115));
    QCOMPARE(r.sel(), (std::set<StableId>{r.a2}));
    // MG-1560 (clarification "How long does the range stay?"): the lasso is gone, the time range it set stays drawn over the
    // full height until Escape.
    const auto kept = dashedOverlay();
    QCOMPARE(kept.size(), std::size_t(1));
    QCOMPARE(kept[0].x, 100);
    QCOMPARE(kept[0].y, 0);
    QCOMPARE(kept[0].h, r.view.height());
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(dashedOverlay().empty());
    r.drag(QPoint(100, 115), QPoint(170, 115), Qt::AltModifier);  // time range ticks 800..1367: a2 only
    QCOMPARE(r.sel(), (std::set<StableId>{r.a2}));
    QVERIFY(r.countVisible(many(1, 1, {r.a2})));
    QCOMPARE(r.json(), before);
}

void TestLayeredRollSelection::clicksAndEscape() {
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(2, 99));  // a0
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ShiftModifier, QPoint(62, 83));  // Shift adds a1
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ShiftModifier, QPoint(62, 83));  // again: still selected
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1}));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QCOMPARE(r.sel(), std::set<StableId>{});
    QVERIFY(r.countVisible(QStringLiteral("No notes selected")));
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(2, 99));
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(250, 20));  // plain click on empty space clears
    QCOMPARE(r.sel(), std::set<StableId>{});
}

void TestLayeredRollSelection::keyboardSelection() {
    Rig r;
    const std::string before = r.json();
    QTest::keyClick(&r.view, Qt::Key_Right, Qt::ControlModifier);
    QCOMPARE(r.sel(), std::set<StableId>{r.a0});
    QVERIFY(r.countVisible(many(1, 1, {r.a0})));
    QTest::keyClick(&r.view, Qt::Key_Right, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1}));
    QTest::keyClick(&r.view, Qt::Key_Space, Qt::ControlModifier);  // toggle the cursor note (a1) off
    QCOMPARE(r.sel(), std::set<StableId>{r.a0});
    QTest::keyClick(&r.view, Qt::Key_End, Qt::ControlModifier | Qt::ShiftModifier);  // a1..a3 added
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1, r.a2, r.a3}));
    QVERIFY(r.countVisible(many(4, 1, {r.a0, r.a1, r.a2, r.a3})));
    QTest::keyClick(&r.view, Qt::Key_Up, Qt::ControlModifier);  // cursor a3 (65): no higher note: stays, replace
    QCOMPARE(r.sel(), std::set<StableId>{r.a3});
    QTest::keyClick(&r.view, Qt::Key_Down, Qt::ControlModifier);  // nearest lower pitch by start: a2 (64)
    QCOMPARE(r.sel(), std::set<StableId>{r.a2});
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(r.countVisible(QStringLiteral("No notes selected")));
    QCOMPARE(r.json(), before);  // Ctrl+arrows never nudged a note
}

void TestLayeredRollSelection::sharedSelectionRoundTrip() {
    Rig r;
    tl::SharedSelection shared;
    r.editor->setSharedSelection(&shared);
    r.drag(QPoint(130, 110), QPoint(1, 78), {});
    QCOMPARE(shared.notes(), (std::vector<StableId>{r.a0, r.a1}));  // published
    shared.setNotes({r.a3, r.b0});  // another view: b0 is context here, so only a3 is adopted
    QCOMPARE(r.sel(), std::set<StableId>{r.a3});
    QCOMPARE(shared.notes(), (std::vector<StableId>{r.a3, r.b0}));  // not overwritten by the adoption
    tl::RangeScope range;
    range.begin = 0;
    range.end = 960;
    range.notes = {r.a0, r.a1, r.b0};
    range.fingerprint = "test-range";
    shared.setRange(range);  // the timeline range's notes are adopted
    QCOMPARE(r.sel(), (std::set<StableId>{r.a0, r.a1}));
    QTest::keyClick(&r.view, Qt::Key_Escape);  // the roll's own change is published again
    QVERIFY(shared.notes().empty());
    r.editor->setSharedSelection(nullptr);
    shared.setNotes({r.a2});
    QVERIFY(r.sel().empty());  // detached
}

MG_QTEST_MAIN(test_layered_roll_selection, TestLayeredRollSelection)
#include "test_layered_roll_selection.moc"
