// Tools of the layered piano roll through real widget input (offscreen): folded drum rows (MG-1503), a velocity ramp shown
// before it is applied (MG-1556), the time range, swing inside it and the sound of a moved note (MG-1560), set velocity, the
// snap switch, the cancelled picker and the jumps (MG-1566), a wider edit scope for a moment (MG-1574) and the earlier
// selection (MG-1575). Sounds are recorded, not heard.
#include "mg_test_main.h"
#include <QAction>
#include <QListWidget>
#include <QSignalSpy>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <set>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "editors.h"
#include "midigenesis/pianoroll/expression.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "roll_resize_bar.h"
#include "velocity_lane.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

constexpr Qt::KeyboardModifiers kRangeKeys = Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier;

// Two tracks, A active. 8 ticks per pixel, rows of 8 pixels, pitches 72 to 58 in view.
struct Rig {
    Composition song;
    StableId A = 0, B = 0;
    std::vector<StableId> a, b;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    std::unique_ptr<gui::RollResizeBar> bar;

    explicit Rig(bool drums = false) {
        Track& ta = mtf::fxTrack(song, "A");
        A = ta.id;
        if (drums) {
            ta.channel = kPercussionChannel;
            ta.notes = {mtf::fxNote(song, 0, 120, 36), mtf::fxNote(song, 0, 120, 42), mtf::fxNote(song, 480, 120, 38), mtf::fxNote(song, 960, 120, 49)};
        } else {
            ta.notes = {mtf::fxNote(song, 0, 240, 60), mtf::fxNote(song, 480, 240, 62), mtf::fxNote(song, 960, 240, 64)};
            ta.notes[0].velocity = 40;
            ta.notes[1].velocity = 70;
            ta.notes[2].velocity = 100;
        }
        for (const Note& n : ta.notes) a.push_back(n.id);
        Track& tb = mtf::fxTrack(song, "B");
        B = tb.id;
        tb.notes = {mtf::fxNote(song, 240, 240, 67)};
        b.push_back(tb.notes[0].id);
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());
        bar = std::make_unique<gui::RollResizeBar>(&view);
    }
    ~Rig() { view.setAuditionOutput(nullptr); }
    std::string json() const { return toJson(doc.comp()).dump(); }
    const Note* note(StableId id) const {
        for (const Track& t : doc.comp().tracks)
            for (const Note& n : t.notes)
                if (n.id == id) return &n;
        return nullptr;
    }
    // The middle of a note, away from its two edges.
    QPoint on(StableId id) const {
        const Note* n = note(id);
        return QPoint(int(view.viewport().xOfTick(n->start + n->duration / 2)), int(view.viewport().yOfPitch(n->pitch)) + 4);
    }
    void moveTo(QPoint p, Qt::KeyboardModifiers mods = {}) {
        QMouseEvent ev(QEvent::MouseMove, QPointF(p), view.mapToGlobal(QPointF(p)), Qt::NoButton, Qt::LeftButton, mods);
        QApplication::sendEvent(&view, &ev);
    }
    void drag(QPoint from, QPoint to, Qt::KeyboardModifiers mods = {}) {
        QTest::mousePress(&view, Qt::LeftButton, mods, from);
        moveTo(to, mods);
        QTest::mouseRelease(&view, Qt::LeftButton, mods, to);
    }
    QAction* action(const char* name) const { return bar->findChild<QAction*>(QLatin1String(name)); }
    QToolButton* button(const char* name) const { return bar->findChild<QToolButton*>(QLatin1String(name)); }
};

std::set<StableId> chosen(const Rig& r) {
    const auto ids = r.view.gesture().selectedIds();
    return {ids.begin(), ids.end()};
}

}  // namespace

class TestLayeredRollTools : public QObject {
    Q_OBJECT
private slots:
    void foldedDrums();
    void crescendoPreview();
    void timeRangeKeys();
    void swingInRange();
    void movedNoteSounds();
    void setVelocity();
    void snapSwitch();
    void pickerCancel();
    void rangeAndJumpAreDistinct();
    void momentaryScope();
    void earlierSelection();
    void otherSongStartsUnselected();
    void undoAcrossSongs();
};

// MG-1503
void TestLayeredRollTools::foldedDrums() {
    Rig r(true);
    gui::PianoKeyboardWidget keys;
    keys.resize(80, 120);
    keys.attachRoll(&r.view);
    const std::string song = r.json();
    const Viewport before = r.view.viewport();
    const std::string picture = r.view.currentDrawList().digest();
    QAction* fold = r.action("rollFoldDrums");
    QVERIFY(fold && !fold->isChecked());
    fold->trigger();
    QVERIFY(r.view.drumFold() && fold->isChecked());
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 42, 38, 36}));
    QVERIFY(r.view.modeText().endsWith(QStringLiteral("Only used drum rows are shown.")));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Only used drum rows are shown.")));
    QCOMPARE(int(r.view.viewport().yOfPitch(36)), 3 * r.view.viewport().rowHeight);
    // The keys beside the roll step over the hidden rows.
    keys.setFocusedPitch(42);
    QTest::keyClick(&keys, Qt::Key_Down);
    QVERIFY(keys.accessibleDescription().contains(QString::fromStdString(laneDescription(38))));
    // An unused row can be added, and a note drawn on it.
    r.view.showDrumRow(46);
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 46, 42, 38, 36}));
    QCOMPARE(r.json(), song);
    r.view.setTool(RollTool::Draw);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(200, r.view.viewport().rowHeight + 4));
    r.view.setTool(RollTool::Select);
    QCOMPARE(r.doc.comp().tracks[0].notes.size(), std::size_t(5));
    QVERIFY(std::any_of(r.doc.comp().tracks[0].notes.begin(), r.doc.comp().tracks[0].notes.end(), [](const Note& n) { return n.pitch == 46; }));
    r.doc.undo();
    QCOMPARE(r.json(), song);
    // A dragged note goes to the row under the pointer.
    const QPoint from = r.on(r.a[3]);
    r.drag(from, from + QPoint(0, 2 * r.view.viewport().rowHeight));
    QCOMPARE(r.note(r.a[3])->pitch, 42);
    r.doc.undo();
    // A zoom of the time made while the rows are folded stays, the added row goes; row height and place are as before.
    r.view.zoomTime(1, 100);
    const Viewport zoomed = r.view.viewport();
    QVERIFY(!(zoomed.zoom == before.zoom));
    fold->trigger();
    QVERIFY(r.view.viewport().zoom == zoomed.zoom && r.view.viewport().scrollX == zoomed.scrollX);
    QVERIFY(r.view.viewport().rowHeight == before.rowHeight && r.view.viewport().scrollY == before.scrollY);
    r.view.setViewport(before);
    fold->trigger();
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 42, 38, 36}));
    r.view.showDrumRow(46);
    // Another instrument: all rows; back on the drums the fold is there again.
    QVERIFY(r.editor->setActiveTrack(r.B).ok());
    QVERIFY(r.view.viewport().rows.empty());
    QVERIFY(r.editor->setActiveTrack(r.A).ok());
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 46, 42, 38, 36}));
    // What a window session stores is the view with all rows, and restoring one keeps the fold.
    QVERIFY(r.view.unfoldedViewport() == before);
    r.view.restoreUnfoldedViewport(before);
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 46, 42, 38, 36}));
    // With both tracks editable, selecting all and deleting leaves the melody note that has no row.
    r.editor->setMultiTrack({r.A, r.B});
    r.editor->confirmScope();
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(chosen(r), std::set<StableId>(r.a.begin(), r.a.end()));
    QTest::keyClick(&r.view, Qt::Key_Delete);
    QVERIFY(r.doc.comp().tracks[0].notes.empty());
    QVERIFY(r.note(r.b[0]) != nullptr);
    r.doc.undo();
    QCOMPARE(r.json(), song);
    // A note moved by key onto a row that was not there yet stays selected, so the next key moves it on.
    r.view.adoptSelection({r.a[0]});
    QTest::keyClick(&r.view, Qt::Key_Up);
    QCOMPARE(r.note(r.a[0])->pitch, 37);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    QTest::keyClick(&r.view, Qt::Key_Up);
    QCOMPARE(r.note(r.a[0])->pitch, 38);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    QTest::keyClick(&r.view, Qt::Key_Up, Qt::ShiftModifier);
    QCOMPARE(r.note(r.a[0])->pitch, 50);
    for (int i = 0; i < 3; ++i) r.doc.undo();
    QCOMPARE(r.json(), song);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    // Folding lets go of a selected note that it hides, and the other views are told.
    fold->trigger();
    QTest::keyClick(&r.view, Qt::Key_A, Qt::ControlModifier);
    QVERIFY(chosen(r).count(r.b[0]) == 1);
    QSignalSpy told(&r.view, &gui::LayeredRollWidget::selectionChanged);
    fold->trigger();
    QCOMPARE(told.count(), 1);
    QVERIFY(chosen(r).count(r.b[0]) == 0 && chosen(r).size() == r.a.size());
    r.editor->setFocusMode();
    fold->trigger();
    r.view.gesture().clearSelection();
    QVERIFY(r.view.viewport() == before);
    QCOMPARE(r.view.currentDrawList().digest(), picture);
    QCOMPARE(r.json(), song);
    // Another song: the rows that were added for the last one go.
    fold->trigger();
    r.view.showDrumRow(46);
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 46, 42, 38, 36}));
    r.doc.loadSong(r.song, QStringLiteral("New"));
    QCOMPARE(r.view.viewport().rows, (std::vector<int>{49, 42, 38, 36}));
}

// MG-1556
void TestLayeredRollTools::crescendoPreview() {
    Rig r;
    gui::VelocityLaneWidget lane;
    lane.resize(320, 128);
    lane.attachRoll(&r.view);
    Composition uneven = r.song;
    uneven.tracks[0].notes[1].velocity = 45;
    r.doc.setComposition(uneven, QStringLiteral("uneven"));
    const std::string song = r.json();
    r.view.adoptSelection(r.a);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    // Without a selection the lane says so, not that the notes are straight already.
    r.view.adoptSelection({});
    QTest::keyClick(&lane, Qt::Key_E);
    QVERIFY(!lane.heldRamp() && lane.accessibleDescription().contains(QStringLiteral("Nothing is selected.")));
    r.view.adoptSelection(r.a);
    QTest::keyClick(&lane, Qt::Key_E);
    QVERIFY(lane.heldRamp().has_value());
    QCOMPARE(lane.changeLines(), QStringList{QStringLiteral("D4: 45 to 70")});
    QVERIFY(lane.accessibleDescription().contains(QStringLiteral("D4: 45 to 70")));
    QCOMPARE(r.json(), song);
    // Escape drops it, and so does another selection.
    QTest::keyClick(&lane, Qt::Key_Escape);
    QVERIFY(!lane.heldRamp() && lane.changeLines().isEmpty());
    QTest::keyClick(&lane, Qt::Key_E, Qt::ShiftModifier);
    QVERIFY(lane.heldRamp().has_value());
    r.view.adoptSelection({r.a[0]});
    QVERIFY(!lane.heldRamp());
    QCOMPARE(changed.count(), 0);
    // Enter applies exactly what was shown, as one step.
    r.view.adoptSelection(r.a);
    QTest::keyClick(&lane, Qt::Key_E);
    const NoteEdit shown = *lane.heldRamp();
    QTest::keyClick(&lane, Qt::Key_Return);
    QCOMPARE(changed.count(), 1);
    for (const NoteVelocity& v : shown.velocities) QCOMPARE(r.note(v.noteId)->velocity, v.velocity);
    QVERIFY(!lane.heldRamp());
    r.doc.undo();
    QCOMPARE(r.json(), song);
    // A drawn ramp shows its numbers before the release.
    r.view.adoptSelection(r.a);
    QTest::mousePress(&lane, Qt::LeftButton, Qt::ShiftModifier, QPoint(0, 100));
    QMouseEvent ev(QEvent::MouseMove, QPointF(140, 10), lane.mapToGlobal(QPointF(140, 10)), Qt::NoButton, Qt::LeftButton, Qt::ShiftModifier);
    QApplication::sendEvent(&lane, &ev);
    QVERIFY(!lane.changeLines().isEmpty());
    QCOMPARE(r.json(), song);
    QTest::keyClick(&lane, Qt::Key_Escape);
    QTest::mouseRelease(&lane, Qt::LeftButton, {}, QPoint(140, 10));
    QCOMPARE(r.json(), song);
}

// MG-1560
void TestLayeredRollTools::timeRangeKeys() {
    Rig r;
    const std::string song = r.json();
    r.view.setSnapSettings({true, noteDivision(16)});
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.at(0).at(0).toString(), QStringLiteral("pianoroll.no_time_range"));
    r.view.adoptSelection({r.a[0], r.a[1]});
    for (int i = 0; i < 40; ++i) QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);  // far past the last note
    QCOMPARE(r.view.gesture().timeRange().begin, Tick(0));
    QCOMPARE(r.view.gesture().timeRange().end, Tick(720 + 40 * 120));
    QCOMPARE(chosen(r), (std::set<StableId>{r.a[0], r.a[1], r.a[2]}));
    QVERIFY(r.view.accessibleDescription().contains(r.view.timeRangeText()));
    QCOMPARE(r.view.timeRangeText(), QStringLiteral("Time range: bar 1 beat 1 to bar 3 beat 4 plus 240 ticks"));
    // Its end stays in sight.
    const std::int64_t x = r.view.viewport().xOfTick(r.view.gesture().timeRange().end);
    QVERIFY(x >= 0 && x < r.view.width());
    // The menu does the same.
    r.action("rollRangeShorter")->trigger();
    QCOMPARE(r.view.gesture().timeRange().end, Tick(720 + 39 * 120));
    r.action("rollRangeLonger")->trigger();
    QCOMPARE(r.view.gesture().timeRange().end, Tick(720 + 40 * 120));
    // L loops what is shown. The keys with fewer modifiers keep their meaning.
    QSignalSpy loop(&r.view, &gui::LayeredRollWidget::loopRequested);
    QTest::keyClick(&r.view, Qt::Key_L);
    QCOMPARE(loop.count(), 1);
    QVERIFY(loop.at(0).at(0).value<TickRange>() == r.view.gesture().timeRange());
    QCOMPARE(r.json(), song);
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(r.view.gesture().timeRange().empty() && r.view.timeRangeText().isEmpty());
    r.view.adoptSelection({r.a[0]});
    QTest::keyClick(&r.view, Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier);
    QCOMPARE(r.note(r.a[0])->duration, Tick(360));
    QVERIFY(r.view.gesture().timeRange().empty());
    // Without the grid one step is a quarter note. Another song starts without a range and without a last length.
    r.view.setSnapSettings({false, noteDivision(16)});
    QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);
    QCOMPARE(r.view.gesture().timeRange().end, Tick(360 + 480));
    QCOMPARE(r.view.gesture().lastLength(), Tick(360));
    emit r.doc.projectOpened();
    QVERIFY(r.view.gesture().timeRange().empty());
    QCOMPARE(r.view.gesture().lastLength(), Tick(0));
    r.view.adoptSelection({r.a[0]});  // the selection went with the last song, too
    QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);
    QVERIFY(!r.view.gesture().timeRange().empty());
    r.doc.loadSong(r.song, QStringLiteral("New"));
    QVERIFY(r.view.gesture().timeRange().empty());
}

void TestLayeredRollTools::swingInRange() {
    Rig r;
    Composition eighths = r.song;
    eighths.tracks[0].notes.clear();
    std::vector<StableId> ids;
    for (int i = 0; i < 16; ++i) {
        eighths.tracks[0].notes.push_back(mtf::fxNote(eighths, Tick(i) * 240, 120, 64));
        ids.push_back(eighths.tracks[0].notes.back().id);
    }
    r.doc.setComposition(eighths, QStringLiteral("eighths"));
    const std::string song = r.json();
    r.view.setSnapSettings({true, noteDivision(8)});
    r.view.adoptSelection({ids[0]});
    for (int i = 0; i < 8; ++i) QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);  // the first bar
    QCOMPARE(r.view.gesture().timeRange().end, Tick(1920));
    r.view.adoptSelection(ids);  // more notes than the range holds
    auto* list = r.view.findChild<QListWidget*>(QStringLiteral("quantizeReasons"));
    QVERIFY(list && !list->isVisibleTo(&r.view));
    emit r.view.quantizeRequested(58);
    QVERIFY(list->isVisibleTo(&r.view));
    QCOMPARE(list->count(), 4);
    QCOMPARE(list->item(0)->text(), QStringLiteral("E4 in bar 1: 38 ticks later, to the nearest line of the grid with 58 % swing"));
    QCOMPARE(int(r.view.quantizePreviewChanges().size()), 4);
    QVERIFY(r.view.statusText().contains(QStringLiteral("4 notes move")));
    QCOMPARE(r.json(), song);
    // Escape drops it.
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(!list->isVisibleTo(&r.view) && !r.editor->hasQuantizePreview());
    QCOMPARE(r.json(), song);
    QVERIFY(!r.view.gesture().timeRange().empty());
    // Enter applies it as one step: only off-beats of the first bar.
    emit r.view.quantizeRequested(58);
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QTest::keyClick(&r.view, Qt::Key_Return);
    QCOMPARE(changed.count(), 1);
    for (int i = 0; i < 16; ++i) QCOMPARE(r.note(ids[std::size_t(i)])->start, Tick(i) * 240 + (i < 8 && i % 2 ? 38 : 0));
    r.doc.undo();
    QCOMPARE(r.json(), song);
}

void TestLayeredRollTools::movedNoteSounds() {
    Rig r;
    RecordingAudition heard;
    r.view.setAuditionOutput(&heard);
    const int row = r.view.viewport().rowHeight;
    const QPoint from = r.on(r.a[1]);
    r.drag(from, from - QPoint(0, 2 * row));
    QCOMPARE(r.note(r.a[1])->pitch, 64);
    QVERIFY(heard.events().empty());  // off at the start
    r.doc.undo();
    r.action("rollHearMoves")->trigger();
    QVERIFY(r.view.hearMoves());
    QTest::mousePress(&r.view, Qt::LeftButton, {}, from);
    r.moveTo(from + QPoint(10, 0));
    QVERIFY(heard.events().empty());  // the same key
    r.moveTo(from - QPoint(0, row));
    r.moveTo(from - QPoint(0, row) + QPoint(4, 0));
    r.moveTo(from - QPoint(0, 2 * row));
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, from - QPoint(0, 2 * row));
    using K = AuditionEvent::Kind;
    const auto& e = heard.events();
    QCOMPARE(e.size(), std::size_t(4));
    QVERIFY(e[0].kind == K::On && e[0].pitch == 63 && e[0].velocity == 70);
    QVERIFY(e[1].kind == K::Off && e[1].pitch == 63);
    QVERIFY(e[2].kind == K::On && e[2].pitch == 64);
    QVERIFY(e[3].kind == K::Off && e[3].pitch == 64);
    // A drag that is given up leaves nothing sounding.
    heard.clear();
    const QPoint at = r.on(r.a[0]);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, at);
    r.moveTo(at - QPoint(0, row));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QCOMPARE(heard.events().size(), std::size_t(2));
    QVERIFY(heard.events().back().kind == K::Off);
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, at);
}

// MG-1566
void TestLayeredRollTools::setVelocity() {
    Rig r;
    const std::string song = r.json();
    QVERIFY(!r.action("rollSetVelocity")->isEnabled());
    r.view.adoptSelection(r.a);
    QVERIFY(r.action("rollSetVelocity")->isEnabled());
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    for (int bad : {0, 128, -5}) r.view.setSelectionVelocity(bad);
    QCOMPARE(refused.count(), 3);
    QCOMPARE(changed.count(), 0);
    r.view.setSelectionVelocity(90);
    QCOMPARE(changed.count(), 1);
    for (StableId id : r.a) QCOMPARE(r.note(id)->velocity, 90);
    QCOMPARE(r.note(r.b[0])->velocity, 90);
    r.view.setSelectionVelocity(90);  // nothing left to change
    QCOMPARE(changed.count(), 1);
    r.doc.undo();
    QCOMPARE(r.json(), song);
}

void TestLayeredRollTools::snapSwitch() {
    Rig r;
    QToolButton* snap = r.button("rollSnap");
    QVERIFY(snap && snap->isCheckable());
    QCOMPARE(snap->isChecked(), r.view.snapSettings().enabled);
    if (!snap->isChecked()) snap->click();
    QVERIFY(r.view.snapSettings().enabled && snap->isChecked());
    const auto drawnStart = [&] {
        r.view.setTool(RollTool::Draw);
        const std::size_t count = r.doc.comp().tracks[0].notes.size();
        const std::string was = r.json();
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, QPoint(203, int(r.view.viewport().yOfPitch(70)) + 4));
        r.view.setTool(RollTool::Select);
        Tick start = -1;
        if (r.doc.comp().tracks[0].notes.size() == count + 1) start = r.doc.comp().tracks[0].notes.back().start;
        r.doc.undo();
        return r.json() == was ? start : Tick(-2);
    };
    const auto moved = [&] {
        const QPoint from = r.on(r.a[1]);
        r.drag(from, from + QPoint(11, 0));
        const Tick start = r.note(r.a[1])->start;
        r.doc.undo();
        return start;
    };
    const auto resized = [&] {
        const Note* n = r.note(r.a[2]);
        const QPoint edge(int(r.view.viewport().xOfTick(n->start + n->duration)) - 1, int(r.view.viewport().yOfPitch(n->pitch)) + 4);
        r.drag(edge, edge + QPoint(11, 0));
        const Tick length = r.note(r.a[2])->duration;
        r.doc.undo();
        return length;
    };
    QCOMPARE(drawnStart(), Tick(1560));  // pixel 203 is tick 1624
    QCOMPARE(moved(), Tick(600));
    QCOMPARE(resized(), Tick(360));
    snap->click();
    QVERIFY(!r.view.snapSettings().enabled && !snap->isChecked());
    QVERIFY(r.view.gridText().endsWith(QStringLiteral("snap off")));
    QCOMPARE(drawnStart(), Tick(1624));
    QCOMPARE(moved(), Tick(480 + 88));
    QCOMPARE(resized(), Tick(240 + 88));
    // "Move notes to the grid" is asked for, so it works with the switch off too.
    const QPoint from = r.on(r.a[1]);
    r.drag(from, from + QPoint(11, 0));
    r.view.adoptSelection({r.a[1]});
    emit r.view.quantizeRequested(0);
    QCOMPARE(int(r.view.quantizePreviewChanges().size()), 1);
    QCOMPARE(r.view.quantizePreviewChanges().front().newStart, Tick(600));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QCOMPARE(r.note(r.a[1])->start, Tick(568));
    // Changed somewhere else, the button follows.
    r.view.setSnapSettings({true, noteDivision(8)});
    QVERIFY(snap->isChecked());
}

void TestLayeredRollTools::pickerCancel() {
    Rig r;
    Composition c = r.song;
    c.tracks[0].notes.push_back(mtf::fxNote(c, 480, 240, 62));  // right on top of another one
    r.doc.setComposition(c, QStringLiteral("overlap"));
    r.view.adoptSelection({r.a[0]});
    const std::string song = r.json();
    const auto selection = chosen(r);
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.on(r.a[1]));
    QVERIFY(r.view.gesture().picking());
    QTest::keyClick(r.view.pickListWidget(), Qt::Key_Down);
    QTest::keyClick(r.view.pickListWidget(), Qt::Key_Escape);
    QVERIFY(!r.view.gesture().picking() && r.view.pickListWidget()->isHidden());
    QCOMPARE(chosen(r), selection);
    QCOMPARE(r.json(), song);
}

void TestLayeredRollTools::rangeAndJumpAreDistinct() {
    Rig r;
    r.view.setSnapSettings({true, noteDivision(16)});
    QSignalSpy seek(&r.view, &gui::LayeredRollWidget::seekRequested);
    // Alt and dragging over empty space sets the range.
    r.drag(QPoint(150, 4), QPoint(45, 60), Qt::AltModifier);
    const TickRange set = r.view.gesture().timeRange();
    QVERIFY(!set.empty());
    QCOMPARE(chosen(r), (std::set<StableId>{r.a[1], r.a[2]}));
    QTest::keyClick(&r.view, Qt::Key_Right, kRangeKeys);
    const TickRange longer = r.view.gesture().timeRange();
    QVERIFY(longer.begin == set.begin && longer.end > set.end);
    QCOMPARE(seek.count(), 0);  // no playhead moved
    // The jumps leave the range alone.
    QTest::keyClick(&r.view, Qt::Key_G);
    QCOMPARE(seek.count(), 1);
    QTest::keyClick(&r.view, Qt::Key_PageDown, Qt::ControlModifier);
    QTest::keyClick(&r.view, Qt::Key_PageUp, Qt::ControlModifier);
    QTest::mouseDClick(&r.view, Qt::LeftButton, Qt::ShiftModifier, QPoint(250, 4));
    QVERIFY(seek.count() >= 2);
    QVERIFY(r.view.gesture().timeRange() == longer);
    // Going back through the zoom steps is another command again.
    const Viewport whole = r.view.viewport();
    r.view.zoomTime(1, 100);
    r.view.zoomRows(1, 50);
    r.view.fitSelection();
    for (int i = 0; i < 3; ++i) QTest::keyClick(&r.view, Qt::Key_U);
    QVERIFY(r.view.viewport() == whole);
    QTest::keyClick(&r.view, Qt::Key_U);
    QCOMPARE(r.view.statusText(), QStringLiteral("There is no earlier zoom step."));
    QVERIFY(r.view.gesture().timeRange() == longer);
}

// MG-1574
void TestLayeredRollTools::momentaryScope() {
    Rig r;
    Composition c = r.song;
    Track& locked = mtf::fxTrack(c, "C");
    locked.locked = true;
    locked.notes = {mtf::fxNote(c, 1440, 240, 69)};
    const StableId C = locked.id, inLocked = locked.notes[0].id;
    r.doc.setComposition(c, QStringLiteral("three"));
    QVERIFY(r.editor->setActiveTrack(r.A).ok());
    const std::string song = r.json();
    const std::string before = r.view.gesture().scope().token();
    QToolButton* all = r.button("rollWiden");
    QVERIFY(all && !all->isChecked());

    // Held: until the release.
    QTest::mousePress(all, Qt::LeftButton);
    QVERIFY(r.view.wideScope());
    QVERIFY(r.view.gesture().scope().contains(r.B) && !r.view.gesture().scope().contains(C));
    r.view.adoptSelection({r.b[0], inLocked});
    QCOMPARE(chosen(r), std::set<StableId>{r.b[0]});
    QTest::qWait(450);
    QTest::mouseRelease(all, Qt::LeftButton);
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    QCOMPARE(r.view.gesture().scope().token(), before);
    QCOMPARE(r.editor->mode(), EditMode::Focus);
    QVERIFY(chosen(r).empty());  // the note of the other track left the selection
    QCOMPARE(r.json(), song);

    // Clicked: for one edit.
    all->click();
    QVERIFY(r.view.wideScope() && all->isChecked());
    r.view.adoptSelection({r.b[0]});
    QTest::keyClick(&r.view, Qt::Key_Up);
    QCOMPARE(r.note(r.b[0])->pitch, 68);
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    QCOMPARE(r.view.gesture().scope().token(), before);
    r.doc.undo();

    // A curve in the controller lane is an edit too.
    all->click();
    const EditScope wide = r.view.gesture().scope();
    QVERIFY(r.editor->submitExpression(drawEdit(r.B, controllerLane(11), {{0, 40}, {480, 90}}, wide.token()), wide).ok());
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    QCOMPARE(r.view.gesture().scope().token(), before);
    r.doc.undo();
    QCOMPARE(r.json(), song);

    // A refused edit does not use it up, and neither does a hidden track get into it.
    all->click();
    const EditScope moment = r.view.gesture().scope();
    NoteEdit locked2 = velocityEdit(*r.editor->scene(), {{r.b[0], r.B}}, {{r.b[0], 30}}, moment.token());
    locked2.targets[0] = {inLocked, C};
    locked2.velocities[0].noteId = inLocked;
    QVERIFY(!r.editor->submit(locked2, moment).ok());
    QCOMPARE(r.json(), song);
    QVERIFY(r.view.wideScope() && all->isChecked());
    all->click();
    TrackLayerModel layers = r.editor->layers();
    QVERIFY(layers.setVisible(r.B, false).ok());
    r.editor->setLayers(layers);
    all->click();
    QVERIFY(r.view.wideScope() && r.view.gesture().scope().contains(r.A));
    QVERIFY(!r.view.gesture().scope().contains(r.B) && !r.view.gesture().scope().contains(C));
    r.view.adoptSelection({r.a[0], r.b[0]});
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    all->click();
    QVERIFY(layers.setVisible(r.B, true).ok());
    r.editor->setLayers(layers);
    QCOMPARE(r.view.gesture().scope().token(), before);

    // Another song ends it.
    all->click();
    emit r.doc.projectOpened();
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    all->click();
    QVERIFY(r.view.wideScope());
    r.doc.loadSong(c, QStringLiteral("Import MIDI"));  // a new, composed or imported song
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    QCOMPARE(r.view.gesture().scope().token(), before);
    QCOMPARE(r.json(), song);

    // Escape or a second click ends it without an edit.
    all->click();
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(!r.view.wideScope());
    all->click();
    all->click();
    QVERIFY(!r.view.wideScope() && !all->isChecked());
    QCOMPARE(r.view.gesture().scope().token(), before);

    // The chosen tracks and their confirmation come back; a scope chosen meanwhile stays.
    r.editor->setMultiTrack({r.B});
    r.editor->confirmScope();
    const std::string confirmed = r.editor->confirmedToken();
    all->click();
    r.editor->confirmScope();
    QVERIFY(r.editor->confirmedToken() != confirmed);
    all->click();
    QCOMPARE(r.editor->chosenTracks(), std::vector<StableId>{r.B});
    QCOMPARE(r.editor->confirmedToken(), confirmed);
    all->click();
    r.editor->setFocusMode();
    QVERIFY(!r.view.wideScope());
    QCOMPARE(r.editor->mode(), EditMode::Focus);
    QCOMPARE(r.json(), song);
}

// MG-1575
void TestLayeredRollTools::earlierSelection() {
    Rig r;
    const std::string song = r.json();
    const bool undoable = r.doc.canUndo();
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(r.view.statusText(), QStringLiteral("There is no earlier selection."));
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.on(r.a[0]));
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::ControlModifier, r.on(r.a[1]));
    QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.on(r.a[2]));
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(chosen(r).empty());
    QSignalSpy told(&r.view, &gui::LayeredRollWidget::selectionChanged);
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[2]});
    QCOMPARE(told.count(), 1);  // other views follow
    r.action("rollEarlierSelection")->trigger();
    QCOMPARE(chosen(r), (std::set<StableId>{r.a[0], r.a[1]}));
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    QCOMPARE(r.json(), song);
    QCOMPARE(r.doc.canUndo(), undoable);
    // Ctrl+Z is not a key of the roll: it goes on to the window, whose undo takes back the last edit.
    QKeyEvent undo(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
    undo.ignore();
    const Viewport place = r.view.viewport();
    r.view.setFocus();
    QApplication::sendEvent(&r.view, &undo);
    QVERIFY(!undo.isAccepted() && r.view.viewport() == place);
    QCOMPARE(chosen(r), std::set<StableId>{r.a[0]});
    // A selection that was lost because another track was active for a while comes back too.
    r.view.adoptSelection({r.a[1], r.a[2]});
    QVERIFY(r.editor->setActiveTrack(r.B).ok());
    QVERIFY(chosen(r).empty());
    QVERIFY(r.editor->setActiveTrack(r.A).ok());
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(chosen(r), (std::set<StableId>{r.a[1], r.a[2]}));
    // Another song: nothing to go back to.
    emit r.doc.projectOpened();
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(r.view.statusText(), QStringLiteral("There is no earlier selection."));
    r.view.adoptSelection({r.a[1]});
    r.view.adoptSelection({r.a[2]});
    r.doc.loadSong(r.song, QStringLiteral("Compose"));
    r.view.showStatus(QString());
    QTest::keyClick(&r.view, Qt::Key_U, Qt::ShiftModifier);
    QCOMPARE(r.view.statusText(), QStringLiteral("There is no earlier selection."));
}

// Another song whose tracks and notes have the same numbers: nothing stays selected, here and in the other views.
void TestLayeredRollTools::otherSongStartsUnselected() {
    tl::SharedSelection shared;
    Rig r;
    r.editor->setSharedSelection(&shared);
    gui::PianoRollWidget single(&r.doc);  // the roll of one track has a chosen note of its own
    single.setTrack(r.A);
    Composition other = r.song;
    for (Track& t : other.tracks)
        for (Note& n : t.notes) n.start += 240;
    for (const bool project : {false, true}) {
        const Composition& next = project ? r.song : other;
        QTest::mouseClick(&r.view, Qt::LeftButton, {}, r.on(r.a[1]));
        QTest::keyClick(&r.view, Qt::Key_Right, Qt::ControlModifier);
        QVERIFY(!chosen(r).empty() && r.view.gesture().cursor() != 0);
        QVERIFY(!shared.notes().empty());
        auto lanes = tl::Timeline::build(r.doc.comp());
        QVERIFY(lanes.ok());
        auto bars = tl::selectBars(lanes.value(), r.doc.comp(), 0, 1);
        QVERIFY(bars.ok());
        shared.setRange(std::move(bars).take());
        QVERIFY(!chosen(r).empty());
        single.select(r.a[1]);
        QSignalSpy told(&r.view, &gui::LayeredRollWidget::selectionChanged);
        if (project) {
            r.doc.setComposition(next, QStringLiteral("fixture"));
            emit r.doc.projectOpened();
        } else {
            r.doc.loadSong(next, QStringLiteral("Import MIDI"));
        }
        QVERIFY(chosen(r).empty() && shared.notes().empty());
        QVERIFY(!shared.range());
        QCOMPARE(single.selected(), StableId(0));
        QCOMPARE(r.view.gesture().cursor(), StableId(0));
        QVERIFY(told.count() >= 1);
        const std::string loaded = r.json();
        QCOMPARE(loaded, toJson(next).dump());
        QTest::keyClick(&r.view, Qt::Key_Delete);
        QTest::keyClick(&r.view, Qt::Key_Up);
        QCOMPARE(r.json(), loaded);
    }
    // A note that another view shares, of a track that the roll does not edit at the moment.
    shared.setNotes({r.b[0]});
    QVERIFY(chosen(r).empty() && !shared.notes().empty());
    r.doc.loadSong(other, QStringLiteral("Import MIDI"));
    QVERIFY(shared.notes().empty());
    r.editor->setSharedSelection(nullptr);
}

// MG-1562: undo and redo of an edit keep the selection and the hidden tracks; undo and redo to another song do not.
void TestLayeredRollTools::undoAcrossSongs() {
    Rig r;
    Composition other = r.song;
    other.title = "Another";
    for (Track& t : other.tracks)
        for (Note& n : t.notes) n.start += 240;
    const std::set<StableId> one = {r.a[1]};
    const auto choose = [&r] {
        TrackLayerModel layers = r.editor->layers();
        const bool hid = layers.setVisible(r.B, false).ok();
        r.editor->setLayers(layers);
        r.view.adoptSelection({r.a[1]});
        return hid;
    };
    const auto shown = [&r] { return r.editor->layers().find(r.B)->visible; };
    const auto edit = [&r] {
        return r.doc.apply(QStringLiteral("louder"), [](Composition& c) {
            c.tracks[0].notes[0].velocity += 1;
            return okStatus();
        });
    };
    const auto keeps = [&] { return chosen(r) == one && !shown(); };
    const std::string first = r.json();
    QSignalSpy told(&r.doc, &gui::StudioDocument::songLoaded);
    QVERIFY(choose() && keeps());
    QVERIFY(edit() && keeps());
    r.doc.undo();
    QCOMPARE(r.json(), first);
    QVERIFY(keeps());
    r.doc.redo();
    QVERIFY(keeps());
    r.doc.undo();
    QCOMPARE(told.count(), 0);

    r.doc.loadSong(other, QStringLiteral("Import MIDI"));
    QVERIFY(chosen(r).empty() && shown());
    QVERIFY(choose() && keeps());
    QVERIFY(edit());
    r.doc.undo();
    QVERIFY(keeps());
    QCOMPARE(told.count(), 1);
    r.doc.undo();  // back to the first song
    QCOMPARE(r.json(), first);
    QVERIFY(chosen(r).empty() && shown());
    QCOMPARE(told.count(), 2);
    QVERIFY(choose() && keeps());
    r.doc.redo();  // and to the other one again
    QCOMPARE(r.json(), toJson(other).dump());
    QVERIFY(chosen(r).empty() && shown());
    QCOMPARE(told.count(), 3);
    QVERIFY(choose() && keeps());
    r.doc.redo();  // an edit of this song
    QVERIFY(keeps());
    QCOMPARE(told.count(), 3);
}

MG_QTEST_MAIN(test_layered_roll_tools, TestLayeredRollTools)
#include "test_layered_roll_tools.moc"
