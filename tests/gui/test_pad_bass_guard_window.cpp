// MG-1544 amendment 004 (CAP-0182 AC-2) backlog.cap_0182.ac02_window_guard: the pad and bass guard of the studio window.
// Off by default; the Generate menu switch is kept in the settings; a song composed with it on has no stuck pad or bass
// line, stores the setting and names each repair as a notice; with it off the stuck line is there and nothing is said.
// Offscreen window, offline compose job (built-in engines; no provider, no network).
// Planted failure: the window composes without passing the switch on; the stuck line comes out and no repair is named.
#include "mg_test_main.h"
#include <QAction>
#include <QElapsedTimer>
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
        QVERIFY(action && action->isCheckable() && !action->isChecked());  // off by default
        QVERIFY(compose(w));
        QVERIFY(stuck(w.document()->comp()) > 0);  // the planted line
        QVERIFY(w.padBassRepairs().isEmpty());
        QVERIFY(!gen::padBassGuardOf(w.document()->comp()).on);

        action->trigger();
        QVERIFY(compose(w));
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
    // The next start remembers the switch; switching it off leaves the next song alone again.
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
}

MG_QTEST_MAIN(test_pad_bass_guard_window, TestPadBassGuardWindow)
#include "test_pad_bass_guard_window.moc"
