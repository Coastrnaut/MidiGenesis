// MG-3591 studio: File > Export MIDI file... writes the song through the channel plan (export/export_planned.h).
//   - a song of 32 lanes (31 melodic instruments, a kit, two empty lanes) without "Split across files" is refused with
//     export.channels.needs_ports and nothing is written;
//   - with the split it is written as <name>-port1..3.mid holding the 32 lanes in order (empty ones included), and the
//     report names every lane's route;
//   - a small song keeps the plain name and the bytes of compositionToSmf;
//   - the menu action exists and its save dialog is replaced by the test seam.
#include "mg_test_main.h"
#include <QAction>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}

Composition lanes32() {
    Composition c;
    c.title = "Lanes";
    c.timeMap.setTempo(0, 120);
    std::vector<LaneSpec> specs;
    for (int k = 1; k <= 32; ++k)
        specs.push_back({k == 1 ? "Kit" : (k == 31 || k == 32 ? "Horn" : "Lane " + std::to_string(k)), k == 1 ? TrackRole::Drums : TrackRole::Other, k == 1 ? 0 : k});
    (void)declareLanes(c, specs);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (i == 5 || i == 19) continue;
        c.tracks[i].notes.push_back({c.allocateId(), 0, 240, i == 0 ? 36 : 40 + static_cast<int>(i), 90});
    }
    return c;
}

int tracksIn(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return -1;
    const QByteArray b = f.readAll();
    auto smf = midi::readSmf(std::vector<std::uint8_t>(b.begin(), b.end()));
    return smf.ok() ? static_cast<int>(smf.value().tracks.size()) : -1;
}
}  // namespace

class TestPlannedMidiExport : public QObject {
    Q_OBJECT
private slots:
    void splitAcrossPorts();
    void lanesSurviveSaveAndReopen();
    void smallSongUnchanged();
};

void TestPlannedMidiExport::splitAcrossPorts() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.document()->setComposition(lanes32(), "seed");
    const QString out = d.filePath("song.mid");
    const Status refused = w.exportPlannedMidiTo(out, false);
    QVERIFY(!refused.ok());
    QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("export.channels.needs_ports"));
    QVERIFY(!QFile::exists(out) && !QFile::exists(d.filePath("song-port1.mid")));
    const Status written = w.exportPlannedMidiTo(out, true);
    QVERIFY2(written.ok(), written.ok() ? "" : written.error().message.c_str());
    QVERIFY(!QFile::exists(out));
    QCOMPARE(tracksIn(d.filePath("song-port1.mid")), 17);
    QCOMPARE(tracksIn(d.filePath("song-port2.mid")), 16);
    QCOMPARE(tracksIn(d.filePath("song-port3.mid")), 2);
    const QStringList report = w.lastExportPlanReport();
    QCOMPARE(report.first(), QStringLiteral("channel_plan: ports_used=3 ports_allowed=32 source_routes=off"));
    QCOMPARE(report.filter(QStringLiteral("lane_route: ")).size(), 32);
    QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("3 MIDI file")));
}

// SC-003 (studio): after an edit, a lock, a save and a reopening in another window, all 32 lanes have their ids, names,
// notes (two lanes stay empty) and locks, and the export still finds a place for each.
void TestPlannedMidiExport::lanesSurviveSaveAndReopen() {
    QTemporaryDir d;
    const QString file = d.filePath("lanes.mgproj");
    Composition kept;
    {
        MainWindow w(opts(d));
        w.document()->setComposition(lanes32(), "seed");
        QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[1].notes[0].pitch += 1; return okStatus(); }));
        QVERIFY(w.document()->apply("lock", [](Composition& c) { c.tracks[3].locked = true; return okStatus(); }));
        kept = w.document()->comp();
        QVERIFY(w.saveProjectAs(file).ok());
    }
    QCOMPARE(kept.tracks.size(), std::size_t(32));
    QTemporaryDir other;  // settings, journal and library of its own: only the project file is shared
    MainWindow w(opts(other));
    QVERIFY(w.openProject(file).ok());
    const Composition& back = w.document()->comp();
    QCOMPARE(back.tracks.size(), kept.tracks.size());
    for (std::size_t i = 0; i < kept.tracks.size(); ++i) {
        QCOMPARE(back.tracks[i].id, kept.tracks[i].id);
        QCOMPARE(back.tracks[i].name, kept.tracks[i].name);
        QCOMPARE(back.tracks[i].locked, i == 3);
        QCOMPARE(back.tracks[i].notes.size(), std::size_t(i == 5 || i == 19 ? 0 : 1));
    }
    QCOMPARE(back.tracks[1].notes[0].pitch, 42);  // the edit
    QVERIFY(w.exportPlannedMidiTo(d.filePath("again.mid"), true).ok());
    const QStringList routes = w.lastExportPlanReport().filter(QStringLiteral("lane_route: "));
    QCOMPARE(routes.size(), 32);
    for (int i = 0; i < 32; ++i)
        QVERIFY2(routes[i].startsWith(QStringLiteral("lane_route: id %1 track %2 ").arg(kept.tracks[std::size_t(i)].id).arg(i + 1)), qPrintable(routes[i]));
}

void TestPlannedMidiExport::smallSongUnchanged() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    Composition c;
    c.title = "Small";
    c.timeMap.setTempo(0, 100);
    QVERIFY(declareLanes(c, {{"Bass", TrackRole::Bass, 33}, {"Kit", TrackRole::Drums, 0}}).ok());
    c.tracks[0].notes.push_back({c.allocateId(), 0, 480, 40, 90});
    c.tracks[1].notes.push_back({c.allocateId(), 0, 120, 36, 100});
    w.document()->setComposition(c, "seed");
    auto* action = w.findChild<QAction*>(QStringLiteral("actionExportPlannedMidi"));
    QVERIFY(action);
    const QString out = d.filePath("small.mid");
    w.setMidiFilePathProvider([out] { return out; });
    action->trigger();
    QFile f(out);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray b = f.readAll();
    const auto expected = midi::writeSmf(midi::compositionToSmf(w.document()->comp()));
    QCOMPARE(std::vector<std::uint8_t>(b.begin(), b.end()), expected);
    QCOMPARE(w.lastExportPlanReport().first(), QStringLiteral("channel_plan: ports_used=1 ports_allowed=1 source_routes=off"));
}

MG_QTEST_MAIN(test_planned_midi_export, TestPlannedMidiExport)
#include "test_planned_midi_export.moc"
