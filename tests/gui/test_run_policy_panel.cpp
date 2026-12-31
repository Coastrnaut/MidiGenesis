// MG-458: milestone settings panel (offscreen) over a real SQLite project file. The permission statements shown before
// applying are the ones stored with the policy version and shown again after reopening in a new store instance; main
// sessions refuse collaborative/autonomous with the reason; suggested stage milestones are applied after plan approval;
// the status names tasks that keep their earlier policy (future tasks only); read-only projects disable changes; every
// control has an accessible name and description and a place in the tab order. Automated offscreen checks only.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_policy.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "run_policy_panel.h"

using namespace mg;
using namespace mg::ws;
using mg::gui::RunPolicyPanel;

namespace {

struct Project {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> song;
    std::optional<orch::SessionService> sessions;
    std::optional<orch::RunPolicyService> policy;
    bool open(const QString& path, bool create, bool readOnly = false) {
        SqliteOptions o;
        o.readOnly = readOnly;
        auto s = SqliteWorkspaceStore::open(path.toStdString(), o);
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto ws = create ? WorkspaceService::create(*store, "policy") : WorkspaceService::open(*store);
        if (!ws.ok()) return false;
        song.emplace(std::move(ws).take());
        sessions.emplace(*store);
        policy.emplace(*song, *sessions);
        return true;
    }
};

// MG-4854: from the `nth` event on that a write transaction stores, the disk refuses.
void refuseFromEvent(SqliteWorkspaceStore& store, int nth) {
    store.setStatementHookForTest([nth, seen = 0](const StatementInfo& s) mutable -> std::optional<Error> {
        if (s.phase != StatementPhase::Before || !QString::fromStdString(s.sql).startsWith("INSERT INTO events")) return std::nullopt;
        return ++seen >= nth ? std::optional<Error>(Error{"ws.store.full", "planted: the disk is full"}) : std::nullopt;
    });
}

}  // namespace

class TestRunPolicyPanel : public QObject {
    Q_OBJECT
private slots:
    void boundariesMilestonesFutureOnlyReopen() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        QStringList shown;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(p.song->createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "draft-1");
            QVERIFY(s.ok());
            sid = s.value();
            orch::GuidedMode g(*p.song, *p.sessions);
            QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());

            RunPolicyPanel panel(*p.policy);
            panel.setSession(sid, mgtest::modePlan());
            QVERIFY(panel.currentText().contains("not set by you yet"));
            panel.findChild<QRadioButton*>("policyCollaborative")->setChecked(true);
            panel.suggestMilestones();
            QCOMPARE(panel.findChild<QTableWidget*>("policyMilestones")->rowCount(), 4);
            shown = panel.statementTexts();
            QVERIFY(shown.size() >= 4);
            QVERIFY(shown.join("\n").contains("Allowed: Agents may stage validated changes on draft 'draft-1'"));
            QVERIFY(shown.join("\n").contains("Not allowed:"));
            QVERIFY(panel.apply());
            QVERIFY(panel.statusText().contains("Applied policy version 1"));
            QVERIFY(panel.currentText().contains("version 1"));
            QVERIFY(panel.apply());
            QVERIFY(panel.statusText().contains("Nothing changed"));

            // A running task keeps its policy when the person switches to autonomous.
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", orch::TaskState::Ready, orch::TaskActor::systemActor()).ok());
            QVERIFY(mgtest::moveTask(*p.sessions, sid, "form@song", orch::TaskState::Running, orch::TaskActor::systemActor()).ok());
            panel.setMode(SessionMode::Autonomous);
            panel.findChild<QSpinBox*>("policyMaxRequests")->setValue(12);
            QVERIFY(panel.statementTexts().join("\n").contains("at most 12 provider requests"));
            QVERIFY(panel.apply());
            QVERIFY(panel.statusText().contains("form@song (keeps version 1)"));
            shown = panel.statementTexts();
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        RunPolicyPanel panel(*p2.policy);
        panel.setSession(sid, mgtest::modePlan());
        QVERIFY(panel.currentText().contains("version 2"));
        QCOMPARE(panel.statementTexts(), shown);
        auto cur = p2.policy->current(sid);
        QVERIFY(cur.ok() && cur->version == 2 && cur->policy.limits.maxRequests == 12);
    }

    // MG-4854: a change that fails at any step leaves mode, milestones and policy as they were, also after reopening.
    void failedChangeChangesNothing_data() {
        QTest::addColumn<bool>("milestones");
        QTest::addColumn<int>("event");
        QTest::newRow("autonomous, policy record") << false << 2;
        QTest::newRow("collaborative, milestones") << true << 2;
        QTest::newRow("collaborative, policy record") << true << 3;
    }

    void failedChangeChangesNothing() {
        QFETCH(bool, milestones);
        QFETCH(int, event);
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            QVERIFY(p.song->createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "draft-1");
            QVERIFY(s.ok());
            sid = s.value();
            if (milestones) {
                orch::GuidedMode g(*p.song, *p.sessions);
                QVERIFY(g.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
            }
            RunPolicyPanel panel(*p.policy);
            panel.setSession(sid, mgtest::modePlan());
            panel.setMode(milestones ? SessionMode::Collaborative : SessionMode::Autonomous);
            if (milestones) panel.suggestMilestones();
            refuseFromEvent(*p.store, event);
            QVERIFY(!panel.apply());
            p.store->setStatementHookForTest({});
            QVERIFY2(panel.statusText().startsWith("Not applied: "), qPrintable(panel.statusText()));
            QVERIFY2(panel.statusText().contains("planted: the disk is full"), qPrintable(panel.statusText()));
            QVERIFY(panel.currentText().contains("not set by you yet"));
        }
        Project p2;
        QVERIFY(p2.open(path, false));
        QVERIFY(p2.sessions->load(sid).value().record.mode == SessionMode::Guided);
        QVERIFY(p2.policy->history(sid).value().empty());
        auto reader = p2.store->read();
        QVERIFY(reader.ok());
        const auto events = reader.value()->eventsFor(sid.str());
        QVERIFY(events.ok());
        for (const auto& e : events.value()) {
            QVERIFY(e.kind != "session.mode");
            QVERIFY(e.kind != orch::kMilestonesEvent);
        }
        reader.value().reset();
        if (milestones) return;
        auto inbox = orch::buildApprovalInbox(*p2.song, *p2.sessions);
        QVERIFY(inbox.ok());
        const auto plan = [](const orch::InboxItem& i) { return i.kind == orch::InboxItemKind::Plan; };
        QVERIFY(std::any_of(inbox->items.begin(), inbox->items.end(), plan));
    }

    // MG-4854: the reason stays although the panel can't read the policy again.
    void reasonStaysAfterTheRefresh() {
        QTemporaryDir dir;
        Project p;
        QVERIFY(p.open(dir.filePath("song.sqlite3"), true));
        auto person = DocumentBridge::attach(*p.song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
        QVERIFY(s.ok());
        RunPolicyPanel panel(*p.policy);
        panel.setSession(s.value(), mgtest::modePlan());
        QVERIFY(p.store->closeCompacted().ok());
        QVERIFY(!panel.apply());
        QVERIFY2(panel.statusText().startsWith("Not applied: "), qPrintable(panel.statusText()));
    }

    void mainRefusalReadOnlyAndNames() {
        QTemporaryDir dir;
        const QString path = dir.filePath("song.sqlite3");
        SessionId sid;
        {
            Project p;
            QVERIFY(p.open(path, true));
            auto person = DocumentBridge::attach(*p.song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            auto s = mgtest::createModeSession(*p.sessions, SessionMode::Guided, "main");
            QVERIFY(s.ok());
            sid = s.value();
            RunPolicyPanel panel(*p.policy);
            panel.setSession(sid, mgtest::modePlan());
            panel.setMode(SessionMode::Autonomous);
            QVERIFY(panel.statementTexts().join("\n").contains("Not available"));
            QVERIFY(!panel.apply());
            QVERIFY(panel.statusText().contains("guided"));
            QVERIFY(p.policy->history(sid).value().empty());
        }
        Project ro;
        QVERIFY(ro.open(path, false, true));
        RunPolicyPanel panel(*ro.policy);
        panel.setReadOnly(true, "another window has this project open");
        panel.setSession(sid, mgtest::modePlan());
        QVERIFY(!panel.findChild<QPushButton*>("policyApply")->isEnabled());
        QVERIFY(panel.statusText().contains("another window"));
        QVERIFY(!panel.apply());

        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const char* names[] = {"policyGuided", "policyCollaborative", "policyAutonomous", "policyMilestones", "policySuggestMilestones",
                               "policyMaxRequests", "policyMaxMinutes", "policyMaxCost", "policyAcceptance", "policyBoundaries", "policyApply"};
        for (const char* n : names) {
            auto* w = panel.findChild<QWidget*>(n);
            QVERIFY2(w, n);
            QVERIFY2(!w->accessibleName().isEmpty() && !w->accessibleDescription().isEmpty(), n);
            QVERIFY2(w->focusPolicy() & Qt::TabFocus, n);
        }
        QVERIFY(!panel.findChild<QLabel*>("policyCurrent")->accessibleName().isEmpty());
    }
};

MG_QTEST_MAIN(test_run_policy_panel, TestRunPolicyPanel)
#include "test_run_policy_panel.moc"
