// MG-452 plan editor panel (offscreen): every control has a spoken name and is reachable by Tab; typing stores nothing
// (no workspace event, version or session); Preview shows the section bar ranges, the estimate and the task list, and
// problems as text by field; Save, Reject (reason), Create alternative and Start work through the panel's own buttons
// and keys, an alternative leaves the source plan unchanged, and Start creates exactly one session with queued tasks.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTreeWidget>
#include <QtTest>

#include <set>

#include "accessible_naming.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"
#include "plan_editor_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
std::size_t sessionCount(ws::WorkspaceStore& s) { return s.read().value()->sessions().value().size(); }
}  // namespace

class TestPlanEditorPanel : public QObject {
    Q_OBJECT
private slots:
    void namesKeyboardAndNoWriteOnTyping() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "panel").take();
        orch::SessionService sessions(store);
        PlanEditorPanel panel(song, &sessions);
        panel.resize(900, 1400);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        // Tab reaches every actionable control.
        std::set<QString> reached;
        auto* first = panel.findChild<QLineEdit*>("planEditorName");
        first->setFocus();
        QWidget* w = first;
        for (int i = 0; i < 80 && w; ++i) {
            reached.insert(w->objectName());
            QTest::keyClick(w, Qt::Key_Tab);
            w = QApplication::focusWidget();
        }
        for (const char* name : {"planEditorPrompt", "planEditorTempo", "planEditorSections", "planEditorKindExpression", "planEditorPreview",
                                 "planEditorSave", "planEditorReject", "planEditorAlternative", "planEditorStart"})
            QVERIFY2(reached.count(name), name);

        const std::size_t before = events(store);
        const auto head = song.snapshot("main").take().token.str();
        QTest::keyClicks(first, " edited");
        QTest::keyClicks(panel.findChild<QPlainTextEdit*>("planEditorPrompt"), "A calm song");
        panel.findChild<QSpinBox*>("planEditorTempo")->setValue(90);
        QCOMPARE(events(store), before);
        QCOMPARE(song.snapshot("main").take().token.str(), head);
        QCOMPARE(sessionCount(store), std::size_t(0));
        QVERIFY(panel.statusText().contains("not saved"));
    }

    // MG-3986: a row knows which section of the plan it came from, through a rename, a move, saving and opening.
    void renamedSectionKeepsItsOrigin() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "panel").take();
        orch::SessionService sessions(store);
        PlanEditorPanel panel(song, &sessions);
        const orch::PlanDraft plan = orch::defaultPlanDraft();  // intro, verse, chorus
        panel.setDraft(plan);
        QVERIFY(panel.draft() == plan);  // no edit, no note
        auto* rows = panel.findChild<QTableWidget*>("planEditorSections");
        const auto press = [&panel](const char* button) { panel.findChild<QPushButton*>(button)->click(); };

        rows->item(1, 0)->setText("story");
        rows->setCurrentCell(1, 0);
        press("planEditorSectionDown");
        QVERIFY(panel.draft().sections == (std::vector<orch::PlanSection>{{"intro", 4}, {"chorus", 8}, {"story", 8, "verse"}}));

        // A new row gets a name that a plan can have. With the old name of the renamed section it stays a new section, also after opening.
        press("planEditorAddSection");
        const std::string added = panel.draft().sections[3].label;
        QVERIFY2(mgl::isIdentifier(added), added.c_str());
        QVERIFY(panel.draft().sections[3].from.empty());
        press("planEditorAddSection");
        QVERIFY(panel.draft().sections[3].label != panel.draft().sections[4].label);
        press("planEditorRemoveSection");
        rows->item(3, 0)->setText("verse");
        const orch::PlanDraft edited = panel.draft();
        QVERIFY(panel.save());
        PlanEditorPanel again(song, &sessions);
        again.setDraft(orch::PlanEditor(song).load(panel.currentPlanId().toStdString()).take().draft);
        QVERIFY(again.draft().sections == edited.sections);
        auto* rowsAgain = again.findChild<QTableWidget*>("planEditorSections");
        rowsAgain->item(3, 0)->setText("bridge");
        QVERIFY(again.draft().sections[3].from.empty());
        rowsAgain->item(2, 0)->setText("verse");  // renamed back: no rename any more
        QVERIFY(again.draft().sections[2].from.empty());
    }

    void previewSaveRejectAlternativeStart() {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "panel").take();
        orch::SessionService sessions(store);
        PlanEditorPanel panel(song, &sessions);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));

        // Preview of the default plan: ranges, estimate, task tree.
        auto* previewButton = panel.findChild<QPushButton*>("planEditorPreview");
        previewButton->setFocus();
        QTest::keyClick(previewButton, Qt::Key_Space);
        QVERIFY(panel.previewText().contains("bars 13-20"));
        QVERIFY(panel.previewText().contains("estimate 0:40"));
        auto* tree = panel.findChild<QTreeWidget*>("planEditorTaskTree");
        QCOMPARE(tree->topLevelItemCount(), 4);  // three sections + whole song
        QCOMPARE(tree->topLevelItem(0)->childCount(), 4);

        // Turning off expression removes its tasks; an invalid tempo is shown as a problem by field.
        panel.findChild<QCheckBox*>("planEditorKindExpression")->setChecked(false);
        QVERIFY(panel.preview());
        QVERIFY(!panel.previewText().contains("expression@s01"));
        panel.findChild<QSpinBox*>("planEditorTempo")->setValue(0);
        QVERIFY(!panel.preview());
        QVERIFY(panel.previewText().contains("Problem (brief.tempoBpm)"));
        QCOMPARE(sessionCount(store), std::size_t(0));
        panel.findChild<QSpinBox*>("planEditorTempo")->setValue(120);

        // Save through the button, then reject with a reason.
        auto* saveButton = panel.findChild<QPushButton*>("planEditorSave");
        saveButton->setFocus();
        QTest::keyClick(saveButton, Qt::Key_Space);
        QVERIFY(!panel.currentPlanId().isEmpty());
        const QString planA = panel.currentPlanId();
        const QString headA = panel.headHash();
        panel.findChild<QLineEdit*>("planEditorRejectReason")->setText("intro too short");
        QTest::mouseClick(panel.findChild<QPushButton*>("planEditorReject"), Qt::LeftButton);
        QVERIFY(panel.statusText().contains("rejected"));
        QVERIFY(panel.planLines().join("|").contains("rejected"));
        QVERIFY(!panel.start(ws::SessionMode::Guided, "main"));
        QCOMPARE(sessionCount(store), std::size_t(0));

        // Alternative: a new plan opens; the source plan keeps its head.
        panel.findChild<QLineEdit*>("planEditorAlternativeName")->setText("Plan B");
        QTest::mouseClick(panel.findChild<QPushButton*>("planEditorAlternative"), Qt::LeftButton);
        QVERIFY(panel.currentPlanId() != planA);
        QCOMPARE(QString::fromStdString(panel.draft().name), QString("Plan B"));
        orch::PlanEditor reader(song);
        QCOMPARE(QString::fromStdString(reader.load(planA.toStdString()).take().record.headHash), headA);

        // Start the alternative: one session with the previewed tasks (all queued).
        QVERIFY(panel.start(ws::SessionMode::Guided, "main"));
        QCOMPARE(sessionCount(store), std::size_t(1));
        auto list = sessions.list().take();
        auto view = sessions.load(list.front().id).take();
        QCOMPARE(view.tasks.size(), orch::previewPlan(panel.draft()).graph.tasks().size());
        for (const auto& t : view.tasks) QVERIFY(t.state == orch::TaskState::Queued && !t.dispatchIntent);
        QVERIFY(panel.statusText().contains("no provider work"));
        QVERIFY(!panel.start(ws::SessionMode::Guided, "main"));
        QCOMPARE(sessionCount(store), std::size_t(1));
    }
};

MG_QTEST_MAIN(test_plan_editor_panel, TestPlanEditorPanel)
#include "test_plan_editor_panel.moc"
