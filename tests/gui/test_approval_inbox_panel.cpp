// MG-454 approval inbox panel (offscreen): spoken names; rows read as text (stage, kind, region, role, source, state)
// without relying on colour; Approve, Reject and Compare work from the keyboard (Alt mnemonics and Space) on the
// selected row; decisions are durable (a new panel over the same store shows the remaining items) and only the
// remaining items are listed; compare shows the patch differences and stores nothing.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "approval_inbox_panel.h"
#include "midigenesis/orchestration/guided_mode.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
}  // namespace

class TestApprovalInboxPanel : public QObject {
    Q_OBJECT
private slots:
    void decideAndCompareByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();

        ApprovalInboxPanel panel(song, sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));  // mnemonics (Alt+A, Alt+C) need the active window
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.itemCount(), 1);
        QVERIFY(panel.rowTexts().front().contains("Plan"));

        // Approve the plan with Alt+A.
        panel.findChild<QTreeWidget*>("approvalInboxList")->setFocus();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_A, Qt::AltModifier);
        QVERIFY2(panel.itemCount() == 0, qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("Approved"));

        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
        }
        QVERIFY(move("bass@s01", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(move("bass@s01", TaskState::Running, TaskActor::agent("bass_specialist")).ok());
        auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43);
        auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45);
        QVERIFY(a.ok() && b.ok());
        QVERIFY(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        panel.findChild<QPushButton*>("approvalInboxRefresh")->click();
        QCOMPARE(panel.itemCount(), 2);
        const auto rows = panel.rowTexts();
        QVERIFY(rows[0].contains("bass_specialist") && rows[0].contains("bars 1-4") && rows[0].contains("scripted test result (mock)"));

        // Compare with the other candidate (Alt+C): exact differences, nothing stored.
        const std::size_t before = events(store);
        QVERIFY(panel.selectRow(0));
        auto* with = panel.findChild<QComboBox*>("approvalInboxCompareWith");
        with->setCurrentIndex(1);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_C, Qt::AltModifier);
        QVERIFY(panel.compareText().contains("only A") && panel.compareText().contains("only B"));
        QCOMPARE(events(store), before);

        // Reject the second candidate with a reason, approve the first.
        QVERIFY(panel.selectRow(1));
        panel.findChild<QLineEdit*>("approvalInboxRationale")->setText("too high");
        auto* reject = panel.findChild<QPushButton*>("approvalInboxReject");
        reject->setFocus();
        QTest::keyClick(reject, Qt::Key_Space);
        QVERIFY(panel.statusText().contains("Rejected"));
        // Rejecting moved the task: nothing remains waiting.
        QCOMPARE(panel.itemCount(), 0);
        auto rd = store.read().take();
        auto ds = sessionDecisions(*rd, sid).take();
        QCOMPARE(ds.size(), std::size_t(2));
        QCOMPARE(ds.back().rationale, std::string("too high"));
        rd.reset();

        // A new panel over the same store (reopen) shows the same state.
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        ApprovalInboxPanel second(reopened, again);
        QCOMPARE(second.itemCount(), 0);
        QVERIFY(second.statusText().contains("Nothing is waiting"));
    }

    // Follow-up F4 (MG-555 journey): a refused approval keeps its reason visible after the list is read again (a
    // programmatic refresh), until the person acts (Refresh, another decision or a comparison).
    void refusalReasonStaysUntilThePersonActs() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ApprovalInboxPanel panel(song, sessions);
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // the plan
        const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(move(k, to, TaskActor::systemActor()).ok());
        for (const char* k : {"bass@s01", "bass@s02"}) {
            QVERIFY(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
            QVERIFY(move(k, TaskState::Running, TaskActor::systemActor()).ok());
            QVERIFY(mgtest::produceCandidate(song, sessions, sid, k, "main").ok());
            QVERIFY(move(k, TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        }
        panel.refresh();
        QCOMPARE(panel.itemCount(), 2);
        QVERIFY(panel.selectRow(0) && panel.approveSelected());  // main moves: the other candidate's base is stale
        QCOMPARE(panel.itemCount(), 1);
        QVERIFY(panel.selectRow(0));
        QVERIFY(!panel.approveSelected());
        const QString refused = panel.statusText();
        QVERIFY2(refused.startsWith("Not done:"), qPrintable(refused));
        QVERIFY2(refused.contains("waiting for your decision"), qPrintable(refused));  // the list was read again
        // A later read of the list (no person action) keeps the reason.
        panel.refresh();
        QVERIFY2(panel.statusText().startsWith("Not done:"), qPrintable(panel.statusText()));
        QVERIFY(!panel.lastRefusal().isEmpty());
        // The person presses Refresh: the reason is cleared and the list is read again.
        panel.findChild<QPushButton*>("approvalInboxRefresh")->click();
        QVERIFY(panel.lastRefusal().isEmpty());
        QVERIFY(!panel.statusText().startsWith("Not done:"));
        // The person rejects the stale candidate: that decision replaces the reason.
        QVERIFY(panel.selectRow(0) && !panel.approveSelected());
        QVERIFY(panel.rejectSelected());
        QVERIFY(panel.lastRefusal().isEmpty() && panel.statusText().contains("Rejected"));
    }
};

MG_QTEST_MAIN(test_approval_inbox_panel, TestApprovalInboxPanel)
#include "test_approval_inbox_panel.moc"
