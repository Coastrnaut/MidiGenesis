// MG-2432 AC-2 (backlog.r8_159.ac02): a held note drag in the piano roll goes on while another track changes, and lands as one
// undo step in the song as it is then. A change of the dragged tracks' notes or lock, of the edit scope, the tempo or metre
// map, the isolated bars or the folded drum rows ends it as before (MG-421). Studio window, offscreen, no network.
#include "mg_test_main.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

using Change = std::function<Status(Composition&)>;

struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    LayeredRollWidget* roll = nullptr;
    StableId a = 0, b = 0, c = 0, dragged = 0, chosen = 0, bNote = 0;
    QPoint from;

    explicit Rig(bool folder = false) {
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
        Composition s;
        s.title = "Kept drag";
        const auto track = [&s](const char* name, int channel, std::vector<int> pitches) {
            Track t;
            t.id = s.allocateId();
            t.name = name;
            t.channel = channel;
            for (const int pitch : pitches) {
                Note n;
                n.id = s.allocateId();
                n.start = 480 * static_cast<Tick>(t.notes.size() + 1);
                n.duration = 480;
                n.pitch = pitch;
                t.notes.push_back(n);
            }
            s.tracks.push_back(t);
        };
        track("A", 0, {60, 67});
        track("B", 1, {55, 57});
        track("C", 2, {48, 50});
        if (folder) {
            if (!w->document()->attachWorkspace(dir.filePath("song"), QStringLiteral("Kept drag")).ok()) return;
            w->document()->setComposition(s, QStringLiteral("fixture"));
        } else {
            w->document()->loadSong(s, QStringLiteral("fixture"));
        }
        if (w->document()->comp().tracks.size() != 3) return;
        const auto& tracks = w->document()->comp().tracks;
        a = tracks[0].id, b = tracks[1].id, c = tracks[2].id;
        dragged = tracks[0].notes[0].id, chosen = tracks[0].notes[1].id, bNote = tracks[1].notes[0].id;
        roll = w->studioShell()->layeredRoll();
    }
    StudioDocument& doc() const { return *w->document(); }
    LayeredRollEditor* editor() const { return w->studioShell()->rollEditor(); }
    const roll::RollGesture& gesture() const { return roll->gesture(); }
    std::string song() const { return toJson(doc().comp()).dump(); }
    const Note& note(StableId id) const {
        for (const auto& t : doc().comp().tracks)
            for (const auto& n : t.notes)
                if (n.id == id) return n;
        static const Note none;
        return none;
    }
    QPoint middle(StableId id) const {
        const Note& n = note(id);
        return QPoint(int(roll->viewport().xOfTick(n.start + n.duration / 2)), int(roll->viewport().yOfPitch(n.pitch)) + 5);
    }
    bool ready() {
        if (!roll || !a || !w->studioShell()->setLevel(shell::Level::Professional) || !w->studioShell()->switchTo(shell::Workspace::Edit))
            return false;
        if (!editor()->setActiveTrack(a).ok()) return false;
        roll::Viewport v = roll->viewport();
        v.zoom = roll::Zoom{1, 8};  // 8 ticks a pixel: a beat is 60 pixels
        v.rowHeight = 10;
        v.scrollX = 0;
        v.scrollY = 0;
        v.scrollY = v.yOfPitch(74);
        roll->setViewport(v);
        roll->setFocus();
        return roll->isVisible() && roll->width() > 400 && roll->height() > 300;
    }
    // Another note is selected; then the first one is pressed and dragged one beat to the right.
    bool drag() {
        QTest::mouseClick(roll, Qt::LeftButton, {}, middle(chosen));
        if (gesture().selectedIds() != std::vector<StableId>{chosen}) return false;
        from = middle(dragged);
        QTest::mousePress(roll, Qt::LeftButton, {}, from);
        QTest::mouseMove(roll, from + QPoint(60, 0));
        return held();
    }
    bool held() const {
        return gesture().dragging() && gesture().preview().active && gesture().preview().deltaTick == 480 &&
               gesture().selectedIds() == std::vector<StableId>{dragged};
    }
    void release() { QTest::mouseRelease(roll, Qt::LeftButton, {}, from + QPoint(60, 0)); }
    bool change(const Change& op) const { return doc().apply(QStringLiteral("someone else's change"), op); }
};

Change noteTo(StableId track, StableId note, int pitch) {
    return [=](Composition& s) {
        for (Note& n : s.findTrack(track)->notes)
            if (n.id == note) n.pitch = pitch;
        return okStatus();
    };
}

}  // namespace

class TestLayeredRollDragKept : public QObject {
    Q_OBJECT
private slots:
    void otherTrackKeepsTheDrag_data() {
        QTest::addColumn<bool>("folder");
        QTest::newRow("song in memory") << false;
        QTest::newRow("song folder") << true;
    }
    void otherTrackKeepsTheDrag();
    void ownSettingsKeepTheDrag();
    void everythingElseEndsIt_data();
    void everythingElseEndsIt();
    void multiTrackDrag();
    void newDrumRowEndsIt();
};

void TestLayeredRollDragKept::otherTrackKeepsTheDrag() {
    QFETCH(bool, folder);
    Rig r(folder);
    QVERIFY(r.ready() && r.drag());
    QVERIFY(r.change(noteTo(r.b, r.bNote, 53)));
    QVERIFY2(r.held(), "a change of track B ended the drag on track A");  // planted fault "drag always ends" fails here
    QVERIFY(r.roll->scene()->findNote(r.bNote)->pitch == 53);              // and the roll shows it
    (void)r.doc().revisionToken();                                         // the song is stored: another object, the same notes
    QVERIFY2(r.held(), "storing the song ended the drag");
    r.doc().undo();
    QApplication::processEvents();
    QVERIFY2(r.held(), "undoing the change of track B ended the drag");
    r.doc().redo();
    QApplication::processEvents();
    QVERIFY(r.held());
    QVERIFY(r.change([&](Composition& s) {  // B is removed and another track comes
        std::erase_if(s.tracks, [&](const Track& t) { return t.id == r.b; });
        Track t;
        t.id = s.allocateId();
        t.name = "D";
        s.tracks.push_back(t);
        return okStatus();
    }));
    QVERIFY(r.held());
    const std::string before = r.song();
    QCOMPARE(r.note(r.dragged).start, Tick(480));
    r.release();
    QVERIFY(!r.gesture().pressed());
    QCOMPARE(r.note(r.dragged).start, Tick(960));
    QCOMPARE(r.doc().comp().tracks.back().name, std::string("D"));
    r.doc().undo();
    QCOMPARE(r.song(), before);  // one step, and only the drag's
}

void TestLayeredRollDragKept::ownSettingsKeepTheDrag() {
    Rig r;
    QVERIFY(r.ready() && r.drag());
    QVERIFY(r.change([&](Composition& s) {
        Track& t = *s.findTrack(r.a);
        t.muted = t.solo = true;
        t.name = "Lead";
        t.program = 40;
        t.channel = 5;
        return okStatus();
    }));
    QVERIFY(r.held());
    r.release();
    QCOMPARE(r.note(r.dragged).start, Tick(960));
    QCOMPARE(r.doc().comp().tracks[0].name, std::string("Lead"));
}

void TestLayeredRollDragKept::everythingElseEndsIt_data() {
    QTest::addColumn<int>("way");
    QTest::addColumn<bool>("selectionBack");  // the notes selected before the press can still be edited
    QTest::newRow("a note of A changed") << 0 << true;
    QTest::newRow("A locked") << 1 << false;
    QTest::newRow("another active track") << 2 << false;
    QTest::newRow("multi-track mode") << 3 << true;
    QTest::newRow("tempo changed") << 4 << true;
    QTest::newRow("metre changed") << 5 << true;
    QTest::newRow("bars isolated") << 6 << true;
    QTest::newRow("A hidden") << 7 << false;
}

void TestLayeredRollDragKept::everythingElseEndsIt() {
    QFETCH(int, way);
    QFETCH(bool, selectionBack);
    Rig r;
    QVERIFY(r.ready() && r.drag());
    if (way == 0) QVERIFY(r.change(noteTo(r.a, r.chosen, 65)));
    if (way == 1) QVERIFY(r.change([&](Composition& s) { s.findTrack(r.a)->locked = true; return okStatus(); }));
    if (way == 2) QVERIFY(r.editor()->setActiveTrack(r.b).ok());
    if (way == 3) r.editor()->setMultiTrack({r.a, r.c});
    if (way == 4) QVERIFY(r.change([](Composition& s) { s.timeMap.setTempo(0, 90.0); return okStatus(); }));
    if (way == 5) QVERIFY(r.change([](Composition& s) { s.timeMap.setMeter(0, 3, 4); return okStatus(); }));
    if (way == 6) r.editor()->toggleBarIsolation();
    if (way == 7) {
        auto layers = r.editor()->layers();
        QVERIFY(layers.setVisible(r.a, false).ok());
        r.editor()->setLayers(layers);
    }
    QVERIFY(!r.gesture().pressed());
    QCOMPARE(r.gesture().selectedIds(), selectionBack ? std::vector<StableId>{r.chosen} : std::vector<StableId>{});
    const std::string before = r.song();
    r.release();
    QCOMPARE(r.song(), before);  // nothing was applied
    QCOMPARE(r.note(r.dragged).start, Tick(480));
}

void TestLayeredRollDragKept::multiTrackDrag() {
    Rig r;
    QVERIFY(r.ready());
    r.editor()->setMultiTrack({r.a, r.c});
    r.editor()->confirmScope();
    QVERIFY(r.drag());
    QVERIFY(r.change(noteTo(r.b, r.bNote, 53)));
    QVERIFY(r.held());
    r.release();
    QCOMPARE(r.note(r.dragged).start, Tick(960));
    r.doc().undo();
    QCOMPARE(r.note(r.dragged).start, Tick(480));

    QVERIFY(r.drag());
    QVERIFY(r.change(noteTo(r.c, r.doc().comp().tracks[2].notes[0].id, 47)));  // C can be edited too
    QVERIFY(!r.gesture().pressed());
    r.release();
    QCOMPARE(r.note(r.dragged).start, Tick(480));
}

// The folded drum view shows only the rows in use: a new one moves the notes under the pointer.
void TestLayeredRollDragKept::newDrumRowEndsIt() {
    Rig r;
    QVERIFY(r.ready());
    QVERIFY(r.change([&](Composition& s) {
        s.findTrack(r.a)->channel = s.findTrack(r.b)->channel = 9;
        return okStatus();
    }));
    r.roll->setDrumFold(true);
    QVERIFY(!r.roll->viewport().rows.empty());
    QVERIFY(r.drag());
    QVERIFY(r.change([&](Composition& s) { s.findTrack(r.b)->notes[0].velocity = 30; return okStatus(); }));
    QVERIFY(r.held());
    QVERIFY(r.change(noteTo(r.b, r.bNote, 38)));
    QVERIFY(!r.gesture().pressed());
    const std::string before = r.song();
    r.release();
    QCOMPARE(r.song(), before);
}

MG_QTEST_MAIN(test_layered_roll_drag_kept, TestLayeredRollDragKept)
#include "test_layered_roll_drag_kept.moc"
