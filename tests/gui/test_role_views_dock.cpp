// MG-481 Roles dock in the Studio 2.0 shell (offscreen): View > Roles opens the dock at the chosen role view over the
// window's song workspace (song-wide views before any session; every view once a session exists); the dock is closed
// by default and absent from the classic shell; the View menu access keys stay unique; labels never say "agent"; the
// dock's views pass the accessible-naming scan and opening them writes nothing.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QLayout>
#include <QMenu>
#include <QMenuBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "document.h"
#include "mainwindow.h"
#include "role_views_host.h"
#include "task_event_strip.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
QChar accessKey(const QString& text) {
    const int i = text.indexOf(QLatin1Char('&'));
    return i >= 0 && i + 1 < text.size() ? text.at(i + 1).toLower() : QChar();
}
}  // namespace

class TestRoleViewsDock : public QObject {
    Q_OBJECT
private slots:
    void rolesDockInStudioShell() {
        QTemporaryDir d;
        MainWindow w(opts(d, QStringLiteral("studio2"), d.filePath("song.mgworkspace")));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockRoles"));
        QVERIFY(dock);
        QVERIFY(!dock->isVisible());  // closed by default
        auto* host = w.findChild<RoleViewsHost*>(QStringLiteral("roleViewsHost"));
        QVERIFY(host);
        QVERIFY(w.document()->workspaceService());
        // No session yet: the song-wide views and a statement in words.
        QCOMPARE(host->viewIds(), (QStringList{"catalog", "cards", "progress", "filters", "settings", "coverage", "finding_audition", "album_loop"}));
        QVERIFY(host->statusText().contains("no sessions yet"));
        auto* filters = w.findChild<QAction*>(QStringLiteral("actionShowRoleFilters"));
        QVERIFY(filters);
        filters->trigger();
        // MG-596 x MG-600: the Roles host lives in the Review page (AI findings); View > Roles opens it there.
        QVERIFY(host->isVisible());
        QCOMPARE(host->currentViewId(), QString("filters"));

        // A session appears in the song workspace; the host is rebuilt with every view.
        ws::WorkspaceService* song = w.document()->workspaceService();
        orch::SessionService sessions(song->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto created = sessions.create(cfg, orch::planSongDag({{"whole", 1, 8}}).take(), orch::TaskActor::user());
        QVERIFY2(created.ok(), created.ok() ? "" : created.error().message.c_str());
        const std::size_t before = song->store().read().value()->events(1000000).value().size();
        host->rebuild();
        QCOMPARE(host->viewIds(), (QStringList{"catalog", "cards", "progress", "filters", "settings", "coverage", "finding_audition", "album_loop", "queue", "findings", "handoffs",
                                               "conflicts", "results", "stages"}));
        for (const char* name : {"actionShowRoleCatalog", "actionShowRoleTaskCards", "actionShowProgressMap", "actionShowRoleQueue", "actionShowRoleSettings", "actionShowReviewCoverage", "actionShowFindingAudition", "actionShowRoleFindings",
                                 "actionShowRoleHandoffs", "actionShowRoleConflicts", "actionShowRoleResults", "actionShowStageHistory"}) {
            auto* a = w.findChild<QAction*>(QString::fromLatin1(name));
            QVERIFY2(a, name);
            a->trigger();
            QVERIFY2(host->viewIds().indexOf(host->currentViewId()) >= 0, name);
        }
        w.findChild<QAction*>(QStringLiteral("actionShowRoleQueue"))->trigger();
        QCOMPARE(host->currentViewId(), QString("queue"));
        const auto defects = namingDefects(host);
        for (const auto& x : defects) qWarning() << x.rule << x.path << x.name << x.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(song->store().read().value()->events(1000000).value().size(), before);  // viewing writes nothing

        // View menu access keys are unique, in the View menu and in View > Roles; no label says "agent".
        QMenu* view = nullptr;
        for (QAction* a : w.menuBar()->actions())
            if (a->text().remove('&') == QStringLiteral("View")) view = a->menu();
        QVERIFY(view);
        auto unique = [](QMenu* m) {
            QSet<QChar> seen;
            for (QAction* a : m->actions()) {
                if (a->isSeparator() || !a->isVisible()) continue;
                const QChar k = accessKey(a->text());
                if (k.isNull()) continue;
                if (seen.contains(k)) return false;
                seen.insert(k);
            }
            return true;
        };
        QVERIFY(unique(view));
        QMenu* roles = w.findChild<QMenu*>(QStringLiteral("menuRoles"));
        QVERIFY(roles && unique(roles));
        for (QAction* a : roles->actions()) QVERIFY(!a->text().contains("agent", Qt::CaseInsensitive));
        for (int i = 0; i < host->tabs()->count(); ++i) QVERIFY(!host->tabs()->tabText(i).contains("agent", Qt::CaseInsensitive));
        QVERIFY(!dock->windowTitle().contains("agent", Qt::CaseInsensitive));
    }

    void taskStripUnderArrangeTimeline() {
        QTemporaryDir d;
        MainWindow w(opts(d, QStringLiteral("studio2"), d.filePath("song.mgworkspace")));
        auto* page = w.findChild<QWidget*>(QStringLiteral("arrangePage"));
        QVERIFY(page);
        auto* strip = page->findChild<TaskEventStrip*>();
        QVERIFY(strip);
        auto* timeline = page->findChild<ArrangementTimelineView*>();
        QVERIFY(timeline);
        // The strip sits directly under the timeline in the page layout.
        auto* lay = page->layout();
        QVERIFY(lay && lay->indexOf(strip) == lay->indexOf(timeline) + 1);
        QVERIFY(strip->focusPolicy() != Qt::NoFocus);
        QVERIFY(!strip->accessibleName().contains("agent", Qt::CaseInsensitive));
    }

    void classicShellHasNoRolesDock() {
        QTemporaryDir d;
        MainWindow w(opts(d, QStringLiteral("classic")));
        QVERIFY(!w.findChild<QDockWidget*>(QStringLiteral("dockRoles")));
        QVERIFY(!w.findChild<QAction*>(QStringLiteral("actionShowRoleFilters")));
    }
};

MG_QTEST_MAIN(test_role_views_dock, TestRoleViewsDock)
#include "test_role_views_dock.moc"
