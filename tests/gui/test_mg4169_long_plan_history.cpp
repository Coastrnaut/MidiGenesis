// MG-4169 a long workspace keeps every plan readable, the person's way (studio plan editor panel, offscreen).
// AC-1: plans saved and rejected through the panel stay listed, openable and editable after 100,001 other workspace
// records (planted fault: the old newest-100,000 read lists no plan and the save of plan A fails). AC-2: when the plan
// history cannot be read, the panel says so in its status line and lists no plan, and a save stores nothing (planted
// fault: refreshPlans returning without a word). AC-3: a small workspace lists what PlanEditor lists, unchanged.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QtTest>

#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"
#include "plan_editor_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::size_t allEvents(ws::WorkspaceStore& s) { return s.read().value()->events(1000000).value().size(); }
std::size_t sessionCount(ws::WorkspaceStore& s) { return s.read().value()->sessions().value().size(); }

// Opens a listed plan the way the person does: choosing its line in the plan selector.
bool choosePlan(PlanEditorPanel& panel, const QString& planId) {
    auto* plans = panel.findChild<QComboBox*>("planEditorPlans");
    for (int i = 0; i < plans->count(); ++i)
        if (plans->itemData(i).toString() == planId) {
            plans->setCurrentIndex(i);
            emit plans->activated(i);
            return panel.currentPlanId() == planId;
        }
    return false;
}

void pressSave(PlanEditorPanel& panel) {
    auto* save = panel.findChild<QPushButton*>("planEditorSave");
    save->setFocus();
    QTest::keyClick(save, Qt::Key_Space);
}
}  // namespace

class TestMg4169LongPlanHistory : public QObject {
    Q_OBJECT
private slots:
    void longWorkspaceKeepsPlans() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "long song").take();
        orch::SessionService sessions(store);
        QString planA, headA, planB;
        {
            PlanEditorPanel panel(song, &sessions);
            panel.show();
            QVERIFY(QTest::qWaitForWindowExposed(&panel));
            pressSave(panel);
            planA = panel.currentPlanId();
            QVERIFY(!planA.isEmpty());
            panel.findChild<QLineEdit*>("planEditorRejectReason")->setText("intro too short");
            QTest::mouseClick(panel.findChild<QPushButton*>("planEditorReject"), Qt::LeftButton);
            QVERIFY(panel.statusText().contains("rejected"));
            panel.newPlan();
            auto* name = panel.findChild<QLineEdit*>("planEditorName");
            name->clear();
            QTest::keyClicks(name, "Plan B");
            pressSave(panel);
            planB = panel.currentPlanId();
            QVERIFY(!planB.isEmpty() && planB != planA);
        }

        // 100,001 other records after the plans: half under the song's own subject, half with none.
        {
            auto tx = store.write().take();
            ws::IdGenerator ids;
            const std::string subject = song.info().id.str();
            for (int i = 0; i < 100001; ++i) {
                std::optional<std::string> s = (i % 2 == 0) ? std::optional<std::string>(subject) : std::nullopt;
                QVERIFY(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), "judge.pair.result", s, "{}",
                                                        ws::UtcTime{1800000000000 + i}})
                            .ok());
            }
            QVERIFY(tx->commit().ok());
        }

        // A new plan editor window lists both plans with their status.
        PlanEditorPanel panel(song, &sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const QStringList lines = panel.planLines();
        QCOMPARE(lines.size(), 3);  // the new-plan row plus A and B
        QVERIFY2(lines[1].contains("rejected") && lines[1].contains("1 revision"), qPrintable(lines.join("|")));
        QVERIFY2(lines[2].startsWith("Plan B") && lines[2].contains("draft"), qPrintable(lines.join("|")));

        // Plan A opens, is edited and saved: revision 2, a draft again.
        QVERIFY(choosePlan(panel, planA));
        headA = panel.headHash();
        auto* name = panel.findChild<QLineEdit*>("planEditorName");
        name->clear();
        QTest::keyClicks(name, "Plan A longer intro");
        pressSave(panel);
        QVERIFY2(panel.statusText().contains("saved revision 2"), qPrintable(panel.statusText()));
        QVERIFY(panel.headHash() != headA);
        QVERIFY(panel.planLines().join("|").contains("Plan A longer intro - draft, 2 revision(s)"));

        // Plan B: an alternative is created and started (one session, nothing sent).
        QVERIFY(choosePlan(panel, planB));
        panel.findChild<QLineEdit*>("planEditorAlternativeName")->setText("Plan C");
        QTest::mouseClick(panel.findChild<QPushButton*>("planEditorAlternative"), Qt::LeftButton);
        QVERIFY2(panel.statusText().contains("alternative"), qPrintable(panel.statusText()));
        QVERIFY(panel.currentPlanId() != planB);
        QVERIFY(panel.start(ws::SessionMode::Guided, "main"));
        QCOMPARE(sessionCount(store), std::size_t(1));
        QCOMPARE(panel.planLines().size(), 4);
    }

    void unreadableHistoryIsNamed() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "unreadable").take();
        orch::SessionService sessions(store);
        {
            PlanEditorPanel panel(song, &sessions);
            panel.show();
            QVERIFY(QTest::qWaitForWindowExposed(&panel));
            pressSave(panel);
            QVERIFY(!panel.currentPlanId().isEmpty());
        }
        store.failSubjectReadsForTest();
        const std::size_t before = allEvents(store);

        PlanEditorPanel panel(song, &sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY2(panel.statusText().startsWith("Not done:") && panel.statusText().contains("plan history"),
                 qPrintable(panel.statusText()));
        QCOMPARE(panel.planLines(), QStringList{"(new unsaved plan)"});

        // Saving a new plan is refused with the same reason, and nothing is stored.
        pressSave(panel);
        QVERIFY2(panel.statusText().startsWith("Not done:") && panel.statusText().contains("plan history"),
                 qPrintable(panel.statusText()));
        QVERIFY(panel.currentPlanId().isEmpty());
        QCOMPARE(allEvents(store), before);
        QCOMPARE(sessionCount(store), std::size_t(0));
    }

    void smallWorkspaceUnchanged() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "small").take();
        orch::SessionService sessions(store);
        PlanEditorPanel panel(song, &sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        pressSave(panel);
        const QString planA = panel.currentPlanId();
        panel.findChild<QLineEdit*>("planEditorRejectReason")->setText("too short");
        QTest::mouseClick(panel.findChild<QPushButton*>("planEditorReject"), Qt::LeftButton);
        panel.newPlan();
        auto* name = panel.findChild<QLineEdit*>("planEditorName");
        name->clear();
        QTest::keyClicks(name, "Second");
        pressSave(panel);

        // The panel shows exactly what the plan editor lists: names, statuses, revision counts, in creation order.
        orch::PlanEditor reader(song);
        auto listed = reader.list().take();
        QCOMPARE(listed.size(), std::size_t(2));
        QCOMPARE(QString::fromStdString(listed[0].id), planA);
        QVERIFY(listed[0].status == orch::PlanStatus::Rejected && listed[0].revisions.size() == 1 && listed[0].decisions.size() == 1);
        QVERIFY(listed[1].status == orch::PlanStatus::Draft && listed[1].name == "Second");
        QCOMPARE(QString::fromStdString(listed[1].headHash), panel.headHash());
        const QStringList lines = panel.planLines();
        QCOMPARE(lines.size(), 3);
        for (std::size_t i = 0; i < listed.size(); ++i) {
            QVERIFY(lines[int(i) + 1].startsWith(QString::fromStdString(listed[i].name)));
            QVERIFY(lines[int(i) + 1].contains(QString::fromStdString(std::string(orch::planStatusName(listed[i].status)))));
        }
        QVERIFY(QString::fromStdString(listed[0].headHash) == QString::fromStdString(reader.load(planA.toStdString()).take().record.headHash));
    }
};

MG_QTEST_MAIN(test_mg4169_long_plan_history, TestMg4169LongPlanHistory)
#include "test_mg4169_long_plan_history.moc"
