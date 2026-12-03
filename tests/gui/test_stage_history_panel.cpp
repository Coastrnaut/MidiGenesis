// MG-476 stage history panel (offscreen): spoken names; seven stage rows with status words (completed, current, not
// reached) and recorded UTC times; timeline rows equal the recorded entries; reopening shows the same text; viewing
// stores nothing; an unknown session is reported.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QtTest>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "stage_history_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestStageHistoryPanel : public QObject {
    Q_OBJECT
private slots:
    void showHistory() {
        auto counter = std::make_shared<std::int64_t>(1700000000000);
        auto clock = [counter] {
            *counter += 1000;
            return ws::UtcTime{*counter};
        };
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "history", ids, clock).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, clock);
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        QVERIFY(song.checkpoint("main", ws::CheckpointReason::Manual, std::nullopt, ws::Actor::user()).ok());
        QVERIFY(sessions.setStage(sid, DurableSessionStage::Foundation, TaskActor::systemActor()).ok());

        StageHistoryPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.stageRows(), 7);
        QCOMPARE(panel.stageCell(0, 1), QString("completed"));
        QCOMPARE(panel.stageCell(1, 1), QString("current"));
        QCOMPARE(panel.stageCell(2, 1), QString("not reached"));
        const auto h = buildStageHistory(song, sessions, sid).take();
        QCOMPARE(panel.stageCell(0, 3), QString::fromStdString(ws::formatUtc(h.stages[0].completed->at)));
        QCOMPARE(panel.timelineRows(), static_cast<int>(h.entries.size()));
        QCOMPARE(panel.timelineRows(), 3);
        QCOMPARE(panel.timelineCell(1, 1), QString("checkpoint"));
        QCOMPARE(panel.timelineCell(0, 0), QString::fromStdString(ws::formatUtc(h.entries[0].at)));
        const QString first = panel.historyText();
        QVERIFY(!first.isEmpty());
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids);
        StageHistoryPanel panel2(reopened, again);
        QVERIFY(panel2.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(panel2.historyText(), first);
        QVERIFY(!panel.showSession("ses_missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
        QCOMPARE(panel.stageRows(), 0);
    }
};

MG_QTEST_MAIN(test_stage_history_panel, TestStageHistoryPanel)
#include "test_stage_history_panel.moc"
