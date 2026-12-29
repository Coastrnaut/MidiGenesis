// MG-3081: zooming the 100,000-note song in the real studio window keeps the 95th percentile of the frame times at or
// under 33 ms. One frame: from Ctrl + one wheel notch over the roll until the window has painted its reaction.
// Rule: five runs are always measured and printed, each one over the target marked MISSED. Other work on the machine can
// only add time, so the check holds when the least disturbed run is within the target and fails when all five miss.
// SC-002: `--planted skip` leaves out one zoom step and `--planted slow` holds every frame 40 ms; both must fail (one pass per run).
#include "mg_test_main.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QWheelEvent>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/stress.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr double kTargetMs = 33.0;
constexpr int kRuns = 5;

struct PaintCount : QObject {
    int n = 0;
    bool eventFilter(QObject*, QEvent* e) override {
        n += e->type() == QEvent::Paint;
        return false;
    }
};

int fail(const char* what, int step = -1) {
    std::printf("zoom_frame_budget: FAILED: %s", what);
    if (step >= 0) std::printf(" (step %d)", step);
    std::printf("\n");
    return 1;
}

void wheel(LayeredRollWidget* roll, int notches) {
    const QPointF at(roll->width() / 2, roll->height() / 2);
    QWheelEvent e(at, roll->mapToGlobal(at), {}, QPoint(0, notches * 120), Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(roll, &e);
}
}  // namespace

MG_TEST_MAIN_ARGS(zoom_frame_budget_check, int argc, char** argv) {
    const std::string planted = argc > 2 && std::string(argv[1]) == "--planted" ? argv[2] : "";
    const int kPasses = planted.empty() ? 5 : 1;
    QApplication app(argc, argv);
    auto song = roll::makeStressCase("notes100k");
    if (!song.ok()) return fail("the notes100k song was not made");
    std::size_t songNotes = 0;
    for (const Track& t : song.value().tracks) songNotes += t.notes.size();

    QTemporaryDir dir;
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    MainWindow w(o);
    w.resize(1920, 1080);
    w.show();
    (void)w.studioShell()->setLevel(shell::Level::Professional);
    (void)w.studioShell()->switchTo(shell::Workspace::Edit);
    w.document()->loadSong(song.value(), QStringLiteral("notes100k"));
    QCoreApplication::processEvents();
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    if (!roll || !roll->isVisible()) return fail("the piano roll is not shown");
    if (roll->isAccelerated()) return fail("the software drawing path is expected");

    roll::Viewport start = roll->viewport();
    start.rowHeight = 4;  // every pitch of the song is in view, so the widest frame draws every note
    start.zoom = {1, 4};
    start.scrollX = start.scrollY = 0;
    roll->setViewport(start);
    QCoreApplication::processEvents();
    const auto widest = [&] { return roll->currentDrawList().noteRectCount(); };
    const auto level = [&] { return double(roll->viewport().zoom.num) / double(roll->viewport().zoom.den); };
    // Steps out until the whole song is in view (the levels are not timed here).
    int levels = 0;
    while (widest() < songNotes) {
        const double before = level();
        wheel(roll, -1);
        if (++levels > 40 || !(level() < before)) return fail("the whole song never came into view", levels);
    }
    for (int i = 0; i < levels; ++i) wheel(roll, 1);
    QCoreApplication::processEvents();
    if (level() != 0.25) return fail("zooming back in does not return to the first level");

    PaintCount paints;
    roll->installEventFilter(&paints);
    std::printf("zoom_frame_budget: notes100k, %zu notes, roll %dx%d, %d levels out and back, %d passes per run, target p95 %.0f ms\n",
                songNotes, roll->width(), roll->height(), levels, kPasses, kTargetMs);
    int missed = 0;
    double best = 1e9;
    for (int run = 0; run <= kRuns; ++run) {  // run 0 warms up and is printed but not judged
        std::vector<double> ms;
        int step = 0;
        for (int pass = 0; pass < kPasses; ++pass)
            for (int i = 0; i < 2 * levels; ++i, ++step) {
                const bool out = i < levels;
                const double before = level();
                paints.n = 0;
                const auto t0 = std::chrono::steady_clock::now();
                if (planted != "skip" || step != 1) wheel(roll, out ? -1 : 1);
                if (planted == "slow") std::this_thread::sleep_for(std::chrono::milliseconds(40));
                QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
                ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
                if (out ? !(level() < before) : !(level() > before)) return fail("a zoom step did not change the zoom", step);
                if (paints.n == 0) return fail("a zoom step was not painted", step);
                if (i == levels - 1 && pass == 0 && widest() != songNotes) return fail("the widest frame does not hold the whole song", step);
            }
        const roll::FrameStats s = roll::summarize(ms);
        const bool miss = s.p95 > kTargetMs;
        std::printf("  %s %d: %zu frames, median %.2f ms, p95 %.2f ms, max %.2f ms%s\n", run ? "run" : "warm-up", run, s.n, s.median, s.p95,
                    s.max, miss ? "  MISSED" : "");
        if (run == 0) continue;
        missed += miss;
        best = std::min(best, s.p95);
    }
    std::printf("zoom_frame_budget: %d of %d runs missed the target; least disturbed run p95 %.2f ms\n", missed, kRuns, best);
#if defined(NDEBUG)
    if (missed == kRuns) return fail("every run missed the target");
    std::printf("zoom_frame_budget: OK\n");
#else
    std::printf("zoom_frame_budget: OK (unoptimised build: the target is not judged)\n");
#endif
    return 0;
}
