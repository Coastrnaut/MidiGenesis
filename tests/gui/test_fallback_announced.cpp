// MG-1696 AC-1 (CAP-0247): when a section is written by a fallback engine, the studio tells the person per section which
// engine was asked for and which played. Offscreen Studio 2.0 window, offline compose job (built-in engines; no provider,
// no network). The request is the one engine_robustness_check case 8 proves falls back in the 2-bar intro.
// Planted failure: the fallback plays silently (no line, no notice, no count in the status line).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>

#include "mainwindow.h"
#include "notification_area.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/shell/fallback_notice.h"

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
gen::ComposeRequest request(bool override) {
    gen::ComposeRequest q;
    q.preset = "progressive_trance";
    q.sections = {{"intro", "intro", 2, 0.8}, {"verse", "verse", 8, 0.8}};
    if (override) q.strategyOverride[TrackRole::Lead] = "af_rondo";
    q.seed = 3;
    return q;
}
}  // namespace

class TestFallbackAnnounced : public QObject {
    Q_OBJECT
private slots:
    void announcedPerSection();
    void noFallbackNoLine();
};

void TestFallbackAnnounced::announcedPerSection() {
    // The engine's own record of the run (what the CLI prints as `fallback:` lines).
    gen::ComposeReport report;
    QVERIFY(gen::composeSong(request(true), &report).ok());
    QVERIFY(!report.fallbacks.empty());
    const auto expected = shell::fallbackNoticeLines(report);

    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    const int job = w.composeAsync(request(true));
    QVERIFY(job >= 0);
    QVERIFY(waitFor([&] { return w.jobs()->state(job) == QLatin1String("done") && !w.fallbackNotices().isEmpty(); }));
    const QStringList lines = w.fallbackNotices();
    QCOMPARE(lines.size(), static_cast<qsizetype>(expected.size()));
    bool intro = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QCOMPARE(lines[i].toStdString(), expected[static_cast<std::size_t>(i)]);
        const auto& f = report.fallbacks[static_cast<std::size_t>(i)];
        QVERIFY(lines[i].contains(QString::fromStdString("Section " + f.section)));
        QVERIFY(lines[i].contains(QString::fromStdString(f.detail.requested + " was asked for")));
        QVERIFY(f.detail.used.empty() ? lines[i].contains("left silent") : lines[i].contains(QString::fromStdString(f.detail.used + " played instead")));
        intro = intro || (f.section == "intro" && f.track.size() && f.detail.requested == "af_rondo");
    }
    QVERIFY(intro);
    // Each line is a notice, and the status line counts the sections that fell back.
    auto* hub = w.findChild<NotificationHub*>();
    QVERIFY(hub);
    for (const QString& l : lines) QVERIFY2(hub->center().find("status:" + l.toStdString()), qPrintable(l));
    QVERIFY2(w.statusText().contains(QStringLiteral("fell back to another engine")), qPrintable(w.statusText()));
    // The song itself is unchanged by the announcement: no metadata entry carries the lines.
    for (const auto& [k, v] : w.document()->comp().metadata) QVERIFY2(v.find("was asked for") == std::string::npos, k.c_str());
}

void TestFallbackAnnounced::noFallbackNoLine() {
    gen::ComposeReport report;
    QVERIFY(gen::composeSong(request(false), &report).ok());
    QVERIFY(report.fallbacks.empty());
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    const int job = w.composeAsync(request(false));
    QVERIFY(waitFor([&] { return w.jobs()->state(job) == QLatin1String("done") && w.statusText().contains(QStringLiteral("Compose")); }));
    QTest::qWait(50);
    QVERIFY(w.fallbackNotices().isEmpty());
    QVERIFY(!w.statusText().contains(QStringLiteral("fell back")));
}

MG_QTEST_MAIN(test_fallback_announced, TestFallbackAnnounced)
#include "test_fallback_announced.moc"
