// MG-1544 amendment 004 (CAP-0182 AC-2) backlog.cap_0182.ac02_window_guard: the pad and bass guard of the studio window.
// On for new songs (amendment 005); the Generate menu switch is kept in the settings; a song composed with it on has no
// stuck pad or bass line, stores the setting and names each repair as a notice; with it off the stuck line is there and
// nothing is said. A saved song without the setting keeps it so until the person uses the switch.
// Offscreen window, offline compose job (built-in engines; no provider, no network).
// Planted failure: the window composes without passing the switch on; the stuck line comes out and no repair is named.
#include "mg_test_main.h"
#include <QAction>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>

#include "mainwindow.h"
#include "notification_area.h"
#include "midigenesis/generators/song.h"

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
    return o;
}
bool waitFor(const std::function<bool()>& f, int ms = 60000) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}
// A song in which the engine of the bass keeps one pitch.
gen::ComposeRequest request() {
    gen::ComposeRequest q;
    q.preset = "progressive_trance";
    q.sections = {{"verse", "verse", 8, 0.8}, {"chorus", "chorus", 8, 0.8}};
    q.strategyOverride[TrackRole::Bass] = "clave_son";
    q.seed = 3;
    return q;
}
std::size_t stuck(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Bass) n += gen::padBassFindings(t.notes, c.timeMap, 0, c.totalBars()).size();
    return n;
}
}  // namespace

class TestPadBassGuardWindow : public QObject {
    Q_OBJECT
private slots:
    void switchRepairsAndSays();
};

void TestPadBassGuardWindow::switchRepairsAndSays() {
    QTemporaryDir d;
    const auto compose = [](MainWindow& w) {
        const int job = w.composeAsync(request());
        return job >= 0 && waitFor([&] { return w.jobs()->state(job) == QLatin1String("done") && !w.document()->comp().tracks.empty(); });
    };
    {
        MainWindow w(opts(d));
        w.show();
        auto* action = w.findChild<QAction*>("actionPadBassGuard");
        QVERIFY(action && action->isCheckable() && action->isChecked());  // on for new songs
        QVERIFY(w.document()->newSongGuard() && w.document()->stepGuard() == true);
        QVERIFY(!w.document()->padBassGuard());  // the person said nothing: a saved song keeps its own setting
        action->trigger();
        QVERIFY(compose(w));
        QVERIFY(stuck(w.document()->comp()) > 0);  // the planted line
        QVERIFY(w.padBassRepairs().isEmpty());
        QVERIFY(!gen::padBassGuardOf(w.document()->comp()).on);
        w.document()->setPadBassGuard(std::nullopt);  // as after a start with the song opened from its file
        w.document()->setGuardNewSongs(true);
        QVERIFY(!w.document()->stepGuard());  // it has notes and no setting: a plan for it is made without the guard
    }
    QFile::remove(d.filePath("settings.ini"));
    {
        MainWindow w(opts(d));
        w.show();
        QVERIFY(w.findChild<QAction*>("actionPadBassGuard")->isChecked());
        QVERIFY(compose(w));  // nothing was switched: the default
        QVERIFY(waitFor([&] { return !w.padBassRepairs().isEmpty(); }));
        QCOMPARE(stuck(w.document()->comp()), std::size_t{0});
        QVERIFY(gen::padBassGuardOf(w.document()->comp()).on);
        auto* hub = w.findChild<NotificationHub*>();
        QVERIFY(hub);
        for (const QString& line : w.padBassRepairs()) {
            QVERIFY2(line.contains("track=bass"), qPrintable(line));
            QVERIFY2(hub->center().find("status:" + line.toStdString()), qPrintable(line));
        }
        QVERIFY2(w.statusText().contains(QStringLiteral("by the guard")), qPrintable(w.statusText()));
    }
    // The switch: off leaves the next song alone, and the next start remembers it.
    MainWindow again(opts(d));
    again.show();
    auto* action = again.findChild<QAction*>("actionPadBassGuard");
    QVERIFY(action && action->isChecked());
    QVERIFY(compose(again));
    QCOMPARE(stuck(again.document()->comp()), std::size_t{0});
    action->trigger();
    QVERIFY(compose(again));
    QVERIFY(waitFor([&] { return stuck(again.document()->comp()) > 0; }));
    QVERIFY(!gen::padBassGuardOf(again.document()->comp()).on);
    MainWindow last(opts(d));
    QVERIFY(!last.findChild<QAction*>("actionPadBassGuard")->isChecked());
    QVERIFY(!last.document()->newSongGuard() && !last.document()->padBassGuard());
}

MG_QTEST_MAIN(test_pad_bass_guard_window, TestPadBassGuardWindow)
#include "test_pad_bass_guard_window.moc"
