// MG-469 progress map panel (offscreen): legacy mode shows the song's tracks x sections all "not started" and says why;
// on a real SQLite song workspace with a stored session the grid has one row per track and one column per section, a
// running task's cell says running with exact counts and no percent, arrow keys move between cells, selecting a cell
// lists the stored task ids, every control is named and reading writes nothing.
#include "mg_test_main.h"
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "progress_map_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}, {"chorus", "chorus", 4, 4, 0.5, 0.5, false}};
    for (const char* name : {"Bass", "Drums"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.notes.push_back({c.allocateId(), 0, 480, 40, 80});
        c.tracks.push_back(t);
    }
    return c;
}
}  // namespace

class TestProgressMapPanel : public QObject {
    Q_OBJECT
private slots:
    void legacyAllNotStarted() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        ProgressMapPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.columnCount(), 2);
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 2; ++c) QVERIFY(panel.cellText(r, c).contains("not started"));
        QVERIFY(panel.statusText().contains("recorded only in a song workspace"));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
    }

    void attachedSessionStatuses() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song();
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        orch::SessionService sessions(svc->store());
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto s = sessions.create(cfg, orch::planSongDag({{"verse", 1, 4}, {"chorus", 5, 8}}).value(), orch::TaskActor::user());
        QVERIFY(s.ok());
        const auto form = s.value().task("form@song")->record.id;
        const auto sys = orch::TaskActor::systemActor();
        QVERIFY(sessions.transition(form, orch::TaskState::Queued, 0, orch::TaskState::Ready, sys, "").ok());
        QVERIFY(sessions.transition(form, orch::TaskState::Ready, 1, orch::TaskState::Running, sys, "").ok());

        ProgressMapPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.sessionCount(), 1);
        QCOMPARE(panel.rowCount(), 2);
        QCOMPARE(panel.columnCount(), 2);
        // form@song (whole song, all tracks) is running: every cell running, with the other tasks queued.
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 2; ++c) {
                QVERIFY(panel.cellText(r, c).contains("running (1 running"));
                QVERIFY(!panel.cellText(r, c).contains('%'));
                QVERIFY(panel.cellText(r, c).startsWith(QString::fromUtf8(orch::vizCue("running").symbol.data())));
                QVERIFY(panel.cellAccessibleText(r, c).contains("form@song running"));
            }
        QCOMPARE(panel.cellColor(0, 0), QColor(QString::fromStdString(*orch::vizThemeColor("light", orch::vizCue("running").colorToken))));
        const QStringList ids = panel.selectCell(1, 1);
        QVERIFY(ids.contains("task:" + QString::fromStdString(form.str())));
        QVERIFY(panel.detailLines().join('\n').contains("form@song"));

        // Arrow keys move between cells (grid keyboard pattern).
        auto* grid = panel.findChild<QTableWidget*>("progressMapGrid");
        QVERIFY(grid);
        grid->setFocus();
        grid->setCurrentCell(0, 0);
        QTest::keyClick(grid, Qt::Key_Right);
        QCOMPARE(grid->currentColumn(), 1);
        QTest::keyClick(grid, Qt::Key_Down);
        QCOMPARE(grid->currentRow(), 1);

        const auto seq = svc->store().read().value()->maxSequence().value();
        panel.refresh();
        QCOMPARE(svc->store().read().value()->maxSequence().value(), seq);
        QVERIFY(namingDefects(&panel).isEmpty());
    }
};

MG_QTEST_MAIN(test_progress_map_panel, TestProgressMapPanel)
#include "test_progress_map_panel.moc"
