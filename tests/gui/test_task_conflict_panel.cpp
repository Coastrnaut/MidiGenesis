// MG-474 task conflict panel (offscreen): spoken names; overlap and conflict rows; exactly five action buttons (compare,
// rebase A/B, reject A/B) and no merge button; buttons disabled until a conflict is selected; Compare by keyboard shows
// the exact differences and stores nothing; Reject A records the person's decision and the conflict disappears.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "task_conflict_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestTaskConflictPanel : public QObject {
    Q_OBJECT
private slots:
    void listAndResolve() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "conflicts", ids).take();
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
        for (const char* k : {"bass@s02", "rhythm@s02"})
            for (TaskState s : {TaskState::Ready, TaskState::Running}) QVERIFY(mgtest::moveTask(sessions, sid, k, s, TaskActor::systemActor(), gated).ok());
        QVERIFY(mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 43).ok());
        QVERIFY(mgtest::produceCandidate(song, sessions, sid, "rhythm@s02", "main", 47).ok());
        for (const char* k : {"bass@s02", "rhythm@s02"})
            QVERIFY(mgtest::moveTask(sessions, sid, k, TaskState::WaitingApproval, TaskActor::systemActor(), gated).ok());

        TaskConflictPanel panel(song, sessions, ids);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.showSession(QString::fromStdString(sid.str())));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.overlapRows(), 9);
        QCOMPARE(panel.conflictRows(), 1);
        QVERIFY(panel.conflictCell(0, 2).contains("Bass@5"));
        const auto buttons = panel.findChildren<QPushButton*>();
        QCOMPARE(buttons.size(), 5);
        for (auto* b : buttons) {
            QVERIFY(!b->text().contains("erge", Qt::CaseInsensitive));
            QVERIFY(!b->isEnabled());
        }
        QVERIFY(panel.selectConflict(0));
        auto* compare = panel.findChild<QPushButton*>("taskConflictCompare");
        QVERIFY(compare && compare->isEnabled());
        const std::size_t before = store.read().value()->events(100000).value().size();
        compare->setFocus();
        QTest::keyClick(compare, Qt::Key_Space);
        QVERIFY(panel.resultText().contains("only A"));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);
        QVERIFY(panel.rejectSelected(true, "keep the other idea"));
        QVERIFY(panel.resultText().contains("rejected"));
        QCOMPARE(panel.conflictRows(), 0);
        QVERIFY(!panel.viewText().isEmpty());
        QVERIFY(!panel.showSession("ses_missing"));
        QVERIFY(panel.statusText().contains("could not be read"));
    }
};

MG_QTEST_MAIN(test_task_conflict_panel, TestTaskConflictPanel)
#include "test_task_conflict_panel.moc"
