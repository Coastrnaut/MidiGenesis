// MG-420 note creation through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// B toggles the draw tool (mode text); a click on empty space adds exactly one note to the active track as one
// document change and one undo step; dragging sets the length; Escape and focus loss cancel; a locked active track
// refuses with a message and adds nothing; Ctrl+Enter adds after the note cursor while Enter still confirms the scope.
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
    StableId A = 0, B = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    explicit Rig(bool lockA = false) {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        B = song.tracks[1].id;
        song.tracks[0].notes = {mtf::fxNote(song, 960, 240, 64)};
        song.tracks[0].notes[0].velocity = 70;
        song.tracks[1].notes = {mtf::fxNote(song, 0, 480, 62)};
        song.tracks[0].locked = lockA;
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks/px, 8 px rows, pitch 72 at the top
        view.setSnapSettings({true, noteDivision(16)});
    }
    QPoint at(Tick t, int pitch) const { return QPoint(int(view.viewport().xOfTick(t)) + 2, int(view.viewport().yOfPitch(pitch) + 3)); }
    std::vector<Note> notesOf(StableId track) const {
        for (const auto& t : doc.comp().tracks)
            if (t.id == track) return t.notes;
        return {};
    }
};

}  // namespace

class TestLayeredRollCreate : public QObject {
    Q_OBJECT
private slots:
    void clickDrawsOneNoteAsOneEdit();
    void dragSetsLengthAndEscapeCancels();
    void lockedTrackRefuses();
    void keyboardCreateAndEnter();
};

void TestLayeredRollCreate::clickDrawsOneNoteAsOneEdit() {
    Rig r;
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_B);
    QCOMPARE(r.view.tool(), RollTool::Draw);
    QVERIFY(r.view.modeText().contains(QStringLiteral("Draw tool")));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Draw tool")));
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(530, 66));  // tick 528 -> 480 on the 1/16 grid
    QCOMPARE(changed.count(), 1);
    const auto notes = r.notesOf(r.A);
    QCOMPARE(notes.size(), std::size_t(2));
    QCOMPARE(notes[0].start, Tick(480));
    QCOMPARE(notes[0].duration, Tick(120));
    QCOMPARE(notes[0].pitch, 66);
    QCOMPARE(notes[0].velocity, 100);
    QCOMPARE(r.notesOf(r.B).size(), std::size_t(1));  // never the context track
    r.doc.undo();  // one undo step removes exactly the drawn note
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
    QTest::keyClick(&r.view, Qt::Key_B);
    QCOMPARE(r.view.tool(), RollTool::Select);
    QVERIFY(!r.view.modeText().contains(QStringLiteral("Draw tool")));
}

void TestLayeredRollCreate::dragSetsLengthAndEscapeCancels() {
    Rig r;
    r.view.setTool(RollTool::Draw);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    const QPoint p0 = r.at(0, 66);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, p0);
    QTest::mouseMove(&r.view, p0 + QPoint(30, 0));
    QCOMPARE(changed.count(), 0);  // nothing written while dragging
    bool preview = false;
    for (const auto& b : r.view.currentDrawList().batches)
        if (b.layer == DrawLayer::Overlay) preview |= !b.rects.empty();
    QVERIFY(preview);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p0 + QPoint(60, 0));  // +480 ticks -> end 480 (+2 px offset)
    QCOMPARE(changed.count(), 1);
    const auto notes = r.notesOf(r.A);
    QCOMPARE(notes.front().start, Tick(0));
    QCOMPARE(notes.front().duration, Tick(480));
    // Escape cancels a drawing gesture; focus loss too.
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(1500, 66));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(1500, 66));
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(1700, 66));
    QFocusEvent lost(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    QApplication::sendEvent(&r.view, &lost);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(1700, 66));
    QCOMPARE(changed.count(), 1);
}

void TestLayeredRollCreate::lockedTrackRefuses() {
    Rig r(true);
    r.view.setTool(RollTool::Draw);
    const std::string before = toJson(r.doc.comp()).dump();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(530, 66));
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.track_locked"));
    QVERIFY(r.view.statusText().contains(QStringLiteral("track_locked")));
    QCOMPARE(toJson(r.doc.comp()).dump(), before);
}

void TestLayeredRollCreate::keyboardCreateAndEnter() {
    Rig r;
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QSignalSpy confirm(&r.view, &gui::LayeredRollWidget::scopeConfirmationRequested);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(960, 64));  // select the note of velocity 70
    QTest::keyClick(&r.view, Qt::Key_Right, Qt::ControlModifier);  // cursor on it
    QTest::keyClick(&r.view, Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(confirm.count(), 0);
    const auto notes = r.notesOf(r.A);
    QCOMPARE(notes.size(), std::size_t(2));
    QCOMPARE(notes.back().start, Tick(1080));
    QCOMPARE(notes.back().pitch, 64);
    QCOMPARE(notes.back().velocity, 70);  // the last selected note's velocity
    QTest::keyClick(&r.view, Qt::Key_Return);  // plain Enter still confirms the scope (MG-414)
    QCOMPARE(confirm.count(), 1);
    QCOMPARE(changed.count(), 1);
}

MG_QTEST_MAIN(test_layered_roll_create, TestLayeredRollCreate)
#include "test_layered_roll_create.moc"
