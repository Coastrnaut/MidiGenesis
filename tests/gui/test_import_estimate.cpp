// MG-1602: "Develop an idea" estimates sections and chords of an imported MIDI file only when its box is ticked, and the chord list
// shows that they are estimated (offscreen).
#include "mg_test_main.h"

#include <QCheckBox>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>

#include "develop_idea_panel.h"
#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "midigenesis/midi/smf.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
// Eight bars: C major and F major, one bar each in turn.
Composition eightBars() {
    Composition c;
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    for (int bar = 0; bar < 8; ++bar)
        for (int pitch : {bar % 2 ? 65 : 60, bar % 2 ? 69 : 64, bar % 2 ? 72 : 67}) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * 1920;
            n.duration = 1920;
            n.pitch = pitch;
            n.velocity = 90;
            keys.notes.push_back(n);
        }
    c.tracks.push_back(keys);
    return c;
}
}  // namespace

class TestImportEstimate : public QObject {
    Q_OBJECT
private slots:
    void estimatesOnlyWhenTicked();
};

void TestImportEstimate::estimatesOnlyWhenTicked() {
    QTemporaryDir d, ws;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = ws.filePath("song");  // saved as it goes: no question about unsaved changes
    MainWindow w(o);
    w.show();
    const QString path = d.filePath("keys.mid");
    const auto bytes = midi::writeSmf(midi::compositionToSmf(eightBars()));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    f.close();
    w.setImportPathProvider([&] { return path; });

    DevelopIdeaPanel* panel = w.studioShell()->developIdeaPanel();
    QVERIFY(panel != nullptr);
    QVERIFY(!panel->estimateBox()->isChecked());
    QVERIFY(panel->importIdea());
    QVERIFY(w.document()->comp().sections.empty() && w.document()->comp().chords.empty());

    panel->estimateBox()->setChecked(true);
    QVERIFY(panel->importIdea());
    const Composition& song = w.document()->comp();
    QVERIFY(!song.sections.empty());
    QCOMPARE(song.chords.size(), std::size_t{8});
    QVERIFY(std::all_of(song.chords.begin(), song.chords.end(), [](const ChordEvent& c) { return c.estimated; }));
    QVERIFY2(w.statusBar()->currentMessage().contains("chords estimated from the notes: 8"), qPrintable(w.statusBar()->currentMessage()));

    ChordEditor list(w.document());
    list.refresh();
    QCOMPARE(list.rowCount(), 8);
    QCOMPARE(list.item(0, 2)->text(), QStringLiteral("estimated"));
}

MG_QTEST_MAIN(test_import_estimate, TestImportEstimate)
#include "test_import_estimate.moc"
