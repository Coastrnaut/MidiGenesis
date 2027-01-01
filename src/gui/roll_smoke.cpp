// MG-2329: the piano roll start check (see roll_smoke.h).
#include "roll_smoke.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>
#include <cstdio>
#include <string>

#include "document.h"
#include "mainwindow.h"
#include "pianoroll_accel.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

namespace mg::gui {
namespace {

// Two tracks with four notes each at 120 BPM in 4/4.
Composition smokeRollSong() {
    Composition song;
    for (const int base : {60, 36}) {
        Track t;
        t.id = song.allocateId();
        t.name = base == 60 ? "Lead" : "Bass";
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = song.allocateId();
            n.start = i * song.timeMap.barToTick(1) / 4;
            n.duration = song.timeMap.barToTick(1) / 4;
            n.pitch = base + 2 * i;
            t.notes.push_back(n);
        }
        song.tracks.push_back(t);
    }
    return song;
}

int say(const std::string& line, int code) {
    std::printf("%s\n", line.c_str());
    std::fflush(stdout);
    return code;
}

}  // namespace

int runRollSmoke(MainWindow* window, int timeoutMs) {
    StudioShell* studio = window ? window->studioShell() : nullptr;
    LayeredRollWidget* roll = studio ? studio->layeredRoll() : nullptr;
    if (!roll) return say("piano roll: not started (no studio window with a piano roll)", 1);
    studio->switchTo(shell::Workspace::Edit);
    window->document()->setComposition(smokeRollSong(), QStringLiteral("smoke roll"));
    const int before = roll->paintedFrames();
    QElapsedTimer waited;
    waited.start();
    while (roll->paintedFrames() == before && !roll->isAccelerated() && waited.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        QThread::msleep(10);
    }
    const int frames = roll->paintedFrames() - before;
    // "Software rendering (OpenGL turned off at start)": the words in the brackets
    const std::string text = roll->renderDecision().text;
    const auto open = text.find('('), close = text.rfind(')');
    const std::string why = open != std::string::npos && close != std::string::npos && close > open ? text.substr(open + 1, close - open - 1) : text;
    const bool software = !roll->isAccelerated();
    return say("piano roll: " + std::string(software ? "software" : "accelerated") + " (" + why + "), frames " + std::to_string(frames) +
                   ", contexts " + std::to_string(probeContextAttempts()),
               software && frames > 0 ? 0 : 1);
}

}  // namespace mg::gui
