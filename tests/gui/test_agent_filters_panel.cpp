// MG-477 agent filters panel (offscreen): spoken names on every control; choices read "label (count)"; choosing a value
// with Space (keyboard only) shows exactly the number of rows its count promised and the summary sentence always equals
// the row count; Tab reaches the next facet; Alt+L clears every filter; Refresh keeps selections; rows are text (state
// in words, provider in words), nothing depends on colour; filtering writes nothing.
#include "mg_test_main.h"
#include <QApplication>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "agent_filters_panel.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_assignment.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
int countIn(const QString& choice) {
    const auto m = QRegularExpression("\\((\\d+)\\)$").match(choice);
    return m.hasMatch() ? m.captured(1).toInt() : -1;
}
// Moves the current row of a list with the Down key until its text starts with `prefix`.
bool focusChoice(QListWidget* list, const QString& prefix) {
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Home);
    for (int i = 0; i < list->count(); ++i) {
        if (list->currentItem() && list->currentItem()->text().startsWith(prefix)) return true;
        QTest::keyClick(list, Qt::Key_Down);
    }
    return list->currentItem() && list->currentItem()->text().startsWith(prefix);
}
}  // namespace

class TestAgentFiltersPanel : public QObject {
    Q_OBJECT
private slots:
    void filterByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "filters", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        QVERIFY(song.createBranch("collab-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        QVERIFY(mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "collab-draft").ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", TaskState::Failed, TaskActor::systemActor()).ok());
        // T013: one task on a provider profile that is not configured on this computer.
        {
            const auto v = sessions.load(sid).take();
            const auto* t = v.task("bass@s01");
            TaskAssignment a = t->assignment;
            a.providerProfile = "pp_00000000deadbeef";
            QVERIFY(AssignmentService(store, ids).reassign(t->record.id, t->assignmentVersion, a, TaskActor::user(), "test").ok());
        }
        const std::size_t before = events(store);

        ai::ProviderProfileRegistry reg;
        AgentFiltersPanel panel(sessions, &reg);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QCOMPARE(panel.totalCount(), 32);
        QCOMPARE(panel.visibleCount(), 32);
        QCOMPARE(panel.summaryText(), QString("Showing 32 of 32 tasks"));
        auto* summary = panel.findChild<QLabel*>("agentFiltersSummary");
        QVERIFY(summary && summary->accessibleName().contains("Showing 32 of 32 tasks"));
        QVERIFY(panel.rowTexts().join("\n").contains("failed"));

        // Role "Bass specialist" with Space.
        auto* roles = panel.facetList(AgentFacet::Role);
        const QString bassTitle = QString::fromStdString(findRoleProfile("bass_specialist")->title);
        QVERIFY(focusChoice(roles, bassTitle));
        const int promised = countIn(roles->currentItem()->text());
        QCOMPARE(promised, 6);
        QTest::keyClick(roles, Qt::Key_Space);
        QCOMPARE(panel.visibleCount(), promised);
        QCOMPARE(panel.summaryText(), QString("Showing 6 of 32 tasks"));
        QVERIFY(roles->currentItem()->checkState() == Qt::Checked);
        QVERIFY(panel.choiceTexts(AgentFacet::Role).filter(bassTitle).front().contains("selected"));

        // Tab moves to the section list; every promised count matches what choosing that value alone shows.
        QTest::keyClick(roles, Qt::Key_Tab);
        auto* sections = panel.facetList(AgentFacet::Section);
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget*>(sections));
        QVERIFY(focusChoice(sections, "verse"));
        const int verse = countIn(sections->currentItem()->text());
        QCOMPARE(verse, 2);
        QTest::keyClick(sections, Qt::Key_Space);
        QCOMPARE(panel.visibleCount(), verse);
        QCOMPARE(panel.summaryText(), QString("Showing %1 of 32 tasks").arg(verse));
        for (const auto& row : panel.rowTexts()) QVERIFY(row.contains("verse bars 5-12") && row.contains(bassTitle));

        // No match: zero rows, the summary says how to recover.
        QVERIFY(focusChoice(panel.facetList(AgentFacet::Status), "failed"));
        QTest::keyClick(panel.facetList(AgentFacet::Status), Qt::Key_Space);
        QCOMPARE(panel.visibleCount(), 0);
        QVERIFY(panel.summaryText().contains("clear the filters"));

        // Refresh keeps selections; Alt+L clears everything.
        panel.findChild<QPushButton*>("agentFiltersRefresh")->click();
        QCOMPARE(panel.visibleCount(), 0);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_L, Qt::AltModifier);
        QCOMPARE(panel.visibleCount(), 32);
        QVERIFY(panel.filter().empty());
        for (int i = 0; i < roles->count(); ++i) QVERIFY(roles->item(i)->checkState() == Qt::Unchecked);

        // Rows and choices carry text for every state and provider; nothing was written.
        QVERIFY(panel.choiceTexts(AgentFacet::Provider).front().startsWith("Offline (native algorithms)"));
        QVERIFY(panel.choiceTexts(AgentFacet::Status).join("|").contains("queued"));
        QVERIFY(panel.choiceTexts(AgentFacet::Provider).join("|").contains("profile pp_00000000deadbeef (not configured on this computer) (1)"));
        QVERIFY(panel.toggleChoice(AgentFacet::Provider, "pp_00000000deadbeef"));
        QCOMPARE(panel.visibleCount(), 1);
        QVERIFY(panel.findChild<QTreeWidget*>("agentFiltersResults")->topLevelItem(0)->text(5).contains("not configured on this computer"));
        QCOMPARE(events(store), before);
    }
};

MG_QTEST_MAIN(test_agent_filters_panel, TestAgentFiltersPanel)
#include "test_agent_filters_panel.moc"
