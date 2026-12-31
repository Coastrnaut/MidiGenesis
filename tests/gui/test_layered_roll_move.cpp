// MG-421 move and resize through real widget input (offscreen): LayeredRollWidget + LayeredRollEditor + StudioDocument.
// Shift during a drag constrains the move to the dominant axis; the start handle changes the start with the end fixed;
// every completed drag is one document change and one undo step; Escape, focus loss and a tool change during a drag leave the
// document (revision token, undo state) unchanged and restore the selection from before the press; hovering a handle
// shows a horizontal resize cursor and a hint; Alt+Shift / Alt+Ctrl arrows resize the end / start edge; a locked note
// is refused.
// MG-3531 (W7-36): a refused move of a locked note adds no undo step, and one Undo afterwards restores the song before
// the last real edit, in a classic song and in a song workspace. MG_3531_PLANT=phantom records an extra undo step after
// the refusal (the planted fault); the slot must then fail.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "roll_resize_bar.h"

#include <QTemporaryDir>
#include <QToolButton>

#include <set>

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
    explicit Rig(bool lockN1 = false, bool snap = false, const QString& workspace = {}) {
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        song.tracks[0].notes = {mtf::fxNote(song, 960, 480, 64), mtf::fxNote(song, 1600, 320, 62)};
        song.tracks[0].notes[1].locked = lockN1;
        song.tracks[1].notes = {mtf::fxNote(song, 0, 480, 66)};
        n0 = song.tracks[0].notes[0].id;
        n1 = song.tracks[0].notes[1].id;
        if (!workspace.isEmpty() && !doc.attachWorkspace(workspace, QStringLiteral("Roll undo")).ok()) qFatal("workspace attach failed");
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

// Undo steps of the document; every step is redone, so the song is unchanged afterwards.
int undoSteps(gui::StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) {
        const QString at = doc.displayToken();
        const std::string before = toJson(doc.comp()).dump();
        doc.undo();
        if (doc.displayToken() == at && toJson(doc.comp()).dump() == before) break;  // MG-4688: refused, it would change locked notes
        ++n;
    }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}

std::set<StableId> noteIds(const Composition& c) {
    std::set<StableId> ids;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) ids.insert(n.id);
    return ids;
}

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
    void lockedRefusalAddsNoUndoStep();
    void clickResizeMatchesSnappedDrag();
    void activeTrackChangeRefusesDrag();
    void invalidEditsLeaveSongAndHistory();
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
    const std::set<StableId> ids = noteIds(r.doc.comp());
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
        QVERIFY(noteIds(r.doc.comp()) == ids);  // MG-2495 AC-2: the same notes, not equal copies
    }
    QVERIFY(selection.count() >= 6);  // press changed it, cancel changed it back (three times)
    Rig untouched;
    QCOMPARE(undoSteps(r.doc), undoSteps(untouched.doc));  // MG-2495 AC-2: no cancelled drag left an undo step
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

// MG-3531 (W7-36): real edit, refused locked move, Undo.
void TestLayeredRollMove::lockedRefusalAddsNoUndoStep() {
    const bool plant = qgetenv("MG_3531_PLANT") == "phantom";
    for (const bool workspace : {false, true}) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Rig r(true, false, workspace ? dir.path() : QString());
        QCOMPARE(r.doc.attached(), workspace);
        const std::string beforeEdit = toJson(r.doc.comp()).dump();
        // One real edit: move the unlocked note later by 640 ticks.
        const QPoint p = r.body(r.n0);
        QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
        r.moveTo(p + QPoint(80, 0), Qt::LeftButton, {});
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, p + QPoint(80, 0));
        QCOMPARE(r.note(r.n0)->start, Tick(1600));
        const std::string afterEdit = toJson(r.doc.comp()).dump();
        const int steps = undoSteps(r.doc);
        QVERIFY(steps >= 1);
        // The refused move of the locked note.
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        const QPoint q = r.body(r.n1);
        QTest::mousePress(&r.view, Qt::LeftButton, {}, q);
        r.moveTo(q + QPoint(40, 0), Qt::LeftButton, {});
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, q + QPoint(40, 0));
        QCOMPARE(refused.count(), 1);
        QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.note_locked"));
        if (plant)  // the planted fault: the refusal records an undo step of its own
            QVERIFY(r.doc.apply("phantom", [&](Composition& c) {
                for (auto& t : c.tracks)
                    for (auto& n : t.notes)
                        if (n.id == r.n0) n.velocity = n.velocity > 1 ? n.velocity - 1 : 2;
                return okStatus();
            }));
        QCOMPARE(toJson(r.doc.comp()).dump(), afterEdit);
        QCOMPARE(undoSteps(r.doc), steps);
        // One Undo brings back the song before the real edit, not an empty step.
        QVERIFY(r.doc.canUndo());
        r.doc.undo();
        QCOMPARE(toJson(r.doc.comp()).dump(), beforeEdit);
    }
}

// MG-2495 AC-1: click a note, then one button: the same song and the same history as a snapped drag of that edge.
void TestLayeredRollMove::clickResizeMatchesSnappedDrag() {
    struct Case {
        const char* button;
        bool endEdge;
        int dx;  // 15 px = 120 ticks = one sixteenth
        Tick start, duration;
    };
    const Case cases[] = {{"rollStartEarlier", false, -15, 840, 600},
                          {"rollStartLater", false, 15, 1080, 360},
                          {"rollEndEarlier", true, -15, 960, 360},
                          {"rollEndLater", true, 15, 960, 600}};
    Rig untouched(false, true);
    const int steps = undoSteps(untouched.doc);
    for (const Case& c : cases) {
        Rig clicked(false, true), dragged(false, true);
        gui::RollResizeBar bar(&clicked.view);
        auto* button = bar.findChild<QToolButton*>(QLatin1String(c.button));
        QVERIFY2(button, c.button);
        QVERIFY(!button->isEnabled());  // nothing selected
        QTest::mouseClick(&clicked.view, Qt::LeftButton, {}, clicked.body(clicked.n0));
        QVERIFY(button->isEnabled());
        const std::set<StableId> ids = noteIds(clicked.doc.comp());
        QTest::mouseClick(button, Qt::LeftButton);
        QPoint edge = dragged.startEdge(dragged.n0);
        if (c.endEdge) edge.setX(int(dragged.view.viewport().xOfTick(1440)) - 2);
        QTest::mousePress(&dragged.view, Qt::LeftButton, {}, edge);
        dragged.moveTo(edge + QPoint(c.dx, 0), Qt::LeftButton, {});
        QTest::mouseRelease(&dragged.view, Qt::LeftButton, {}, edge + QPoint(c.dx, 0));
        QCOMPARE(clicked.note(clicked.n0)->start, c.start);
        QCOMPARE(clicked.note(clicked.n0)->duration, c.duration);
        QCOMPARE(toJson(clicked.doc.comp()).dump(), toJson(dragged.doc.comp()).dump());
        QVERIFY(noteIds(clicked.doc.comp()) == ids);
        Rig typed(false, true);  // the same step from the keyboard
        QTest::mouseClick(&typed.view, Qt::LeftButton, {}, typed.body(typed.n0));
        QTest::keyClick(&typed.view, c.dx < 0 ? Qt::Key_Left : Qt::Key_Right, Qt::AltModifier | (c.endEdge ? Qt::ShiftModifier : Qt::ControlModifier));
        QCOMPARE(toJson(typed.doc.comp()).dump(), toJson(clicked.doc.comp()).dump());
        QVERIFY(button->isEnabled());  // the note stays selected, so the next click goes on
        QCOMPARE(undoSteps(clicked.doc), steps + 1);
        QCOMPARE(undoSteps(dragged.doc), steps + 1);
        clicked.doc.undo();
        QCOMPARE(toJson(clicked.doc.comp()).dump(), toJson(untouched.doc.comp()).dump());
    }
    // Two selected notes change by the same amount, in one step.
    {
        Rig r(false, true);
        gui::RollResizeBar bar(&r.view);
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n0));
        QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ControlModifier, r.body(r.n1));
        QCOMPARE(r.view.gesture().selectedIds().size(), std::size_t(2));
        QTest::mouseClick(bar.findChild<QToolButton*>(QStringLiteral("rollEndLater")), Qt::LeftButton);
        QCOMPARE(r.note(r.n0)->duration, Tick(600));
        QCOMPARE(r.note(r.n1)->duration, Tick(440));
        QCOMPARE(undoSteps(r.doc), steps + 1);
    }
    // Snapping off: one click is one beat.
    {
        Rig r(false, false);
        gui::RollResizeBar bar(&r.view);
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n0));
        QTest::mouseClick(bar.findChild<QToolButton*>(QStringLiteral("rollEndLater")), Qt::LeftButton);
        QCOMPARE(r.note(r.n0)->start, Tick(960));
        QCOMPARE(r.note(r.n0)->duration, Tick(960));
        QCOMPARE(undoSteps(r.doc), steps + 1);
    }
    // A locked note cannot be selected, so the buttons stay off.
    {
        Rig r(true, true);
        gui::RollResizeBar bar(&r.view);
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n1));
        QVERIFY(r.view.gesture().selectedIds().empty());
        QVERIFY(!r.view.statusText().isEmpty());
        QVERIFY(!bar.findChild<QToolButton*>(QStringLiteral("rollEndLater"))->isEnabled());
    }
    // A note locked after it was selected: refused with a reason, nothing changed.
    {
        Rig r(false, true), twin(false, true);
        gui::RollResizeBar bar(&r.view);
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n1));
        Composition lockedSong = r.doc.comp();
        lockedSong.tracks[0].notes[1].locked = true;
        r.doc.setComposition(lockedSong, QStringLiteral("locked"));
        twin.doc.setComposition(lockedSong, QStringLiteral("locked"));
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
        const std::string before = toJson(r.doc.comp()).dump();
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        QTest::mouseClick(bar.findChild<QToolButton*>(QStringLiteral("rollEndLater")), Qt::LeftButton);
        QCOMPARE(refused.count(), 1);
        QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.note_locked"));
        QVERIFY(!r.view.statusText().isEmpty());
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(undoSteps(r.doc), undoSteps(twin.doc));
    }
    // Shorter than the shortest length (n1 ends at 1920; grid lines 1800 and 1680, then 1560 is before its start 1600).
    {
        Rig r(false, true);
        gui::RollResizeBar bar(&r.view);
        auto* earlier = bar.findChild<QToolButton*>(QStringLiteral("rollEndEarlier"));
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n1));
        QTest::mouseClick(earlier, Qt::LeftButton);
        QTest::mouseClick(earlier, Qt::LeftButton);
        QCOMPARE(r.note(r.n1)->duration, Tick(80));
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        QTest::mouseClick(earlier, Qt::LeftButton);
        QCOMPARE(refused.count(), 1);
        QCOMPARE(refused.front().front().toString(), QStringLiteral("pianoroll.edit_nonpositive_length"));
        QCOMPARE(r.note(r.n1)->duration, Tick(80));
        QCOMPARE(undoSteps(r.doc), steps + 2);
    }
    // A note at the start of the song cannot start earlier: no change, no step. Without a song the buttons go off.
    {
        Rig r(false, true);
        gui::RollResizeBar bar(&r.view);
        auto* earlier = bar.findChild<QToolButton*>(QStringLiteral("rollStartEarlier"));
        const Track& other = r.doc.comp().tracks[1];
        const StableId first = other.notes[0].id;
        QVERIFY(r.editor->setActiveTrack(other.id).ok());
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(first));
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{first});
        QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
        QTest::mouseClick(earlier, Qt::LeftButton);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(r.note(first)->start, Tick(0));
        r.doc.setComposition(Composition{}, QStringLiteral("empty"));
        QVERIFY(!earlier->isEnabled());
    }
}

// MG-2161: the active track changes while a note is dragged (track list, Alt+Down, removal of the track).
void TestLayeredRollMove::activeTrackChangeRefusesDrag() {
    enum class Way { TrackList, Key, Removed };
    for (const Way way : {Way::TrackList, Way::Key, Way::Removed}) {
        Rig r;
        const StableId B = r.doc.comp().tracks[1].id;
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n1));  // the selection from before the press
        QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
        const std::string before = toJson(r.doc.comp()).dump();
        const int steps = undoSteps(r.doc);
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        const QPoint p = r.body(r.n0);
        QTest::mousePress(&r.view, Qt::LeftButton, {}, p);
        r.moveTo(p + QPoint(40, 8), Qt::LeftButton, {});
        QVERIFY(r.view.gesture().dragging());
        QString from = QStringLiteral("track 1 A"), to = QStringLiteral("track 2 B");
        if (way == Way::TrackList) QVERIFY(r.editor->setActiveTrack(B).ok());
        if (way == Way::Key) QTest::keyClick(&r.view, Qt::Key_Down, Qt::AltModifier);
        if (way == Way::Removed) {
            Composition rest = r.doc.comp();
            rest.tracks.erase(rest.tracks.begin());
            r.doc.setComposition(rest, QStringLiteral("without A"));
            from = QStringLiteral("a track that was removed");
            to = QStringLiteral("track 1 B");
        }
        QCOMPARE(r.view.layerOrder().active, B);
        QCOMPARE(refused.count(), 1);
        QCOMPARE(refused.front().at(0).toString(), QStringLiteral("pianoroll.active_track_changed"));
        const QString message = refused.front().at(1).toString();
        QVERIFY2(message.contains(QStringLiteral("from %1 to %2").arg(from, to)), qPrintable(message));
        QVERIFY(!r.view.gesture().pressed());
        // The button is still held: no pointer hint replaces the message, and the release changes nothing.
        const StableId other = r.doc.comp().tracks.back().notes[0].id;
        r.moveTo(r.startEdge(other), Qt::LeftButton, {});
        QVERIFY2(r.view.statusText().startsWith(message), qPrintable(r.view.statusText()));
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, r.startEdge(other));
        QCOMPARE(refused.count(), 1);
        if (way == Way::TrackList) {  // the same selection as after a track change without a drag
            Rig plain;
            QTest::mouseClick(&plain.view, Qt::LeftButton, {}, plain.body(plain.n1));
            QVERIFY(plain.editor->setActiveTrack(plain.doc.comp().tracks[1].id).ok());
            QCOMPARE(r.view.gesture().selectedIds(), plain.view.gesture().selectedIds());
        }
        if (way == Way::Removed) continue;  // the song was replaced by the test itself
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(undoSteps(r.doc), steps);
        // Without a held button a track change is no refusal.
        QVERIFY(r.editor->setActiveTrack(r.A).ok());
        QCOMPARE(refused.count(), 1);
    }
    // A press without a drag, a lasso and a note being drawn are given up in the same way.
    enum class Held { Press, Lasso, NewNote };
    for (const Held held : {Held::Press, Held::Lasso, Held::NewNote}) {
        Rig r, plain;
        for (Rig* one : {&r, &plain}) {
            QTest::mouseClick(&one->view, Qt::LeftButton, {}, one->body(one->n1));
            if (held == Held::NewNote) one->view.setTool(RollTool::Draw);
        }
        const std::string before = toJson(r.doc.comp()).dump();
        const int steps = undoSteps(r.doc);
        QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
        const QPoint empty = r.body(r.n1) + QPoint(60, 8);  // one row below and after the last note
        QTest::mousePress(&r.view, Qt::LeftButton, {}, held == Held::Press ? r.body(r.n0) : empty);
        if (held != Held::Press) r.moveTo(empty + QPoint(20, held == Held::Lasso ? 10 : 0), Qt::LeftButton, {});
        QVERIFY(r.view.gesture().pressed());
        QVERIFY(r.editor->setActiveTrack(r.doc.comp().tracks[1].id).ok());
        QCOMPARE(refused.count(), 1);
        QVERIFY(!r.view.gesture().pressed());
        QTest::mouseRelease(&r.view, Qt::LeftButton, {}, empty + QPoint(20, 10));
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(undoSteps(r.doc), steps);
        // The selection is the one a track change leaves when no button was pressed at all.
        QVERIFY(plain.editor->setActiveTrack(plain.doc.comp().tracks[1].id).ok());
        QCOMPARE(r.view.gesture().selectedIds(), plain.view.gesture().selectedIds());
    }
    // A lasso that is given up with Escape brings the selection back as well.
    Rig r;
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.body(r.n1));
    const QPoint empty = r.body(r.n1) + QPoint(60, 8);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, empty);
    QVERIFY(r.view.gesture().marqueeActive() && r.view.gesture().selectedIds().empty());
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QCOMPARE(r.view.gesture().selectedIds(), std::vector<StableId>{r.n1});
}

// MG-2662 FR-001: the three invalid edits of the fixed set through the roll's own way into a song project. Each is refused, and
// the open song, its stored version and the undo steps stay as they were.
void TestLayeredRollMove::invalidEditsLeaveSongAndHistory() {
    enum class Bad { Range, Missing, LockedTrack };
    for (const Bad bad : {Bad::Range, Bad::Missing, Bad::LockedTrack}) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Rig r(false, false, dir.path());
        QVERIFY(r.doc.attached());
        if (bad == Bad::LockedTrack) {
            Composition locked = r.doc.comp();
            locked.tracks[0].locked = true;
            r.doc.setComposition(locked, QStringLiteral("locked"));
        }
        const std::string before = toJson(r.doc.comp()).dump();
        const int steps = undoSteps(r.doc);  // undoes and redoes, which stores versions: the version is read after it
        const QString version = r.doc.revisionToken();
        NoteEdit edit;
        edit.kind = bad == Bad::Missing ? EditKind::Delete : EditKind::Move;
        edit.targets = {{bad == Bad::Missing ? StableId(99999) : r.n0, r.A}};
        if (edit.kind == EditKind::Move) edit.deltaPitch = bad == Bad::Range ? 127 : 1;
        const EditScope scope = r.editor->currentScope();
        edit.scopeToken = scope.token();
        const Status st = r.editor->submit(edit, scope);
        QVERIFY(!st.ok());
        if (bad == Bad::Range) QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("pianoroll.edit_out_of_range"));
        if (bad == Bad::Missing) QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("pianoroll.note_missing"));
        if (bad == Bad::LockedTrack) QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("pianoroll.track_locked"));  // MG-5334
        QCOMPARE(toJson(r.doc.comp()).dump(), before);
        QCOMPARE(r.doc.revisionToken(), version);
        QCOMPARE(undoSteps(r.doc), steps);
        // The same way takes a valid edit, so the refusals above are about the edits.
        if (bad == Bad::LockedTrack) continue;
        edit.kind = EditKind::Move;
        edit.targets = {{r.n0, r.A}};
        edit.deltaPitch = 1;
        const Status good = r.editor->submit(edit, scope);
        QVERIFY2(good.ok(), good.ok() ? "" : good.error().message.c_str());
        QCOMPARE(r.note(r.n0)->pitch, 65);
        QVERIFY(r.doc.revisionToken() != version);
    }
}

MG_QTEST_MAIN(test_layered_roll_move, TestLayeredRollMove)
#include "test_layered_roll_move.moc"
