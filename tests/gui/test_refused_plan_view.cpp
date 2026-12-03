// MG-624 refused plan view and local repair (offscreen Studio 2.0 window over a real song workspace folder). The
// provider is a scripted mock (ai::ScriptedModelProvider, isMock true): nothing is sent over any network.
// Journey: the model's two plans are refused -> the step panel offers "Show refused plan" -> the dialog shows the reasons
// as text and the kept MGL -> an edit that still fails keeps the Plan step with new reasons -> a valid edit makes the
// attempt a person-repaired proposal and the flow moves to plan review; the mock received only the two original
// requests; reopening the song shows the refusal-free review step without any provider call.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "refused_plan_dialog.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    return o;
}

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

const char* kBad1 = "MGL 1\nSECTION\n";
const char* kBad2 = "MGL 1\nCOMPOSITION \"Kept\"\nTEMPO 100\nSECTION A EIGHT BARS\n";

}  // namespace

class TestRefusedPlanView : public QObject {
    Q_OBJECT
private slots:
    void viewAndRepair();
};

void TestRefusedPlanView::viewAndRepair() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const std::string good = exampleMgl();
    QVERIFY(!good.empty());
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-refusing-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{reply(kBad1), reply(kBad2)});
    {
        auto w = std::make_unique<MainWindow>(opts(d, "refused.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        QVERIFY(flow);
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        auto* panel = w->findChild<AiSongFlowPanel*>();
        QVERIFY(panel);
        QVERIFY(!panel->refusedButton()->isVisibleTo(panel));
        auto* briefTab = w->findChild<BriefPanel*>();
        QVERIFY(briefTab);
        composer::SongBrief brief;
        brief.prompt = "A calm song with soft keys.";
        briefTab->setBrief(brief);

        QVERIFY(panel->triggerPrimary());
        flow->waitForIdle();
        settle();
        QCOMPARE(mock->calls(), 2);
        QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
        QVERIFY(flow->fallbackAnnounced());
        auto refused = flow->refusedAttempt();
        QVERIFY(refused.has_value());
        QCOMPARE(QString::fromStdString(refused->refusedMgl), QString::fromUtf8(kBad2));
        QVERIFY(panel->refusedButton()->isVisibleTo(panel));
        QVERIFY(!panel->refusedButton()->accessibleName().isEmpty());
        QVERIFY2(flow->statusText().contains(QStringLiteral("Show refused plan")), qPrintable(flow->statusText()));

        RefusedPlanDialog* dlg = panel->openRefusedPlan();
        QVERIFY(dlg);
        settle();
        QCOMPARE(dlg->editor()->toPlainText(), QString::fromUtf8(kBad2));
        QVERIFY(!dlg->reasonsLabel()->text().isEmpty());
        QVERIFY2(dlg->reasonsLabel()->text().contains(QString::fromStdString(refused->reasons.front().code)), qPrintable(dlg->reasonsLabel()->text()));
        QVERIFY(!dlg->editor()->accessibleName().isEmpty());
        QVERIFY(!dlg->checkButton()->accessibleName().isEmpty());
        QVERIFY(dlg->editor()->focusPolicy() & Qt::TabFocus);
        QVERIFY(dlg->checkButton()->focusPolicy() & Qt::TabFocus);

        // Still invalid: stays in the Plan step, new reasons shown, nothing sent.
        dlg->editor()->setPlainText(QStringLiteral("MGL 1\nCOMPOSITION \"Kept\"\nTEMPO 100\n\nSECTION A EIGHT\n"));
        QVERIFY(!dlg->checkAgain());
        QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
        QVERIFY(dlg->resultLabel()->text().contains(QStringLiteral("not valid")));
        QCOMPARE(flow->refusedAttempt()->repairs, 1);

        // Valid: the flow moves to plan review with a person-repaired plan.
        bool ready = false;
        QString readySource;
        connect(flow, &AiSongFlow::planReady, this, [&](const orch::PlanDraft&, const QString&, const QString& source) {
            ready = true;
            readySource = source;
        });
        dlg->editor()->setPlainText(QString::fromStdString(good));
        QVERIFY2(dlg->checkAgain(), qPrintable(dlg->resultLabel()->text()));
        settle();
        QVERIFY(ready);
        QVERIFY2(readySource.contains(QStringLiteral("repaired by you")), qPrintable(readySource));
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QVERIFY(flow->proposal().has_value() && flow->proposal()->provenance.personRepaired);
        QVERIFY(!flow->refusedAttempt().has_value());
        QCOMPARE(mock->calls(), 2);  // nothing was resent
    }
    {
        // Reopen: the step is derived from the saved work; no provider call.
        auto w = std::make_unique<MainWindow>(opts(d, "refused.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        QVERIFY(flow && flow->begin());
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(mock->calls(), 2);
    }
}

MG_QTEST_MAIN(test_refused_plan_view, TestRefusedPlanView)
#include "test_refused_plan_view.moc"
