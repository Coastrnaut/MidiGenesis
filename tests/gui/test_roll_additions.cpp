// MG-2966: the nine additions to the multi-track roll, in the roll of the real studio window (offscreen, offline):
// non-colour cues, lasso, keyboard cursor, overlap picker, gesture undo steps, zoom and fit, guides, GM drum lanes and
// the keyboard strip. One slot per behaviour, so a failure names it. Only gestureUndo changes the song.
#include "mg_test_main.h"
#include <QListWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <set>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/drums.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
using Ids = std::set<StableId>;

struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    LayeredRollWidget* roll = nullptr;
    PianoKeyboardWidget* strip = nullptr;
    StableId lead = 0, pad = 0, drums = 0;
    StableId n[4] = {}, twin = 0, padNote = 0, last = 0;
    std::string before;

    Rig() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        Composition c;
        c.title = "Roll";
        const auto note = [&c](Tick at, Tick len, int pitch) {
            Note x;
            x.id = c.allocateId();
            x.start = at;
            x.duration = len;
            x.pitch = pitch;
            x.velocity = 90;
            return x;
        };
        const auto track = [&c](const char* name, TrackRole role, int channel) {
            Track t;
            t.id = c.allocateId();
            t.name = name;
            t.role = role;
            t.channel = channel;
            c.tracks.push_back(t);
            return t.id;
        };
        lead = track("Lead", TrackRole::Lead, 0);
        pad = track("Pad", TrackRole::Pad, 1);
        drums = track("Kit", TrackRole::Drums, 9);
        // Four lead notes a beat apart, a stacked pair in bar 3 and one late note in bar 64.
        auto& l = c.tracks[0].notes;
        for (int i = 0; i < 4; ++i) l.push_back(note(i * 480, 240, 60 + 2 * i));
        l.push_back(note(2 * 1920, 480, 60));
        l.push_back(note(2 * 1920, 480, 60));
        l.push_back(note(63 * 1920, 480, 72));
        c.tracks[1].notes = {note(480, 240, 61), note(960, 960, 67)};
        c.tracks[2].notes = {note(0, 120, 36), note(480, 120, 38)};
        for (int i = 0; i < 4; ++i) n[i] = l[std::size_t(i)].id;
        twin = l[4].id;
        last = l[6].id;
        padNote = c.tracks[1].notes[0].id;
        ChordEvent dm;
        dm.start = 0;
        dm.duration = 1920;
        dm.root = 2;
        dm.pitchClasses = {2, 5, 9, 0};
        dm.symbol = "Dm7";
        c.chords = {dm};
        w->document()->loadSong(c, QStringLiteral("fixture"));
        roll = w->studioShell()->layeredRoll();
        strip = w->studioShell()->rollKeyboard();
        before = song();
    }
    bool ready() {
        if (!roll || !strip || !w->studioShell()->setLevel(shell::Level::Professional) ||
            !w->studioShell()->switchTo(shell::Workspace::Edit))
            return false;
        emit w->trackPanel()->trackActivated(lead);
        view();
        roll->setFocus();
        return roll->isVisible() && strip->isVisible() && roll->width() > 400 && roll->height() > 200;
    }
    // 8 ticks a pixel, 10 px rows, pitch 74 in the top row, the song's start at the left.
    void view() {
        roll::Viewport v = roll->viewport();
        v.zoom = roll::Zoom{1, 8};
        v.rowHeight = 10;
        v.scrollX = 0;
        v.scrollY = 0;
        v.scrollY = v.yOfPitch(74);
        roll->setViewport(v);
    }
    std::string song() const { return toJson(w->document()->comp()).dump(); }
    QPoint at(Tick t, int pitch) const { return QPoint(int(roll->viewport().xOfTick(t)), int(roll->viewport().yOfPitch(pitch)) + 5); }
    Ids selected() const {
        const auto v = roll->gesture().selectedIds();
        return {v.begin(), v.end()};
    }
    void move(QPoint to) {
        QMouseEvent m(QEvent::MouseMove, QPointF(to), roll->mapToGlobal(QPointF(to)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(roll, &m);
    }
    void drag(QPoint from, QPoint to) {
        QTest::mousePress(roll, Qt::LeftButton, {}, from);
        move(to);
        QTest::mouseRelease(roll, Qt::LeftButton, {}, to);
    }
    int undoDepth() const {
        auto* doc = w->document();
        int k = 0;
        while (doc->canUndo()) { doc->undo(); ++k; }
        for (int i = 0; i < k; ++i) doc->redo();
        return k;
    }
    // Everything the style of the note's own rectangle says besides its colour.
    std::string look(StableId id) const {
        const roll::DrawList dl = roll->currentDrawList();
        std::string s;
        for (const auto& b : dl.batches)
            if (b.kind == roll::CmdKind::Rects)
                for (const auto& r : b.rects)
                    if (r.noteId == id) {
                        const auto& st = dl.styles[b.style];
                        s += std::to_string(int(b.layer)) + ":" + std::to_string(int(st.pattern)) + "/" + std::to_string(int(st.outline)) + "/" +
                             std::to_string(st.outlineWidth) + " ";
                    }
        return s;
    }
    bool inView(StableId id) const {
        for (const auto& t : w->document()->comp().tracks)
            for (const auto& x : t.notes)
                if (x.id == id) {
                    const auto& v = roll->viewport();
                    return v.xOfTick(x.start) >= 0 && v.xOfTick(x.end()) <= roll->width() && v.yOfPitch(x.pitch) >= 0 &&
                           v.yOfPitch(x.pitch) + v.rowHeight <= roll->height();
                }
        return false;
    }
};

bool patterned(const roll::DrawList& dl, roll::FillPattern p) {
    for (const auto& b : dl.batches)
        if (b.kind == roll::CmdKind::Rects && b.layer == roll::DrawLayer::Background && dl.styles[b.style].pattern == p && !b.rects.empty()) return true;
    return false;
}
}  // namespace

class TestRollAdditions : public QObject {
    Q_OBJECT
private slots:
    void cues() {  // FR-001
        Rig r;
        QVERIFY(r.ready());
        const std::string active = r.look(r.n[0]), context = r.look(r.padNote);
        QVERIFY(!active.empty() && !context.empty());
        QVERIFY2(active != context, active.c_str());
        r.roll->adoptSelection({r.n[0]});
        QVERIFY2(r.look(r.n[0]) != active, "a selected note differs from an active one only by colour");
        QCOMPARE(r.look(r.n[1]), active);
        QCOMPARE(r.song(), r.before);
    }

    void lasso() {  // FR-002
        Rig r;
        QVERIFY(r.ready());
        // From empty space below the first note over the first two lead notes; the pad's note lies inside the rectangle.
        r.drag(r.at(800, 58), r.at(100, 63));
        QCOMPARE(r.selected(), (Ids{r.n[0], r.n[1]}));
        QVERIFY2(r.roll->selectionText().startsWith("2 notes selected in 1 track"), qPrintable(r.roll->selectionText()));
        QVERIFY(r.roll->accessibleDescription().contains(r.roll->selectionText()));
        QCOMPARE(r.song(), r.before);
    }

    void keyboardCursor() {  // FR-003
        Rig r;
        QVERIFY(r.ready());
        QTest::keyClick(r.roll, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(r.selected(), (Ids{r.n[0]}));
        QTest::keyClick(r.roll, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(r.selected(), (Ids{r.n[1]}));
        QTest::keyClick(r.roll, Qt::Key_Right, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(r.selected(), (Ids{r.n[1], r.n[2]}));
        QTest::keyClick(r.roll, Qt::Key_Left, Qt::ControlModifier);
        QCOMPARE(r.selected(), (Ids{r.n[1]}));
        QCOMPARE(r.song(), r.before);
    }

    void overlapPicker() {  // FR-004
        Rig r;
        QVERIFY(r.ready());
        r.drag(r.at(2 * 1920 + 80, 60), r.at(2 * 1920 + 800, 60));
        QCOMPARE(r.song(), r.before);
        QListWidget* list = r.roll->pickListWidget();
        QVERIFY(list && list->isVisible());
        QCOMPARE(list->accessibleName(), QStringLiteral("Overlapping notes"));
        QCOMPARE(list->count(), 2);
        const auto front = StableId(list->currentItem()->data(Qt::UserRole).toULongLong());
        QTest::keyClick(list, Qt::Key_Down);
        const auto other = StableId(list->currentItem()->data(Qt::UserRole).toULongLong());
        QVERIFY(front != other && (front == r.twin || other == r.twin));
        QTest::keyClick(list, Qt::Key_Return);
        QVERIFY(!list->isVisible());
        QCOMPARE(r.selected(), Ids{other});
        QCOMPARE(r.song(), r.before);
    }

    void gestureUndo() {  // FR-005
        Rig r;
        QVERIFY(r.ready());
        const int depth = r.undoDepth();
        r.drag(r.at(120, 60), r.at(120, 57));
        QVERIFY(r.song() != r.before);
        QCOMPARE(r.undoDepth(), depth + 1);
        r.w->document()->undo();
        QCOMPARE(r.song(), r.before);
        // Given up with Escape: no step.
        QTest::mousePress(r.roll, Qt::LeftButton, {}, r.at(120, 60));
        r.move(r.at(120, 55));
        QTest::keyClick(r.roll, Qt::Key_Escape);
        QTest::mouseRelease(r.roll, Qt::LeftButton, {}, r.at(120, 55));
        QCOMPARE(r.song(), r.before);
        QCOMPARE(r.undoDepth(), depth);
    }

    void zoomAndFit() {  // FR-006
        Rig r;
        QVERIFY(r.ready());
        QVERIFY(!r.inView(r.last));
        QTest::keyClick(r.roll, Qt::Key_X);
        for (StableId id : {r.n[0], r.n[3], r.padNote, r.last}) QVERIFY(r.inView(id));
        const auto perPixel = [&r] { const auto z = r.roll->viewport().zoom; return double(z.den) / double(z.num); };
        const double fitted = perPixel();
        QTest::keyClick(r.roll, Qt::Key_Equal, Qt::ControlModifier);
        QVERIFY(perPixel() < fitted);
        QTest::keyClick(r.roll, Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(perPixel(), fitted);
        r.view();
        r.roll->adoptSelection({r.last});
        QTest::keyClick(r.roll, Qt::Key_Z);
        QVERIFY(r.inView(r.last));
        QVERIFY(!r.inView(r.n[0]));
        QCOMPARE(r.song(), r.before);
    }

    void guides() {  // FR-007
        Rig r;
        QVERIFY(r.ready());
        const auto off = r.roll->currentDrawList();
        QVERIFY(!patterned(off, roll::FillPattern::Dots) && !patterned(off, roll::FillPattern::Diagonal));
        QTest::keyClick(r.roll, Qt::Key_K);
        QTest::keyClick(r.roll, Qt::Key_J);
        const auto on = r.roll->currentDrawList();
        QVERIFY(patterned(on, roll::FillPattern::Dots));
        QVERIFY(patterned(on, roll::FillPattern::Diagonal));
        QVERIFY2(r.roll->guideText().contains("key ") && r.roll->guideText().contains("Dm7"), qPrintable(r.roll->guideText()));
        QVERIFY(r.roll->accessibleDescription().contains(r.roll->guideText()));
        QTest::keyClick(r.roll, Qt::Key_K);
        QTest::keyClick(r.roll, Qt::Key_J);
        QCOMPARE(r.roll->currentDrawList().digest(), off.digest());
        QCOMPARE(r.song(), r.before);
    }

    void drumLanes() {  // FR-008
        Rig r;
        QVERIFY(r.ready());
        QVERIFY(r.strip->lanePresentation().kind != roll::LaneMode::DrumLanes);
        emit r.w->trackPanel()->trackActivated(r.drums);
        QCOMPARE(r.roll->lanePresentation().kind, roll::LaneMode::DrumLanes);
        QCOMPARE(r.strip->lanePresentation().kind, roll::LaneMode::DrumLanes);
        roll::Viewport v = r.roll->viewport();
        v.rowHeight = 14;
        v.scrollY = 0;
        v.scrollY = v.yOfPitch(45);
        r.roll->setViewport(v);
        std::string kick, snare;
        for (const auto& row : r.strip->currentLaneLayout().rows) {
            if (row.pitch == 36) kick = row.label;
            if (row.pitch == 38) snare = row.label;
        }
        QCOMPARE(kick, std::string("Bass Drum 1"));
        QCOMPARE(snare, std::string("Acoustic Snare"));
        r.strip->setFocusedPitch(38);
        QVERIFY(r.strip->accessibleDescription().contains("Drum lane Acoustic Snare (38)"));
        QVERIFY(r.roll->modeText().contains("Drum lanes"));
        emit r.w->trackPanel()->trackActivated(r.lead);
        QVERIFY(r.strip->lanePresentation().kind != roll::LaneMode::DrumLanes);
        QCOMPARE(r.song(), r.before);
    }

    void keyboardStrip() {  // FR-009
        Rig r;
        QVERIFY(r.ready());
        const auto aligned = [&r] {
            const auto keys = r.strip->currentLayout().keys;
            const auto& v = r.roll->viewport();
            // The two widgets stand side by side: compare on the screen, not inside each widget.
            const int shift = r.strip->mapToGlobal(QPoint(0, 0)).y() - r.roll->mapToGlobal(QPoint(0, 0)).y();
            for (const auto& k : keys)
                if (k.y + shift != v.yOfPitch(k.pitch) || k.h != v.rowHeight) return false;
            return !keys.empty();
        };
        QVERIFY(aligned());
        r.roll->panView(0, 70);
        QVERIFY(aligned());
        QTest::keyClick(r.roll, Qt::Key_Equal, Qt::ControlModifier | Qt::ShiftModifier);  // taller rows
        QVERIFY(r.roll->viewport().rowHeight != 10);
        QVERIFY(aligned());
        QTest::mouseClick(r.strip, Qt::LeftButton, {}, QPoint(5, r.strip->height() / 2));
        QCOMPARE(r.song(), r.before);
    }
};

MG_QTEST_MAIN(test_roll_additions, TestRollAdditions)
#include "test_roll_additions.moc"
