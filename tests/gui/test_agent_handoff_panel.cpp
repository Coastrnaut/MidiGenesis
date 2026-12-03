// MG-473 agent handoff panel (offscreen): spoken names; one row per task in queue order; the stale column says "stale"
// and "behind the branch" in words; selecting a task by key or by keyboard shows its inputs, hand-offs, outputs, edges
// and traces; a recorded summary appears under its heading; viewing stores nothing; an unknown session is reported.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "agent_handoff_panel.h"
#include "midigenesis/orchestration/proposal_detail.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestAgentHandoffPanel : public QObject {
    Q_OBJECT
private slots:
    void showAndSelect() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "handoff", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto cand = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main").take();
        QVERIFY(recordCandidateRationale(song, ids, CandidateRationale{cand.recordHash, RationaleSource::Result, "Adds a passing tone.", {}}, ws::UtcTime{1700000500000})
                    .ok());
        // Move main so every task's base is behind the branch, and label one task stale.
        auto edited = song.snapshot("main").take().envelope.score;
        edited.tracks[0].notes[0].velocity = 70;
        QVERIFY(person.edit(edited, "manual edit").ok());
        const auto head = song.snapshot("main").take();
        const ws::TaskId rhythm = sessions.load(sid).take().task("rhythm@s01")->record.id;
        InvalidationReport rep;
        InvalidationVerdict vd;
        vd.subject.task = rhythm;
        vd.stale = true;
        vd.reasons = {{"notes", "Bass@1"}};
        rep.verdicts.push_back(vd);
        QCOMPARE(recordStaleLabels(store, ids, head.revision.id, rep, ws::UtcTime{1700000800000}).value(), std::size_t{1});

        AgentHandoffPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        const auto view = sessions.load(sid).take();
        QCOMPARE(panel.rowCount(), static_cast<int>(view.tasks.size()));
        QCOMPARE(panel.cellText(0, 0), QString::fromStdString(view.tasks[0].key));
        int rhythmRow = -1, bassRow = -1;
        for (int r = 0; r < panel.rowCount(); ++r) {
            if (panel.cellText(r, 0) == "rhythm@s01") rhythmRow = r;
            if (panel.cellText(r, 0) == "bass@s02") bassRow = r;
        }
        QVERIFY(rhythmRow >= 0 && bassRow >= 0);
        QVERIFY(panel.cellText(rhythmRow, 5).contains("stale") && panel.cellText(rhythmRow, 5).contains("behind the branch"));
        QVERIFY(!panel.cellText(bassRow, 5).contains("stale") && panel.cellText(bassRow, 5).contains("behind the branch"));
        QVERIFY(panel.cellText(bassRow, 4).contains("1 candidate"));

        QVERIFY(panel.selectTask("bass@s02"));
        QVERIFY(panel.detailText().contains(QString::fromStdString(kRationaleHeading)));
        QVERIFY(panel.detailText().contains("Adds a passing tone."));
        QVERIFY(panel.detailText().contains("Upstream"));
        auto* table = panel.findChild<QTableWidget*>("agentHandoffTable");
        QVERIFY(table);
        table->setFocus();
        table->setCurrentCell(rhythmRow, 0);
        QTest::keyClick(table, Qt::Key_Down);
        QCOMPARE(table->currentRow(), rhythmRow + 1);
        QVERIFY(panel.detailText().contains(panel.cellText(rhythmRow + 1, 0)));
        QVERIFY(!panel.selectTask("nope@x"));
        QVERIFY(!panel.viewText().contains("chain of thought") && !panel.viewText().contains("thinking"));

        QVERIFY(!panel.showSession("ses_missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
        QCOMPARE(panel.rowCount(), 0);
    }
};

MG_QTEST_MAIN(test_agent_handoff_panel, TestAgentHandoffPanel)
#include "test_agent_handoff_panel.moc"
