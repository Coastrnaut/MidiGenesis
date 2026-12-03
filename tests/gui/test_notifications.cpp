// MG-400 progress and notifications in the Studio 2.0 shell (--shell=studio2): a routine sequence (compose job to
// completion, a failing job, an export, an autosave commit, two status messages, a layout save) opens no modal window
// (application event filter) and produces the expected notices; an injected storage failure gives a sticky banner with
// the MG-313 fields and Retry save, which resolves after a successful retry; every finished job yields exactly one
// notice with its actual state and the job summary equals the job manager's states; history and details have spoken
// names and are reachable by keyboard; the classic window is unchanged (no banner, no dock).
#include "mg_test_main.h"
#include <QApplication>
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QThread>
#include <atomic>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "notification_area.h"
#include "panels.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
class ModalCounter : public QObject {
public:
    int modals = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::Show) {
            auto* w = qobject_cast<QWidget*>(o);
            if (w && w->isWindow() && w->isModal()) ++modals;
        }
        return false;
    }
};
gen::ComposeRequest shortSong() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:4";
    r.seed = 4;
    return r;
}
MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
NotificationHub* hub(MainWindow& w) { return w.findChild<NotificationHub*>(); }
}  // namespace

class TestNotifications : public QObject {
    Q_OBJECT
private slots:
    void routineWorkIsNotModal();
    void saveFailureBannerResolves();
    void jobSummaryAndAccessibility();
    void classicUnchanged();
};

void TestNotifications::routineWorkIsNotModal() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2"), d.filePath("routine.mgworkspace")));
    w.show();
    ModalCounter counter;
    qApp->installEventFilter(&counter);
    NotificationHub* h = hub(w);
    QVERIFY(h);
    // 1: compose job to completion
    const int job = w.composeAsync(shortSong());
    QVERIFY(w.jobs()->waitFor(job, 60000));
    QCOMPARE(w.jobs()->state(job), QStringLiteral("done"));
    QVERIFY(h->center().find("job:" + std::to_string(job)));
    QCOMPARE(h->center().find("job:" + std::to_string(job))->severity, shell::Severity::Success);
    // 2: a failing job
    const int bad = w.jobs()->start(QStringLiteral("Failing check"), [](JobContext) { return QStringLiteral("simulated failure"); });
    QVERIFY(w.jobs()->waitFor(bad, 10000));
    const shell::Notice* nb = h->center().find("job:" + std::to_string(bad));
    QVERIFY(nb && nb->severity == shell::Severity::Error && nb->details == "simulated failure");
    // 3: export
    QVERIFY(w.exportProductionMidiTo(d.path(), "prod").ok());
    // 4: autosave commit (an edit stored at once)
    QVERIFY(w.document()->apply("edit", [](Composition& c) {
        if (!c.tracks.empty() && !c.tracks.front().notes.empty()) c.tracks.front().notes.front().velocity = 77;
        return okStatus();
    }));
    // 5, 6: status messages (one repeated: coalesced)
    w.statusBar()->showMessage(QStringLiteral("Layout check"));
    w.statusBar()->showMessage(QStringLiteral("Something else"));
    w.statusBar()->showMessage(QStringLiteral("Layout check"));  // the status bar reports changes only
    QCOMPARE(h->center().find("status:Layout check")->count, std::uint64_t(2));
    // 7: save layout (status message)
    w.studioShell()->saveCurrentLayout();
    QCoreApplication::processEvents();
    qApp->removeEventFilter(&counter);
    QCOMPARE(counter.modals, 0);
    QVERIFY(h->center().notices().size() >= 5);
}

void TestNotifications::saveFailureBannerResolves() {
    QTemporaryDir d;
    const QString ws = d.filePath("fail.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    w.show();
    Composition c;
    Track t;
    t.id = c.allocateId();
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    w.document()->setComposition(c, "seed");
    auto* banner = w.findChild<NotificationBanner*>(QStringLiteral("notificationBanner"));
    QVERIFY(banner);
    QVERIFY(!banner->isVisible());
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    ModalCounter counter;
    qApp->installEventFilter(&counter);
    w.document()->apply("edit", [](Composition& x) { x.tracks.front().notes.front().pitch += 1; return okStatus(); });
    QVERIFY(banner->isVisible());
    QCOMPARE(banner->titleLabel()->text(), QStringLiteral("Save failed"));
    QVERIFY(banner->bodyLabel()->text().contains(QStringLiteral("simulated I/O error")));
    QVERIFY(banner->bodyLabel()->text().contains(QStringLiteral("are safe")));
    QVERIFY(banner->bodyLabel()->text().contains(QStringLiteral("Not saved")));
    QVERIFY(!banner->accessibleDescription().isEmpty());
    QCOMPARE(banner->actionButtons().size(), 1);
    QCOMPARE(banner->actionButtons().front()->text(), QStringLiteral("Retry save"));
    // Details opens the history on this notice (keyboard-reachable, read-only text)
    QTest::mouseClick(banner->detailsButton(), Qt::LeftButton);
    auto* panel = w.findChild<NotificationsPanel*>(QStringLiteral("notificationsPanel"));
    QVERIFY(panel && w.findChild<QDockWidget*>(QStringLiteral("dockNotifications"))->isVisible());
    QVERIFY(panel->details()->toPlainText().contains(QStringLiteral("What is safe:")));
    QVERIFY(panel->details()->toPlainText().contains(QStringLiteral("simulated I/O error")));
    sql->setStatementHookForTest({});
    QTest::mouseClick(banner->actionButtons().front(), Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!w.document()->hasPendingEdits());
    QVERIFY(!banner->isVisible());
    QVERIFY(hub(w)->center().find("save")->resolved);
    qApp->removeEventFilter(&counter);
    QCOMPARE(counter.modals, 0);
}

void TestNotifications::jobSummaryAndAccessibility() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    NotificationHub* h = hub(w);
    auto* panel = w.findChild<NotificationsPanel*>(QStringLiteral("notificationsPanel"));
    QVERIFY(panel && w.findChild<QDockWidget*>(QStringLiteral("dockNotifications")));
    QCOMPARE(panel->jobSummary()->text(), QStringLiteral("Background jobs: No background jobs"));
    std::atomic<bool> release{false};
    const int slow = w.jobs()->start(QStringLiteral("Slow"), [&release](JobContext) {
        while (!release.load()) QThread::msleep(5);
        return QString();
    });
    QTRY_VERIFY(panel->jobSummary()->text().contains(QStringLiteral("1 running")));
    auto counts = h->jobCounts();
    QCOMPARE(counts.running, std::size_t(1));
    release = true;
    QVERIFY(w.jobs()->waitFor(slow, 10000));
    QTRY_COMPARE(panel->jobSummary()->text(), QStringLiteral("Background jobs: No background jobs"));
    QCOMPARE(h->jobCounts().done, std::size_t(1));
    // exactly one notice per finished job
    int perJob = 0;
    for (const auto& n : h->center().notices()) perJob += n.key == "job:" + std::to_string(slow) ? 1 : 0;
    QCOMPARE(perJob, 1);
    QVERIFY(!panel->list()->accessibleName().isEmpty() && !panel->details()->accessibleName().isEmpty());
    QVERIFY(panel->details()->focusPolicy() != Qt::NoFocus);
    QVERIFY(panel->list()->count() >= 1);
    panel->list()->setCurrentRow(0);
    QVERIFY(panel->details()->toPlainText().contains(QStringLiteral("Slow")));
}

void TestNotifications::classicUnchanged() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    QVERIFY(!w.findChild<NotificationBanner*>());
    QVERIFY(!w.findChild<QDockWidget*>(QStringLiteral("dockNotifications")));
}

MG_QTEST_MAIN(test_notifications, TestNotifications)
#include "test_notifications.moc"
