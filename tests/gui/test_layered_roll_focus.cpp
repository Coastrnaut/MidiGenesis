// MG-413 focus mode through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// A drag with 50 pointer moves changes the document once (one undo step, exact undo); Escape and focus loss cancel
// with no change; a click or drag on a context note changes nothing and explains how to edit it; Delete removes the
// selection in one step; inactive tracks never change; a lock applied during a drag refuses the edit (stale scope).
// MG-3061: edit a note, switch the active track with Alt+Down, Undo: the edit is undone and the active track stays
// (Redo re-applies it, still on the new track); two planted observations must be refused by the oracle.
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
    mtf::MultiTrack f = mtf::multiTrack();
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        doc.setComposition(f.song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        auto layers = editor->layers();
        layers.setVisible(f.d, false);
        layers.setActive(f.b);
        editor->setLayers(layers);
        view.setViewport(mtf::multiTrackView());
    }
    QPoint at(std::int64_t x, int pitch) const { return QPoint(int(x), int(view.viewport().yOfPitch(pitch) + 3)); }
    std::string json() const { return toJson(doc.comp()).dump(); }
};

bool sameTrack(const Composition& a, const Composition& b, std::size_t i) { return a.tracks[i] == b.tracks[i]; }

// MG-3061: what one run of "edit, switch, Undo, Redo" showed.
struct UndoTrackObservation {
    std::string beforeEdit, afterEdit, afterUndo, afterRedo;  // song JSON
    StableId switchedTo = 0, activeAfterUndo = 0, drawTrackAfterUndo = 0, activeAfterRedo = 0;
    bool scopeHoldsSwitchedTo = false;
    int activeSignalsDuringUndo = 0;
};

// The oracle: the edit is undone exactly, the switched-to track stays active everywhere, Undo reports no track change,
// and Redo brings the edit back on the same track.
bool undoKeptTrack(const UndoTrackObservation& o) {
    return o.afterEdit != o.beforeEdit && o.afterUndo == o.beforeEdit && o.activeAfterUndo == o.switchedTo &&
           o.drawTrackAfterUndo == o.switchedTo && o.scopeHoldsSwitchedTo && o.activeSignalsDuringUndo == 0 &&
           o.afterRedo == o.afterEdit && o.activeAfterRedo == o.switchedTo;
}

}  // namespace

class TestLayeredRollFocus : public QObject {
    Q_OBJECT
private slots:
    void dragIsOneEditWithExactUndo();
    void escapeAndFocusLossCancel();
    void contextNoteRefused();
    void deleteSelection();
    void staleScopeRefused();
    void modeTextNamesActiveTrack();
    void undoAfterTrackSwitchKeepsTrack();
};

void TestLayeredRollFocus::dragIsOneEditWithExactUndo() {
    Rig r;
    const std::string before = r.json();
    const Composition orig = r.doc.comp();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(80, 60));
    for (int i = 1; i <= 50; ++i) QTest::mouseMove(&r.view, r.at(80 + i * 8 / 50, 60) - QPoint(0, i * 16 / 50));
    QCOMPARE(changed.count(), 0);  // nothing written while moving
    QVERIFY(r.view.gesture().dragging());
    QVERIFY(!r.view.currentDrawList().batches.empty());
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(88, 60) - QPoint(0, 16));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.view.statusText(), QStringLiteral("Move 1 note in 1 track"));
    const Composition& now = r.doc.comp();
    QCOMPARE(now.tracks[1].notes.size(), orig.tracks[1].notes.size());
    for (std::size_t t : {0u, 2u, 3u}) QVERIFY(sameTrack(now, orig, t));  // inactive tracks untouched
    QVERIFY(r.json() != before);
    r.doc.undo();
    QCOMPARE(r.json(), before);  // exact undo
}

void TestLayeredRollFocus::escapeAndFocusLossCancel() {
    Rig r;
    const std::string before = r.json();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(80, 60));
    QTest::mouseMove(&r.view, r.at(120, 60));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(!r.view.gesture().pressed());
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(120, 60));
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(80, 60));
    QTest::mouseMove(&r.view, r.at(120, 60));
    QFocusEvent out(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
    QCoreApplication::sendEvent(&r.view, &out);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(120, 60));
    QCOMPARE(changed.count(), 0);
    QCOMPARE(r.json(), before);
}

void TestLayeredRollFocus::contextNoteRefused() {
    Rig r;
    const std::string before = r.json();
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    // A's context note at x 0..29 (B starts at x 30) on pitch 60: click and drag.
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(20, 60));
    QTest::mouseMove(&r.view, r.at(60, 60));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(60, 60));
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.at(0).at(0).toString(), QStringLiteral("pianoroll.ghost_not_editable"));
    QVERIFY(r.view.statusText().contains(QStringLiteral("track %1").arg(r.f.a)));
    QVERIFY(r.view.gesture().selection().empty());
    QCOMPARE(r.json(), before);
}

void TestLayeredRollFocus::deleteSelection() {
    Rig r;
    const Composition orig = r.doc.comp();
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.at(80, 60));                       // B note n7
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ControlModifier, r.at(10, 64));       // B note n8 (additive)
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ControlModifier, r.at(20, 60));       // context A: refused, not added
    QCOMPARE(r.view.gesture().selection().size(), std::size_t(2));
    QTest::keyClick(&r.view, Qt::Key_Delete);
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.doc.comp().tracks[1].notes.size(), orig.tracks[1].notes.size() - 2);
    for (std::size_t t : {0u, 2u, 3u}) QVERIFY(sameTrack(r.doc.comp(), orig, t));
    QVERIFY(r.view.gesture().selection().empty());  // deleted notes leave the selection
    r.doc.undo();
    QCOMPARE(toJson(r.doc.comp()).dump(), toJson(orig).dump());
}

void TestLayeredRollFocus::staleScopeRefused() {
    Rig r;
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(80, 60));
    QTest::mouseMove(&r.view, r.at(120, 60));
    // The active track gets locked while the drag is in progress (another view or command): the edit is refused.
    Composition locked = r.doc.comp();
    locked.tracks[1].locked = true;
    {
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        // Lock through a direct document change but keep the press alive: the editor refresh cancels the gesture,
        // so drive the sink directly with the edit the gesture would have produced.
        NoteEdit e;
        e.kind = EditKind::Move;
        e.deltaTick = 320;
        e.targets = {{r.f.song.tracks[1].notes[0].id, r.f.b}};
        e.scopeToken = r.editor->currentScope().token();
        r.doc.setComposition(locked, QStringLiteral("lock"));
        const std::string before = r.json();
        const Status st = r.editor->submit(e, r.editor->currentScope());
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("pianoroll.scope_changed"));
        QCOMPARE(r.json(), before);
    }
    QVERIFY(!r.view.gesture().pressed());  // the document change cancelled the drag; nothing applied
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(120, 60));
    QVERIFY(r.doc.comp().tracks[1].locked);
}

void TestLayeredRollFocus::modeTextNamesActiveTrack() {
    Rig r;
    QVERIFY(r.view.modeText().contains(QStringLiteral("Focus")));
    QVERIFY(r.view.modeText().contains(QString::number(r.f.b)));
    QVERIFY(r.view.accessibleDescription().contains(r.view.modeText()));
    QCOMPARE(r.view.focusPolicy(), Qt::StrongFocus);
    auto layers = r.editor->layers();
    layers.setActive(0);
    r.editor->setLayers(layers);
    QVERIFY(r.view.modeText().contains(QStringLiteral("no_active")));
}

void TestLayeredRollFocus::undoAfterTrackSwitchKeepsTrack() {
    Rig r;
    UndoTrackObservation o;
    o.beforeEdit = r.json();
    QTest::mousePress(&r.view, Qt::LeftButton, {}, r.at(80, 60));  // a B note (MG-413 drag above)
    QTest::mouseMove(&r.view, r.at(88, 60) - QPoint(0, 16));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.at(88, 60) - QPoint(0, 16));
    o.afterEdit = r.json();
    QVERIFY(o.afterEdit != o.beforeEdit);
    QTest::keyClick(&r.view, Qt::Key_Down, Qt::AltModifier);  // B -> C (D is hidden)
    o.switchedTo = r.editor->layers().active();
    QCOMPARE(o.switchedTo, r.f.c);
    QCOMPARE(r.json(), o.afterEdit);  // a track switch is no edit
    QSignalSpy shown(r.editor.get(), &gui::LayeredRollEditor::activeTrackShown);
    r.doc.undo();
    o.afterUndo = r.json();
    o.activeSignalsDuringUndo = int(shown.count());
    o.activeAfterUndo = r.editor->layers().active();
    o.drawTrackAfterUndo = r.view.gesture().activeTrack();
    o.scopeHoldsSwitchedTo = r.view.gesture().scope().contains(o.switchedTo);
    r.doc.redo();
    o.afterRedo = r.json();
    o.activeAfterRedo = r.editor->layers().active();
    QVERIFY(undoKeptTrack(o));
    QCOMPARE(r.view.layerOrder().active, r.f.c);

    // Planted: Undo moved the active track back to B; Undo left the edit in place.
    UndoTrackObservation back = o;
    back.activeAfterUndo = r.f.b;
    back.drawTrackAfterUndo = r.f.b;
    back.activeSignalsDuringUndo = 1;
    QVERIFY(!undoKeptTrack(back));
    UndoTrackObservation kept = o;
    kept.afterUndo = o.afterEdit;
    QVERIFY(!undoKeptTrack(kept));
}

MG_QTEST_MAIN(test_layered_roll_focus, TestLayeredRollFocus)
#include "test_layered_roll_focus.moc"
