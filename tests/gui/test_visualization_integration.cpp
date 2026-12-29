// MG-481 visualization integration (offscreen, real SQLite workspace file): the seeded scenario of
// visualization_fixture.h is written to a project file, the store is closed and the file reopened by a new store
// instance (restart rule applied, nothing sent), and every merged agent view is built over the reopened workspace:
// filters (MG-477), queue (MG-478), role settings (MG-479), reviewer dashboard (MG-480), findings (MG-472), handoffs
// (MG-473), conflicts (MG-474), result summaries (MG-475) and stage history (MG-476). Each task appears once with its
// stored state, only stored candidates appear, the recorded conflict appears, and building the views writes nothing.
// MG-467..471 views are not merged at integration time (divergence note in the evidence).
#include "mg_test_main.h"
#include <QAbstractItemView>
#include <QApplication>
#include <QLabel>
#include <QProgressBar>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../core_standalone/visualization_fixture.h"
#include "agent_filters_panel.h"
#include "agent_findings_panel.h"
#include "agent_handoff_panel.h"
#include "midigenesis/orchestration/result_summaries.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "queue_controls_panel.h"
#include "result_summary_panel.h"
#include "reviewer_dashboard_panel.h"
#include "role_config_panel.h"
#include "stage_history_panel.h"
#include "task_conflict_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
std::unique_ptr<ws::SqliteWorkspaceStore> openFile(const std::string& path) {
    auto s = ws::SqliteWorkspaceStore::open(path);
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    return std::move(s).take();
}
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(1000000).value().size(); }
}  // namespace

class TestVisualizationIntegration : public QObject {
    Q_OBJECT
private slots:
    void viewsMapEveryTaskAfterReopening() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("viz.sqlite")).toUtf8().toStdString();
        ws::IdGenerator ids;
        ws::SessionId sid;
        std::vector<std::string> before;
        {
            auto store = openFile(path);
            const std::string err = mgviz::seed(*store, ids, sid);
            QVERIFY2(err.empty(), err.c_str());
            SessionService sessions(*store, ids);
            before = mgviz::history(*store, sessions, sid);
        }  // the store is closed: nothing of the first run stays in memory

        auto store = openFile(path);
        auto song = ws::WorkspaceService::open(*store, ids).take();
        SessionService sessions(*store, ids);
        QVERIFY(sessions.recoverAfterRestart(sid).ok());
        const auto after = mgviz::history(*store, sessions, sid);
        QCOMPARE(after.size(), before.size() + 3);  // two restart transitions and the session status record
        for (std::size_t i = 0; i < before.size(); ++i) QVERIFY(std::find(after.begin(), after.end(), before[i]) != after.end());
        const auto durable = mgviz::durableTasks(sessions, sid);
        QCOMPARE(durable.at("motif@song").first, TaskState::Uncertain);
        QCOMPARE(durable.at("rhythm@s02").first, TaskState::Interrupted);
        const std::size_t written = events(*store);
        const QString sidText = QString::fromStdString(sid.str());

        // MG-477 filters: every task once.
        AgentFiltersPanel filters(sessions);
        QCOMPARE(filters.totalCount(), static_cast<int>(durable.size()));
        QCOMPARE(filters.visibleCount(), static_cast<int>(durable.size()));
        const QString filterRows = filters.rowTexts().join("\n");
        for (const auto& [k, v] : durable) QCOMPARE(filterRows.count(QString::fromStdString(" - " + k + " - ")), 1);

        // MG-478 queue: every task once, states in words.
        QueueControlsPanel queue(*store, sessions, sid);
        QCOMPARE(queue.rowTexts().size(), static_cast<int>(durable.size()));
        QVERIFY(queue.rowTexts().join("\n").contains("motif@song - melody_specialist - whole song - uncertain"));

        // MG-479 role settings: the stored configuration is shown.
        ai::ProviderProfileRegistry reg;
        QVERIFY(reg.add(mgviz::localProfile()).ok());
        RoleConfigPanel roles(song, sessions, reg);
        QVERIFY(roles.selectRole("rhythm_specialist"));
        QVERIFY2(roles.statusText().contains("version 1"), qPrintable(roles.statusText()));

        // MG-480 reviewer dashboard: three sections; the skipped review is shown as cancelled, nothing invented.
        ReviewerDashboardPanel dashboard(song, sessions);
        QCOMPARE(dashboard.coverageTexts().size(), 3);
        for (const auto& row : dashboard.coverageTexts()) QVERIFY(row.contains("failed, cancelled or interrupted"));

        // MG-472 findings: none were recorded, none are shown.
        AgentFindingsPanel findings(song, sessions);
        QVERIFY(findings.showSession(sidText));
        QCOMPARE(findings.rowCount(), 0);

        // MG-473 handoffs: every task once.
        AgentHandoffPanel handoffs(song, sessions);
        QVERIFY(handoffs.showSession(sidText));
        QCOMPARE(handoffs.rowCount(), static_cast<int>(durable.size()));

        // MG-474 conflicts: the recorded conflict of bass@s02 is listed.
        TaskConflictPanel conflicts(song, sessions, ids);
        QVERIFY(conflicts.showSession(sidText));
        QVERIFY(conflicts.viewText().contains("bass@s02"));

        // MG-475 results: one line per stored candidate (4), all labelled as scripted.
        ResultSummaryPanel results(song, sessions);
        QVERIFY(results.showSession(sidText));
        const auto summary = buildResultSummary(song, sessions, sid).take();
        QCOMPARE(summary.lines.size(), std::size_t(4));
        QCOMPARE(results.rowCount(), static_cast<int>(summary.lines.size()));

        // MG-476 stage history: the seven stages.
        StageHistoryPanel stages(song, sessions);
        QVERIFY(stages.showSession(sidText));
        QCOMPARE(stages.stageRows(), 7);

        // FR-004: no view shows a percentage or a progress bar; the states are words.
        const auto cells = [](const QAbstractItemModel* m, const auto& self, const QModelIndex& parent) -> QString {
            QString all;
            for (int r = 0; r < m->rowCount(parent); ++r) {
                for (int c = 0; c < m->columnCount(parent); ++c) all += m->index(r, c, parent).data().toString() + QLatin1Char('\n');
                all += self(m, self, m->index(r, 0, parent));
            }
            return all;
        };
        for (QWidget* view : std::initializer_list<QWidget*>{&filters, &queue, &dashboard, &findings, &handoffs, &conflicts, &results, &stages}) {
            const char* name = view->metaObject()->className();
            QVERIFY2(view->findChildren<QProgressBar*>().isEmpty(), name);
            QString shown;
            for (const auto* l : view->findChildren<QLabel*>()) shown += l->text() + QLatin1Char('\n');
            for (const auto* v : view->findChildren<QAbstractItemView*>())
                if (v->model()) shown += cells(v->model(), cells, QModelIndex());
            QVERIFY2(!shown.trimmed().isEmpty(), name);
            QVERIFY2(!shown.contains(QLatin1Char('%')) && !shown.contains(QStringLiteral("percent"), Qt::CaseInsensitive), qPrintable(QLatin1String(name) + QStringLiteral(": ") + shown));
        }

        // Building and reading the views wrote nothing; nothing was sent anywhere.
        QCOMPARE(events(*store), written);
        QVERIFY(store->read().value()->attemptsForSession(sid).value().empty());
    }
};

MG_QTEST_MAIN(test_visualization_integration, TestVisualizationIntegration)
#include "test_visualization_integration.moc"
