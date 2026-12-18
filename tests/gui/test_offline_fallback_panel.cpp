// MG-462: offline fallback panel (offscreen) over a real SQLite song workspace. A failed remote task and a paused remote
// task are listed as text rows (blocked rows say so in text); "Not now" writes nothing; "Continue offline" acts only on
// the selected row, by keyboard; the status line states the outcome; every control has an accessible name and is in
// the tab order; the choice survives closing and reopening the workspace file and no ledger attempt is created
// (nothing sent). Automated offscreen checks only: not a screen-reader walkthrough and not user research.
#include "mg_test_main.h"
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/provider_pause.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "offline_fallback_panel.h"
#include "provider_handoff_dialog.h"

using namespace mg;
using namespace mg::ws;
using namespace mg::orch;
using mg::gui::OfflineFallbackPanel;

namespace {

constexpr const char* kProfileA = "pp_00112233aabbccdd";
constexpr const char* kProfileC = "pp_aaaabbbbccccdddd";

std::size_t eventCount(WorkspaceStore& s) { return std::move(s.read()).take()->events(100000).value().size(); }
std::size_t ledgerAttempts(WorkspaceStore& s) {
    auto rd = std::move(s.read()).take();
    auto b = rd->sessionBudget("panel-song").value();
    return b ? rd->providerAttempts(b->id).value().size() : 0;
}

bool setProfile(AssignmentService& a, const TaskId& task, const std::string& profile) {
    auto cur = a.current(task);
    if (!cur.ok()) return false;
    TaskAssignment next = cur.value().assignment;
    next.providerProfile = profile;
    return a.reassign(task, cur.value().version, next, TaskActor::user(), "fixture").ok();
}

// The next widget Tab reaches: the focus chain without children that do not take Tab focus.
QWidget* nextTabStop(QWidget* w) {
    for (QWidget* n = w->nextInFocusChain(); n && n != w; n = n->nextInFocusChain())
        if ((n->focusPolicy() & Qt::TabFocus) && n->isVisibleTo(w->window())) return n;
    return nullptr;
}

}  // namespace

class TestOfflineFallbackPanel : public QObject {
    Q_OBJECT
private slots:
    void listChooseAndReopen();
    void noWorkspace();
    void handoffFromNotice();  // MG-1289
};

void TestOfflineFallbackPanel::listChooseAndReopen() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string path = (dir.path() + "/workspace.sqlite").toStdString();
    TaskId harmony, r3;
    {
        auto opened = SqliteWorkspaceStore::open(path);
        QVERIFY(opened.ok());
        auto& store = *opened.value();
        IdGenerator ids;
        auto song = WorkspaceService::create(store, "panel", ids).take();
        auto person = DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        QVERIFY(song.createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        AssignmentService assignments(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, SessionMode::Collaborative, "draft-1").take();
        harmony = mgtest::taskId(sessions, sid, "harmony@song");
        r3 = mgtest::taskId(sessions, sid, "rhythm@s03");
        QVERIFY(setProfile(assignments, harmony, kProfileA));
        QVERIFY(setProfile(assignments, r3, kProfileC));
        const auto sys = TaskActor::systemActor();
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(mgtest::moveTask(sessions, sid, "form@song", to, sys).ok());
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Failed}) QVERIFY(mgtest::moveTask(sessions, sid, "harmony@song", to, sys).ok());
        ProviderBudgetLedger ledger(store, ids);
        QVERIFY(ledger.openSession("panel-song", BudgetLimitValues{}).ok());
        ReservationRequest rq;
        rq.sessionLabel = "panel-song";
        rq.role = "rhythm_specialist";
        rq.providerProfile = kProfileC;
        rq.model = "m";
        rq.inputTokens = rq.outputTokens = 10;
        auto pa = ledger.reserve(rq);
        QVERIFY(pa.ok());
        QVERIFY(ledger.markDispatched(pa->id).ok());
        QVERIFY(ledger.settle(pa->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.529"}).ok());
        const auto overloaded = ai::makeFailure(ai::FailureKind::Overloaded, "http.529", "overloaded", 529, -1);
        QVERIFY(ProviderPauseLog(store, ids).record(pa->id, ai::decideFailover(overloaded, false), overloaded).ok());
    }

    auto reopened = SqliteWorkspaceStore::open(path);
    QVERIFY(reopened.ok());
    WorkspaceStore* store = reopened.value().get();
    OfflineFallbackPanel panel([&store] { return store; });
    panel.resize(640, 420);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QCOMPARE(panel.offerList()->count(), 2);
    for (int i = 0; i < panel.offerList()->count(); ++i) {
        const QString row = panel.offerList()->item(i)->text();
        QVERIFY2(row.contains("Task "), qPrintable(row));
        QVERIFY(!row.startsWith("Blocked:"));
    }
    QVERIFY(panel.offerList()->item(1)->text().contains("overloaded"));
    QVERIFY(panel.statusText().contains("2 item(s)"));
    panel.notNow();  // focus may make a row current; with no row current nothing can be chosen
    QVERIFY(!panel.continueButton()->isEnabled());

    // Accessible names and keyboard order.
    for (QWidget* w : std::initializer_list<QWidget*>{panel.offerList(), panel.continueButton(), panel.notNowButton(), panel.refreshButton()}) {
        QVERIFY(!w->accessibleName().isEmpty());
        QVERIFY(w->focusPolicy() & Qt::TabFocus);
    }
    QCOMPARE(nextTabStop(panel.offerList()), static_cast<QWidget*>(panel.continueButton()));
    QCOMPARE(nextTabStop(panel.continueButton()), static_cast<QWidget*>(panel.handoffButton()));  // MG-1289
    QCOMPARE(nextTabStop(panel.handoffButton()), static_cast<QWidget*>(panel.notNowButton()));
    QVERIFY(!panel.handoffButton()->accessibleName().isEmpty());

    // Keyboard: focus the list, select the first row, "Not now" writes nothing.
    const auto events0 = eventCount(*store);
    const auto attempts0 = ledgerAttempts(*store);
    panel.offerList()->setFocus();
    QTest::keyClick(panel.offerList(), Qt::Key_Down);
    if (panel.offerList()->currentRow() < 0) panel.offerList()->setCurrentRow(0);
    QCOMPARE(panel.offerList()->currentRow(), 0);
    QVERIFY(panel.detailsText().contains("Continue offline with native algorithms"));
    QVERIFY(panel.detailsText().contains("No request is sent"));
    QVERIFY(panel.continueButton()->isEnabled());
    QTest::keyClick(panel.notNowButton(), Qt::Key_Space);
    QVERIFY(panel.statusText().contains("nothing was changed"));
    QCOMPARE(panel.offerList()->currentRow(), -1);
    QCOMPARE(eventCount(*store), events0);

    // Choose the paused rhythm task by keyboard: one row only.
    panel.offerList()->setCurrentRow(1);
    QTest::keyClick(panel.continueButton(), Qt::Key_Space);
    QVERIFY2(panel.statusText().contains("offline provider"), qPrintable(panel.statusText()));
    QVERIFY(panel.statusText().contains("paused request(s) closed"));
    QCOMPARE(panel.offerList()->count(), 1);  // harmony remains, untouched
    QCOMPARE(ledgerAttempts(*store), attempts0);  // nothing was sent
    {
        AssignmentService a(*store);
        QCOMPARE(QString::fromStdString(a.current(r3).value().assignment.providerProfile), QStringLiteral("offline"));
        QCOMPARE(QString::fromStdString(a.current(harmony).value().assignment.providerProfile), QString(kProfileA));
    }

    // Close and reopen: the choice is durable; the remaining offer is still offered.
    panel.hide();
    store = nullptr;
    reopened.value().reset();
    auto again = SqliteWorkspaceStore::open(path);
    QVERIFY(again.ok());
    store = again.value().get();
    QCOMPARE(panel.refresh(), 1);
    AssignmentService a(*store);
    QCOMPARE(QString::fromStdString(a.current(r3).value().assignment.providerProfile), QStringLiteral("offline"));
    QVERIFY(ProviderPauseLog(*store).pending().value().empty());

    // Read-only workspace (another instance holds it): the offer is listed, the choice is refused, nothing is written.
    store = nullptr;
    again.value().reset();
    SqliteOptions ro;
    ro.readOnly = true;
    auto readOnly = SqliteWorkspaceStore::open(path, ro);
    QVERIFY(readOnly.ok());
    store = readOnly.value().get();
    QCOMPARE(panel.refresh(), 1);
    const auto eventsRo = eventCount(*store);
    panel.offerList()->setCurrentRow(0);
    QVERIFY(!panel.continueOffline());
    QVERIFY2(panel.statusText().contains("Not changed"), qPrintable(panel.statusText()));
    QVERIFY(panel.statusText().contains("read_only"));
    QCOMPARE(eventCount(*store), eventsRo);
    QCOMPARE(QString::fromStdString(AssignmentService(*store).current(harmony).value().assignment.providerProfile), QString(kProfileA));
}

void TestOfflineFallbackPanel::noWorkspace() {
    OfflineFallbackPanel panel([] { return static_cast<WorkspaceStore*>(nullptr); });
    QCOMPARE(panel.refresh(), 0);
    QVERIFY(panel.statusText().contains("No song workspace"));
    QVERIFY(!panel.continueOffline());
    QVERIFY(!panel.continueButton()->isEnabled());
}

// MG-1289: the notice reaches the MG-461 handoff. A failed provider task in a guided session; with the studio's kind of
// opener, "Hand off..." opens the dialog for that session (every role, offline first) and handing off moves the
// unfinished work offline; nothing is sent. Planted: the same panel without an opener (the service works, the dialog is
// unreachable): the action is disabled and says so, and opening refuses.
void TestOfflineFallbackPanel::handoffFromNotice() {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    auto song = WorkspaceService::create(store, "handoff-notice", ids).take();
    auto person = DocumentBridge::attach(song).take();
    QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    AssignmentService assignments(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, SessionMode::Guided, "main").take();
    const auto harmony = mgtest::taskId(sessions, sid, "harmony@song");
    QVERIFY(setProfile(assignments, harmony, kProfileA));
    const auto sys = TaskActor::systemActor();
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) QVERIFY(mgtest::moveTask(sessions, sid, "form@song", to, sys).ok());
    for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Failed}) QVERIFY(mgtest::moveTask(sessions, sid, "harmony@song", to, sys).ok());
    const auto attempts0 = ledgerAttempts(store);

    // Planted: no opener.
    {
        OfflineFallbackPanel unwired([&store]() -> WorkspaceStore* { return &store; });
        QCOMPARE(unwired.refresh(), 1);
        unwired.offerList()->setCurrentRow(0);
        QVERIFY(!unwired.hasHandoffOpener());
        QVERIFY(!unwired.handoffButton()->isEnabled());
        QVERIFY(unwired.handoffButton()->accessibleDescription().contains("not available here"));
        QVERIFY(!unwired.openHandoff());
        QVERIFY2(unwired.statusText().contains("The handoff is not available here; nothing was changed."), qPrintable(unwired.statusText()));
    }

    OfflineFallbackPanel panel([&store]() -> WorkspaceStore* { return &store; });
    mg::gui::ProviderHandoffDialog* dialog = nullptr;
    QString openedRole;
    panel.setHandoffOpener([&](const SessionId& session, const QString& role) {
        dialog = mg::gui::openOfflineHandoff(song, sessions, session, &panel);
        openedRole = role;
        return true;
    });
    QCOMPARE(panel.refresh(), 1);
    QVERIFY(!panel.handoffButton()->isEnabled());  // nothing selected yet
    panel.offerList()->setCurrentRow(0);
    QVERIFY(panel.handoffButton()->isEnabled());
    QTest::keyClick(panel.handoffButton(), Qt::Key_Space);
    QVERIFY(dialog != nullptr);
    QVERIFY(panel.statusText().contains("Handoff opened"));
    const auto preview = dialog->preview();
    QVERIFY(preview.has_value());
    QVERIFY(preview->target.offline());
    QVERIFY(!preview->consentRequired);
    QVERIFY(preview->switching >= 1);
    bool doneKept = false, failedMoves = false;
    for (const auto& t : preview->tasks) {
        if (t.key == "form@song") doneKept = t.action == HandoffAction::KeepDone;
        if (t.key == "harmony@song") failedMoves = t.action == HandoffAction::Switch;
    }
    QVERIFY(doneKept && failedMoves);
    QVERIFY2(dialog->handOff(), qPrintable(dialog->statusText()));
    QCOMPARE(QString::fromStdString(assignments.current(harmony).value().assignment.providerProfile), QStringLiteral("offline"));
    QCOMPARE(ledgerAttempts(store), attempts0);  // nothing sent
    QCOMPARE(panel.refresh(), 0);                // the notice is cleared: no provider work left to fall back from
    dialog->close();
}

MG_QTEST_MAIN(test_offline_fallback_panel, TestOfflineFallbackPanel)
#include "test_offline_fallback_panel.moc"
