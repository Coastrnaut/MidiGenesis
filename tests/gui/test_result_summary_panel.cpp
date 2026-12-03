// MG-475 result summary panel (offscreen): spoken names; counts; one row per stored output with the outcome as a word
// and the recorded reason ("no reason recorded" when none); the artifact column names the stored record; viewing
// stores nothing; an unknown session is reported.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "result_summary_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestResultSummaryPanel : public QObject {
    Q_OBJECT
private slots:
    void showSummary() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "summaries", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ApprovalInboxActions inbox(song, sessions, ids, mgtest::StepClock{});
        QVERIFY(inbox.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "ok").ok());
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "fixture");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(mgtest::moveTask(sessions, sid, k, s, TaskActor::systemActor(), gated).ok());
        for (TaskState s : {TaskState::Ready, TaskState::Running}) QVERIFY(mgtest::moveTask(sessions, sid, "bass@s02", s, TaskActor::systemActor(), gated).ok());
        auto rejected = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main").take();
        auto waiting = mgtest::produceCandidate(song, sessions, sid, "rhythm@s03", "main").take();
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s02", TaskState::WaitingApproval, TaskActor::systemActor(), gated).ok());
        const InboxItem* item = nullptr;
        auto items = buildApprovalInbox(song, sessions).take().items;
        for (const auto& i : items)
            if (i.candidate == rejected.recordHash) item = &i;
        QVERIFY(item);
        QVERIFY(inbox.decide(*item, DecisionChoice::Reject, TaskActor::user(), "too busy").ok());

        ResultSummaryPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const std::size_t before = store.read().value()->events(100000).value().size();
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.rowCount(), 2);
        QVERIFY(panel.countsText().contains("1 rejected") && panel.countsText().contains("1 waiting"));
        int rejRow = panel.cellText(0, 2) == "rejected" ? 0 : 1;
        QCOMPARE(panel.cellText(rejRow, 2), QString("rejected"));
        QCOMPARE(panel.cellText(rejRow, 3), QString("too busy"));
        QCOMPARE(panel.cellText(1 - rejRow, 2), QString("waiting"));
        QCOMPARE(panel.cellText(1 - rejRow, 3), QString::fromStdString(kNoReasonRecorded));
        QVERIFY(panel.cellText(rejRow, 4).contains(QString::fromStdString(rejected.recordHash.substr(0, 12))));
        QVERIFY(panel.cellText(1 - rejRow, 4).contains(QString::fromStdString(waiting.recordHash.substr(0, 12))));
        QVERIFY(panel.summaryText().contains("too busy"));
        QVERIFY(!panel.summaryText().contains("chain of thought") && !panel.summaryText().contains("thinking"));
        QVERIFY(!panel.showSession("ses_missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
        QCOMPARE(panel.rowCount(), 0);
    }
};

MG_QTEST_MAIN(test_result_summary_panel, TestResultSummaryPanel)
#include "test_result_summary_panel.moc"
