// MG-2211 (CAP-0570 AC-1) back and forward view history (offscreen): three views that differ in track, bars and zoom;
// Alt+Left twice and Alt+Right twice show each of them exactly; a new view after going back drops the later ones; both
// ends say so; playback scrolling adds no view; a deleted track and a new song; the song, selection and undo stay as they are.
#include "mg_test_main.h"
#include <QAction>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = "studio2";
    return o;
}
Composition song() {
    Composition c;
    c.title = "Views";
    for (int k = 0; k < 3; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = "Part " + std::to_string(k + 1);
        for (int i = 0; i < 256; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = 40 + 12 * k + i % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
struct View {
    StableId track;
    roll::Zoom zoom;
    std::int64_t x;
    bool operator==(const View& o) const { return track == o.track && zoom.num == o.zoom.num && zoom.den == o.zoom.den && x == o.x; }
};
}  // namespace

class TestViewHistory : public QObject {
    Q_OBJECT
private slots:
    void backAndForward() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(shell::Level::Professional));
        QVERIFY(s->switchTo(shell::Workspace::Edit));
        w.document()->setComposition(song(), "seed");
        auto* roll = w.findChild<LayeredRollWidget*>();
        QVERIFY(roll);
        roll->setFocus();
        const auto tracks = w.document()->comp().tracks;
        auto shown = [&] {
            const auto v = s->captureViewSession();
            return View{v.activeTrack, roll::Zoom{v.zoomNum, v.zoomDen}, v.scrollX};
        };
        // The person chooses a track, a zoom and a place; a view counts at the next history step or after the rest time.
        auto look = [&](std::size_t track, int den, Tick from) {
            emit w.trackPanel()->trackActivated(tracks[track].id);
            roll::Viewport vp = roll->unfoldedViewport();
            vp.zoom = roll::Zoom{1, den};
            vp.scrollX = vp.absX(from);
            roll->restoreUnfoldedViewport(vp);
            return shown();
        };
        auto* back = w.findChild<QAction*>("actionViewBack");
        auto* forward = w.findChild<QAction*>("actionViewForward");
        QVERIFY(back && forward);
        QCOMPARE(back->shortcut(), QKeySequence("Alt+Left"));
        QCOMPARE(forward->shortcut(), QKeySequence("Alt+Right"));
        // Until the rest time has run out and the view counts. A fixed wait is not enough: on a busy computer it can end
        // before the rest timer was served, and then the next view replaces this one unrecorded.
        auto rest = [&](const View& v) {
            QVERIFY(s->viewResting());
            QTRY_VERIFY_WITH_TIMEOUT(!s->viewResting(), 30000);
            QVERIFY(shown() == v);
        };

        const View a = look(0, 4, 4 * 1920);
        rest(a);
        if (QTest::currentTestFailed()) return;
        const View b = look(1, 8, 20 * 1920);
        rest(b);
        if (QTest::currentTestFailed()) return;
        const std::string music = toJson(w.document()->comp()).dump();
        const QString rev = w.document()->revisionToken();
        const View c = look(2, 2, 12 * 1920);  // no rest: the step itself records it
        const auto selectionAtC = s->selection().tracks();
        QVERIFY(!(a == b) && !(b == c) && !(a == c));
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
        QVERIFY(shown() == b);
        QCOMPARE(w.statusBar()->currentMessage(), QString("Previous view."));
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
        QVERIFY(shown() == a);
        QTest::keyClick(roll, Qt::Key_Right, Qt::AltModifier);
        QVERIFY(shown() == b);
        QTest::keyClick(roll, Qt::Key_Right, Qt::AltModifier);
        QVERIFY(shown() == c);
        QTest::keyClick(roll, Qt::Key_Right, Qt::AltModifier);
        QVERIFY(shown() == c);
        QCOMPARE(w.statusBar()->currentMessage(), QString("There is no later view."));
        QCOMPARE(toJson(w.document()->comp()).dump(), music);  // no note was moved by the arrows
        QCOMPARE(w.document()->revisionToken(), rev);
        QCOMPARE(s->selection().tracks(), selectionAtC);

        // back, then a new view: there is no later view any more
        back->trigger();
        const View e = look(0, 8, 40 * 1920);
        forward->trigger();
        QVERIFY(shown() == e);
        QCOMPARE(w.statusBar()->currentMessage(), QString("There is no later view."));
        back->trigger();
        QVERIFY(shown() == b);
        forward->trigger();
        QVERIFY(shown() == e);

        // playback scrolls the roll by itself: no new view; Alt+Left first returns to the chosen one
        roll::PlayheadView p;
        p.visible = p.playing = true;
        p.tick = 200 * 480;
        roll->followController().onPlaybackStarted();
        roll->setPlayhead(p);
        QVERIFY(!(shown() == e));
        QTest::qWait(900);  // longer than the rest time
        back->trigger();
        QVERIFY(shown() == e);
        p.playing = false;
        roll->setPlayhead(p);
        back->trigger();
        QVERIFY(shown() == b);

        // the first view, then the end of the history
        for (int i = 0; i < 5; ++i) back->trigger();
        QCOMPARE(w.statusBar()->currentMessage(), QString("There is no earlier view."));
        QCOMPARE(toJson(w.document()->comp()).dump(), music);
    }

    // MG-3122 (RR05-0014): zoom into bar 12, then go to bar 40, press View Back: the roll returns to bar 12's zoom, row
    // height, horizontal and vertical scroll, and the song, its revision, its undo state and the active track stay.
    void barTwelveThenForty() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(shell::Level::Professional));
        QVERIFY(s->switchTo(shell::Workspace::Edit));
        w.document()->setComposition(song(), "seed");
        auto* roll = w.findChild<LayeredRollWidget*>();
        QVERIFY(roll);
        roll->setFocus();
        auto set = [&](int den, int rowHeight, int bar, std::int64_t scrollY) {
            roll::Viewport vp = roll->unfoldedViewport();
            vp.zoom = roll::Zoom{1, den};
            vp.rowHeight = rowHeight;
            vp.scrollX = vp.absX(Tick(bar - 1) * 1920);
            vp.scrollY = scrollY;
            roll->restoreUnfoldedViewport(vp);
            return s->captureViewSession();
        };
        const auto twelve = set(4, 12, 12, 120);
        QCOMPARE(twelve.rowHeight, 12);  // the values were taken as given, so the comparison below means something
        QCOMPARE(twelve.scrollY, std::int64_t(120));
        QVERIFY(s->viewResting());
        QTRY_VERIFY_WITH_TIMEOUT(!s->viewResting(), 30000);  // bar 12 counts as a view of its own now
        const std::string music = toJson(w.document()->comp()).dump();
        const QString rev = w.document()->revisionToken();
        const bool undo = w.document()->canUndo();
        const StableId active = twelve.activeTrack;
        const auto forty = set(16, 6, 40, 0);  // no rest: the step itself records it
        QVERIFY(forty.zoomDen != twelve.zoomDen && forty.rowHeight != twelve.rowHeight && forty.scrollX != twelve.scrollX &&
                forty.scrollY != twelve.scrollY);
        QTest::keyClick(roll, Qt::Key_Left, Qt::AltModifier);
        const auto back = s->captureViewSession();
        QCOMPARE(back.zoomNum, twelve.zoomNum);
        QCOMPARE(back.zoomDen, twelve.zoomDen);
        QCOMPARE(back.rowHeight, twelve.rowHeight);
        QCOMPARE(back.scrollX, twelve.scrollX);
        QCOMPARE(back.scrollY, twelve.scrollY);
        QCOMPARE(w.statusBar()->currentMessage(), QString("Previous view."));
        QCOMPARE(toJson(w.document()->comp()).dump(), music);
        QCOMPARE(w.document()->revisionToken(), rev);
        QCOMPARE(w.document()->canUndo(), undo);
        QCOMPARE(back.activeTrack, active);
    }

    void deletedTrackAndNewSong() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.resize(1600, 1000);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(shell::Level::Professional));
        QVERIFY(s->switchTo(shell::Workspace::Edit));
        w.document()->setComposition(song(), "seed");
        auto* roll = w.findChild<LayeredRollWidget*>();
        auto* back = w.findChild<QAction*>("actionViewBack");
        const auto tracks = w.document()->comp().tracks;
        auto scrollTo = [&](Tick t) {
            roll::Viewport vp = roll->unfoldedViewport();
            vp.scrollX = vp.absX(t);
            roll->restoreUnfoldedViewport(vp);
            return s->captureViewSession();
        };
        emit w.trackPanel()->trackActivated(tracks[2].id);
        const auto gone = scrollTo(16 * 1920);
        QVERIFY(s->viewResting());
        QTRY_VERIFY_WITH_TIMEOUT(!s->viewResting(), 30000);  // the view counts now
        emit w.trackPanel()->trackActivated(tracks[0].id);
        (void)scrollTo(30 * 1920);
        QVERIFY(w.document()->apply("Delete track", [](Composition& c) {
            c.tracks.pop_back();
            return okStatus();
        }));
        back->trigger();
        QCOMPARE(s->captureViewSession().scrollX, gone.scrollX);          // the bars come back
        QCOMPARE(s->captureViewSession().activeTrack, tracks[0].id);      // the deleted track does not

        w.document()->loadSong(song(), "another song");
        back->trigger();
        QCOMPARE(w.statusBar()->currentMessage(), QString("There is no earlier view."));
    }
};

MG_QTEST_MAIN(test_view_history, TestViewHistory)
#include "test_view_history.moc"
