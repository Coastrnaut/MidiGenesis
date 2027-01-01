// MG-1589: the AI song flow lets the person choose which of the 20 role profiles generate the song (offscreen Studio 2.0
// window over a real song workspace folder, offline plan, no provider). At plan review the panel lists 20 role choices with
// accessible names, defaulting to the flow's role list; the reviewer and the coordinator always run. Approval runs exactly
// the chosen roles; a choice with no working role is refused and starts nothing. Nothing is sent anywhere.
#include "mg_test_main.h"
#include <algorithm>
#include <QCheckBox>
#include <QDockWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "../support/role_recorder.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "composer_tabs.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    return o;
}
QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
QCheckBox* box(AiSongFlowPanel* panel, const char* role) {
    for (auto* b : panel->roleChoices())
        if (b->objectName() == QStringLiteral("roleChoice_") + QLatin1String(role)) return b;
    return nullptr;
}
}  // namespace

class TestAiSongFlowRoles : public QObject {
    Q_OBJECT
private slots:
    void chosenRolesRun();
    void leadComposerGetsTheBrief_data();
    void leadComposerGetsTheBrief();
    void offlineRoleSendsNothing();
};

void TestAiSongFlowRoles::chosenRolesRun() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    auto w = std::make_unique<MainWindow>(opts(d, "roles.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    flow->setProviderSource([] { return AiSongFlow::Connection{nullptr, QStringLiteral("no AI connection in this test"), {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A short calm piano piece.";
    qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);
    QVERIFY(!panel->triggerPrimary());  // announced fallback
    settle();
    QVERIFY(flow->continueOffline());
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);

    // 20 choices, defaults = the flow's list, reviewer and coordinator always on, names say on/off in words
    QCOMPARE(panel->roleChoices().size(), std::size_t(20));
    QVERIFY(panel->findChild<QWidget*>("aiSongRoleChoices")->isVisibleTo(panel));
    const auto defaults = orch::aiSongSessionRoles();
    for (const auto& c : orch::aiSongRoleChoices()) {
        QCheckBox* b = box(panel, c.role.c_str());
        QVERIFY2(b, c.role.c_str());
        const bool def = c.alwaysOn || std::find(defaults.begin(), defaults.end(), c.role) != defaults.end();
        QCOMPARE(b->isChecked(), def);
        QVERIFY(b->accessibleName().endsWith(def ? QStringLiteral(": on") : QStringLiteral(": off")));
        QCOMPARE(b->isEnabled(), !c.alwaysOn);
    }

    // no working role: refused, nothing started
    {
        const auto saved = flow->chosenRoles();
        for (const auto& r : saved) flow->setRoleChosen(r, false);
        QVERIFY(!flow->approvePlan());
        QVERIFY2(flow->statusText().contains(QStringLiteral("orch.roles.empty")), qPrintable(flow->statusText()));
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        for (const auto& r : saved) flow->setRoleChosen(r, true);
    }

    // percussion on, melody off through the panel; approve runs exactly that choice
    box(panel, "percussion_specialist")->setChecked(true);
    box(panel, "melody_specialist")->setChecked(false);
    QVERIFY(box(panel, "percussion_specialist")->accessibleName().endsWith(QStringLiteral(": on")));
    QVERIFY(flow->approvePlan());
    flow->waitForIdle();
    ComposerSessionService* composer = w->composerSession()->service();
    composer->waitForRun();
    settle();
    const orch::Coordinator* coord = composer->coordinator();
    QVERIFY(coord);
    const auto& order = coord->roleOrder();
    QVERIFY(std::find(order.begin(), order.end(), "percussion_specialist") != order.end());
    QVERIFY(std::find(order.begin(), order.end(), "melody_specialist") == order.end());
    QVERIFY(std::find(flow->startedRoles().begin(), flow->startedRoles().end(), "percussion_specialist") != flow->startedRoles().end());
    bool acted = false;
    for (const auto& e : coord->log().entries()) acted |= e.role == "percussion_specialist" && e.event == "start";
    QVERIFY(acted);
    QVERIFY(!coord->config().brief);  // FR-006: no lead composer, so no brief
}

// MG-1589 FR-006: chosen in the panel, the lead composer gets the genre and the length of the plan's brief, or 60 seconds when the
// brief has no length, and it does run: the run holds its plan in that genre.
void TestAiSongFlowRoles::leadComposerGetsTheBrief_data() {
    QTest::addColumn<double>("asked");
    QTest::addColumn<double>("given");
    QTest::newRow("a length") << 90.0 << 90.0;
    QTest::newRow("no length") << 0.0 << 60.0;
}

void TestAiSongFlowRoles::leadComposerGetsTheBrief() {
    QFETCH(double, asked);
    QFETCH(double, given);
    QTemporaryDir d;
    QVERIFY(d.isValid());
    auto w = std::make_unique<MainWindow>(opts(d, "lead.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    flow->setProviderSource([] { return AiSongFlow::Connection{nullptr, QStringLiteral("no AI connection in this test"), {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A short piece for a small band.";
    brief.genre = "jazz";
    if (asked > 0) brief.durationSeconds = asked;
    qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);
    QVERIFY(!panel->triggerPrimary());  // announced fallback
    settle();
    QVERIFY(flow->continueOffline());
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QCheckBox* lead = box(panel, "lead_composer");
    QVERIFY(lead && !lead->isChecked());
    lead->setChecked(true);
    QVERIFY2(flow->approvePlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    ComposerSessionService* composer = w->composerSession()->service();
    composer->waitForRun();
    settle();
    const orch::Coordinator* coord = composer->coordinator();
    QVERIFY(coord);
    QVERIFY(coord->config().brief);
    QCOMPARE(QString::fromStdString(coord->config().brief->genre.value_or("none")), QStringLiteral("jazz"));
    QCOMPARE(coord->config().brief->durationSeconds.value_or(0), given);
    bool planned = false;
    for (const auto& p : coord->proposals()) planned |= p.role == "lead_composer" && p.summary.find("genre jazz") != std::string::npos;
    QVERIFY(planned);
}

// MG-1313 US1: a role saved as offline sends nothing in a run of "Compose with AI steps".
void TestAiSongFlowRoles::offlineRoleSendsNothing() {
    std::string plan;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") plan = e.text;
    for (const bool offline : {false, true}) {
        QTemporaryDir d;
        auto w = std::make_unique<MainWindow>(opts(d, "roles.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        if (offline) QVERIFY(mgtest::saveOffline(*w, QStringLiteral("lead_composer")));
        auto ai = std::make_shared<mgtest::RoleRecorder>(plan);
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([ai] { return AiSongFlow::Connection{ai, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        composer::SongBrief brief;
        brief.prompt = "A short calm piano piece.";
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
        QVERIFY2(qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"))->triggerPrimary(), qPrintable(flow->statusText()));
        flow->waitForIdle();
        settle();
        QVERIFY2(flow->step() == composer::AiFlowStep::Review, qPrintable(flow->statusText()));
        flow->setRoleChosen("lead_composer", true);
        const std::size_t planned = ai->sent().size();
        QVERIFY2(flow->approvePlan(), qPrintable(flow->statusText()));
        QCOMPARE(flow->statusText().contains(QStringLiteral("Lead composer (set to offline)")), offline);
        w->composerSession()->service()->waitForRun();
        settle();
        const auto sent = ai->sent();
        // Ruling 613: a lead composer set to offline by its own settings stages the offline plan and sends nothing; otherwise the other
        // roles ask in any case.
        QVERIFY2(offline ? sent.size() == planned : sent.size() > planned, qPrintable(flow->statusText()));
        int lead = 0;
        for (std::size_t i = planned; i < sent.size(); ++i) lead += sent[i].role == "lead_composer" ? 1 : 0;
        QVERIFY2(offline ? lead == 0 : lead > 0, qPrintable(QStringLiteral("offline %1: %2 request(s) of the lead composer").arg(offline).arg(lead)));
    }
}

MG_QTEST_MAIN(test_ai_song_flow_roles, TestAiSongFlowRoles)
#include "test_ai_song_flow_roles.moc"
