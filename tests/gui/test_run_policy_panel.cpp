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

#include "../core_standalone/session_mode_fixture.h"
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
