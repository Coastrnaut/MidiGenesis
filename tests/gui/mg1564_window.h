#pragma once
// MG-1564: the studio window with a song in its piano roll, for the three tests test_mg1564_*.cpp (offscreen, no network).
#include <QAction>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

namespace mg1564 {

using namespace mg;

struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<gui::MainWindow> w;
    gui::LayeredRollWidget* roll = nullptr;

    explicit Studio(const Composition& song) {
        gui::MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<gui::MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        w->document()->loadSong(song, QStringLiteral("fixture"));
        roll = w->studioShell()->layeredRoll();
    }
    // The Edit page with the roll at the song start: 8 ticks a pixel, 10 pixels a row, `top` the highest row in sight.
    bool ready(int top) {
        if (!roll || !w->studioShell()->setLevel(shell::Level::Professional) || !w->studioShell()->switchTo(shell::Workspace::Edit))
            return false;
        roll::Viewport v = roll->viewport();
        v.zoom = roll::Zoom{1, 8};
        v.rowHeight = 10;
        v.scrollX = 0;
        v.scrollY = 0;
        v.scrollY = v.yOfPitch(top);
        roll->setViewport(v);
        roll->setFocus();
        return roll->isVisible() && roll->width() > 400 && roll->height() > 200;
    }
    gui::StudioDocument& doc() const { return *w->document(); }
    const Composition& song() const { return doc().comp(); }
    std::string json() const { return toJson(song()).dump(); }
    std::vector<StableId> selected() const { return roll->gesture().selectedIds(); }
    // An entry of the roll's More menu, chosen like the person does.
    bool choose(const char* entry) const {
        auto* a = w->findChild<QAction*>(QString::fromLatin1(entry));
        if (!a || !a->isEnabled()) return false;
        a->trigger();
        return true;
    }
};

inline Track& addTrack(Composition& c, const char* name, TrackRole role) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = static_cast<int>(c.tracks.size());
    c.tracks.push_back(std::move(t));
    return c.tracks.back();
}

inline Note& addNote(Composition& c, Track& t, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    t.notes.push_back(n);
    return t.notes.back();
}

}  // namespace mg1564
