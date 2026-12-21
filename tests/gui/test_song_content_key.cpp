// MG-3782 (MG-1696 AC-6, AC-7) in the Studio 2.0 shell, offscreen: a song that holds only chords is not shown as an
// empty song (the Tracks panel header drops its "no notes" state, as for a song with notes; a truly empty song still
// shows it), and the Inspector shows the declared key next to the estimated key per song and section, flagging a
// transposed copy, not a matching song, and reading "undefined" for a section with no pitched note.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include "context_inspector.h"
#include "document.h"
#include "mainwindow.h"
#include "panel_help.h"
#include "midigenesis/shell/song_content.h"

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
    o.shell = QStringLiteral("studio2");
    o.autosaveDebounceMs = 0;
    return o;
}

// A C major arpeggio line over 4 bars (sections "a" bars 1-4 and "b" bars 5-6, b silent), declared C major; shift
// transposes every note (the declared key stays C major).
Composition keySong(int shift) {
    Composition c;
    c.title = "Key check";
    c.key = KeySignature{0, "major"};
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.role = TrackRole::Piano;
    const int line[] = {60, 64, 67, 72, 65, 69, 72, 67, 71, 74, 79, 60, 64, 67, 60, 48};
    const Tick bar = c.timeMap.barToTick(1);
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = b * bar + i * bar / 4;
            n.duration = bar / 4;
            n.pitch = line[(b * 4 + i) % 16] + shift;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    c.sections = {Section{"a", "verse", 0, 4}, Section{"b", "outro", 4, 2}};
    return c;
}

Composition chordsOnly() {
    Composition c;
    c.title = "Chord sketch";
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.role = TrackRole::Piano;
    c.tracks.push_back(t);
    const Tick bar = c.timeMap.barToTick(1);
    const char* sym[] = {"C", "Am", "F", "G"};
    const int root[] = {0, 9, 5, 7};
    for (int i = 0; i < 4; ++i) {
        ChordEvent e;
        e.start = i * bar;
        e.duration = bar;
        e.symbol = sym[i];
        e.root = root[i];
        c.chords.push_back(e);
    }
    return c;
}

QLabel* keyLabel(MainWindow& w) { return w.findChild<QLabel*>(QStringLiteral("inspectorKeyCheck")); }
}  // namespace

class TestSongContentKey : public QObject {
    Q_OBJECT
private slots:
    void chordOnlySongNotEmpty();
    void declaredVsEstimatedKey();
};

void TestSongContentKey::chordOnlySongNotEmpty() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1800, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* tracks = w.findChild<QDockWidget*>(QStringLiteral("dockTracks"));
    QVERIFY(tracks);
    tracks->show();
    PanelHelpHeader* h = panelHelpHeader(tracks);
    QVERIFY(h);
    QTRY_VERIFY(h->emptyStateShown());  // control: a new window has no song content
    QCOMPARE(h->emptyReason(), QStringLiteral("The song has no notes yet."));
    const Composition sketch = chordsOnly();
    QVERIFY(shell::songHasContent(sketch));
    w.document()->setComposition(sketch, "chords only");
    QTRY_VERIFY(!h->emptyStateShown());  // fail: the view says empty song
    w.document()->setComposition(Composition{}, "empty");
    QTRY_VERIFY(h->emptyStateShown());  // a truly empty song is still empty
}

void TestSongContentKey::declaredVsEstimatedKey() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QLabel* label = keyLabel(w);
    QVERIFY(label);
    QCOMPARE(label->accessibleDescription(), QStringLiteral("Declared and estimated key"));

    w.document()->setComposition(keySong(0), "matching");
    QTRY_VERIFY(label->text().startsWith(QStringLiteral("Song: declared C major, estimated C major")));
    QStringList lines = label->text().split(QLatin1Char('\n'));
    QCOMPARE(lines.size(), 3);
    QVERIFY(!label->text().contains(QStringLiteral("MISMATCH")));
    QCOMPARE(lines[1], QStringLiteral("Section a (bars 1-4): declared C major, estimated C major"));
    QCOMPARE(lines[2], QStringLiteral("Section b (bars 5-6): declared C major, estimated undefined (no pitched note)"));

    w.document()->setComposition(keySong(2), "transposed copy");
    QTRY_VERIFY(label->text().contains(QStringLiteral("MISMATCH")));
    lines = label->text().split(QLatin1Char('\n'));
    QCOMPARE(lines.size(), 3);
    QCOMPARE(lines[0], QStringLiteral("Song: declared C major, estimated D major - MISMATCH"));
    QCOMPARE(lines[1], QStringLiteral("Section a (bars 1-4): declared C major, estimated D major - MISMATCH"));
    // the empty section shows no key and no flag
    QCOMPARE(lines[2], QStringLiteral("Section b (bars 5-6): declared C major, estimated undefined (no pitched note)"));
    // the window's rows equal the Qt-free rows
    QStringList expect;
    for (const auto& r : shell::keyRows(keySong(2))) expect << QString::fromStdString(shell::keyRowText(r));
    QCOMPARE(lines, expect);
}

MG_QTEST_MAIN(test_song_content_key, TestSongContentKey)
#include "test_song_content_key.moc"
