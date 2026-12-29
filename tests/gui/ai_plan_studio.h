#pragma once
// MG-3985, MG-3987, MG-3988: the studio window on the Compose with AI page, for the tests of approving an AI plan (offscreen, the
// provider is a scripted mock, the song lies in a temporary folder). Everything goes through the buttons and fields of the window.
#include <memory>
#include <string>

#include <QAction>
#include <QCheckBox>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "plan_card_panel.h"
#include "plan_editor_panel.h"
#include "studio_shell.h"

namespace ai_plan {

using namespace mg;
using namespace mg::gui;

inline std::string planText() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;  // A minor, tempo 96, 4/4, sections A and B with 8 bars each
    return {};
}

inline std::shared_ptr<ai::ScriptedModelProvider> scripted() {
    ai::StructuredResponse r;
    r.text = planText();
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 800;
    r.usage.outputTokens = 100;
    r.usage.reported = true;
    return std::make_shared<ai::ScriptedModelProvider>("scripted-saved-edit-mock", ai::localCompatibleCapabilities(false),
                                                       std::vector<ai::StructuredResponse>{r, r});
}

// The window over the song folder of `dir`, on the Compose with AI page.
struct Studio {
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<ai::ScriptedModelProvider> mock = scripted();
    AiSongFlow* flow = nullptr;

    // `editorLate`: the step page opens the stored plan while its signals are held, so that no Plan editor is made for it yet.
    explicit Studio(const QTemporaryDir& dir, bool editorLate = false) {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("song.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qFatal("the window did not open");
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([m = mock] { return AiSongFlow::Connection{m, {}, {}}; });
        const std::unique_ptr<QSignalBlocker> held(editorLate ? new QSignalBlocker(flow) : nullptr);
        composeWithAi();
    }
    static void settle() {
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    }
    void composeWithAi() {
        w->findChild<QAction*>("actionComposeWithAi")->trigger();
        settle();
    }
    QWidget* tab(const char* id) {
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        QWidget* found = nullptr;
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) found = tabs->widget(i);
        if (!found) qFatal("no tab %s", id);
        return found;
    }
    PlanEditorPanel& editor() { return *qobject_cast<PlanEditorPanel*>(qobject_cast<WorkspacePanelHost*>(tab("plan_editor"))->ensurePanel()); }
    template <class T> T* field(const char* name) { return editor().findChild<T*>(name); }
    void press(const char* button) {
        (void)editor();  // the Plan editor is made when it is first needed
        w->findChild<QPushButton*>(button)->click();
        settle();
    }
    void askForPlan(composer::SongBrief b = {}) {
        b.prompt = "A calm piece for piano and bass.";
        qobject_cast<BriefPanel*>(tab("brief"))->setBrief(b);
        press("aiSongPrimary");
        flow->waitForIdle();
        settle();
    }
    void setBars(int row, int bars) { field<QTableWidget>("planEditorSections")->item(row, 1)->setText(QString::number(bars)); }
    int bars(int row) { return editor().draft().sections.at(std::size_t(row)).bars; }
    void setName(const char* name) { field<QLineEdit>("planEditorName")->setText(name); }
    QString line() {
        auto* l = w->findChild<QLabel*>("aiSongReviewLine");
        return l->isHidden() ? QString() : l->text();
    }
    QString unused() {
        auto* l = w->findChild<QLabel*>("aiSongUnusedLine");
        return l->isHidden() ? QString() : l->text();
    }
    QString status() { return w->findChild<QLabel*>("aiSongStatus")->text(); }
    ws::WorkspaceService& svc() { return *w->document()->workspaceService(); }
    std::size_t records() { return svc().store().read().value()->events(100000).value().size(); }
    std::size_t sessions() { return svc().store().read().value()->sessions().value().size(); }
    // The plan that the approval stored for the AI plan `attempt`.
    orch::PlanDraft approved(const QString& attempt) {
        orch::SongSessionPlanner planner(svc());
        const auto view = planner.attempt(attempt.toStdString()).take();
        if (!view || !view->adoptedPlan) return {};
        orch::PlanEditor plans(svc());
        return plans.load(*view->adoptedPlan).take().draft;
    }
    // Presses Approve and expects the plan that the editor shows, in the record and in the song.
    void approveUsesTheEditor() {
        const orch::PlanDraft shown = editor().draft();
        const QString attempt = flow->attempt();
        press("aiSongPrimary");
        flow->waitForIdle();
        settle();
        QVERIFY2(flow->step() != composer::AiFlowStep::Review, qPrintable(status()));
        const orch::PlanDraft used = approved(attempt);
        QVERIFY(used.sections == shown.sections);
        QCOMPARE(QString::fromStdString(used.name), QString::fromStdString(shown.name));
        const auto* state = w->composerSession()->service()->state();
        QVERIFY(state && state->current());
        const auto snapshot = state->current();
        const auto& sections = snapshot->project.score.sections;
        QCOMPARE(sections.size(), shown.sections.size());
        for (std::size_t i = 0; i < sections.size(); ++i) QCOMPARE(sections[i].bars, shown.sections[i].bars);
        QVERIFY(line().isEmpty());  // the line belongs to the review step
    }
    // Presses Approve and expects that it stops with this reason, with nothing stored, started or sent.
    void approveStops(const QString& reason) {
        QCOMPARE(line(), QStringLiteral("Approve is not possible yet: ") + reason);
        const std::size_t recordsBefore = records(), sessionsBefore = sessions();
        const int callsBefore = mock->calls();
        press("aiSongPrimary");
        flow->waitForIdle();
        settle();
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(status(), QStringLiteral("Not approved: ") + reason + QStringLiteral(" Nothing was started or sent."));
        QCOMPARE(records(), recordsBefore);
        QCOMPARE(sessions(), sessionsBefore);
        QCOMPARE(mock->calls(), callsBefore);
    }
};

}  // namespace ai_plan
