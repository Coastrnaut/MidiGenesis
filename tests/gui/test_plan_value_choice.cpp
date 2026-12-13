// MG-1280: the AI song flow keeps the plan's value per conflicting field. Offscreen Studio 2.0 window over a real song
// workspace folder; the provider is a scripted mock (ai::ScriptedModelProvider, isMock true) injected at the flow's
// provider seam: nothing is sent over any network. Brief: 84 BPM in 4/4; mock plan: 140 BPM in 3/4.
// - At plan review the step panel shows one choice per conflict, naming both values, off by default; an agreeing plan
//   shows none.
// - Ticking tempo only and approving adopts tempo 140 and metre 4/4; the adoption record says tempo plan_accepted
//   (accept_plan_value), meter brief_kept (default); the status names both.
// - Approving with no tick keeps 84 and 4/4 (both brief_kept, default), also when the Plan editor holds the plan's tempo.
// Planted failures: a generic warning without choices, a choice that takes every field, a silent switch to the plan value.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDockWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <memory>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "plan_editor_panel.h"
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

std::string planText(const std::string& bpm, const std::string& meter) {
    return "MGL 1\nCOMPOSITION \"Conflict study\"\nKEY A_MINOR\nTEMPO " + bpm + "\nMETER " + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

std::shared_ptr<ai::ScriptedModelProvider> mockProvider(const std::string& text) {
    ai::StructuredResponse r;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    return std::make_shared<ai::ScriptedModelProvider>("scripted-choice-mock", ai::localCompatibleCapabilities(false),
                                                       std::vector<ai::StructuredResponse>{r});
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

// A window at plan review with the given mock plan; the brief is 84 BPM in 4/4.
struct AtReview {
    std::unique_ptr<MainWindow> w;
    AiSongFlow* flow = nullptr;
    AiSongFlowPanel* panel = nullptr;
    std::shared_ptr<ai::ScriptedModelProvider> mock;
};

bool toReview(AtReview& r, QTemporaryDir& d, const QString& folder, const std::string& plan, bool withValues = true) {
    r.w = std::make_unique<MainWindow>(opts(d, folder));
    r.w->show();
    if (!QTest::qWaitForWindowExposed(r.w.get())) return false;
    r.flow = r.w->studioShell()->aiSongFlow();
    r.mock = mockProvider(plan);
    auto mock = r.mock;
    r.flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    if (!r.w->composeWithAi()) return false;
    settle();
    composer::SongBrief brief;
    brief.prompt = "A calm piece for piano and bass in A minor.";
    if (withValues) {
        brief.tempo = 84;
        brief.meter = composer::Meter{4, 4};
    }
    auto* briefTab = qobject_cast<BriefPanel*>(tab(*r.w, "brief"));
    if (!briefTab) return false;
    briefTab->setBrief(brief);
    r.panel = qobject_cast<AiSongFlowPanel*>(tab(*r.w, "ai_song"));
    if (!r.panel || !r.panel->triggerPrimary()) return false;
    r.flow->waitForIdle();
    settle();
    return r.flow->step() == composer::AiFlowStep::Review;
}

QCheckBox* choice(AiSongFlowPanel* p, const char* field) {
    for (auto* b : p->planValueChoices())
        if (b->objectName() == QStringLiteral("planValueChoice_") + QLatin1String(field)) return b;
    return nullptr;
}

// field -> "decision/source" of the adoption record, and the adopted plan draft.
struct Adopted {
    std::map<std::string, std::string> decisions;
    orch::PlanDraft draft;
    bool ok = false;
};

Adopted adoptedOf(AtReview& r) {
    Adopted a;
    ws::WorkspaceService* svc = r.w->document()->workspaceService();
    orch::SongSessionPlanner planner(*svc);
    auto v = planner.attempt(r.flow->attempt().toStdString());
    if (!v.ok() || !v.value() || !v.value()->adoptedPlan) return a;
    for (const auto& d : v.value()->planValueDecisions) a.decisions[d.field] = d.decision + "/" + d.source;
    orch::PlanEditor editor(*svc);
    auto loaded = editor.load(*v.value()->adoptedPlan);
    if (!loaded.ok()) return a;
    a.draft = loaded.value().draft;
    a.ok = true;
    return a;
}

}  // namespace

class TestPlanValueChoice : public QObject {
    Q_OBJECT
private slots:
    void choicesShownPerConflict();
    void chosenFieldOnly();
    void noChoiceKeepsBrief();
    void nobodyChoseTakesThePlan();
};

// MG-1280 amendment 001: the brief has no tempo and no metre, so the plan's are used, without a box.
void TestPlanValueChoice::nobodyChoseTakesThePlan() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    AtReview r;
    QVERIFY(toReview(r, d, "free.mgworkspace", planText("140", "3/4"), false));
    QVERIFY(r.panel->planValueChoices().empty());
    QVERIFY2(r.flow->statusText().contains(QStringLiteral("Tempo 140 BPM and metre 3/4 from the plan.")), qPrintable(r.flow->statusText()));
    QVERIFY(r.panel->triggerPrimary());
    r.flow->waitForIdle();
    settle();
    const Adopted a = adoptedOf(r);
    QVERIFY(a.ok);
    QCOMPARE(a.draft.brief.tempoBpm, 140);
    QCOMPARE(a.draft.brief.meterNumerator, 3);
    QVERIFY(a.decisions.empty());
}

void TestPlanValueChoice::choicesShownPerConflict() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    {
        AtReview r;
        QVERIFY2(toReview(r, d, "conflict.mgworkspace", planText("140", "3/4")), qPrintable(r.flow ? r.flow->statusText() : QString()));
        QCOMPARE(int(r.panel->planValueChoices().size()), 2);
        QCheckBox* tempo = choice(r.panel, "tempo");
        QCheckBox* meter = choice(r.panel, "meter");
        QVERIFY(tempo && meter);
        QVERIFY(!tempo->isChecked() && !meter->isChecked());
        QVERIFY2(tempo->text().contains(QStringLiteral("140")) && tempo->text().contains(QStringLiteral("84")), qPrintable(tempo->text()));
        QVERIFY2(meter->text().contains(QStringLiteral("3/4")) && meter->text().contains(QStringLiteral("4/4")), qPrintable(meter->text()));
        QCOMPARE(tempo->accessibleName(), tempo->text());
        QVERIFY(tempo->focusPolicy() & Qt::TabFocus);
        QVERIFY(tempo->isVisibleTo(r.panel));
        r.flow->waitForIdle();
    }
    {
        AtReview r;
        QVERIFY(toReview(r, d, "agree.mgworkspace", planText("84", "4/4")));
        QVERIFY(r.panel->planValueChoices().empty());
        r.flow->waitForIdle();
    }
}

void TestPlanValueChoice::chosenFieldOnly() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    AtReview r;
    QVERIFY(toReview(r, d, "tempo.mgworkspace", planText("140", "3/4")));
    QCheckBox* tempo = choice(r.panel, "tempo");
    QVERIFY(tempo);
    tempo->setChecked(true);
    QCOMPARE(r.flow->acceptedPlanValues(), std::vector<std::string>{"tempo"});
    QVERIFY2(r.panel->triggerPrimary(), qPrintable(r.flow->statusText()));
    r.flow->waitForIdle();
    settle();
    const Adopted a = adoptedOf(r);
    QVERIFY(a.ok);
    QCOMPARE(a.draft.brief.tempoBpm, 140);
    QCOMPARE(a.draft.brief.meterNumerator, 4);
    QCOMPARE(a.draft.brief.meterDenominator, 4);
    QCOMPARE(a.decisions.at("tempo"), std::string("plan_accepted/accept_plan_value"));
    QCOMPARE(a.decisions.at("meter"), std::string("brief_kept/default"));
    QVERIFY(r.panel->planValueChoices().empty());  // the decision is made: no choice offered any more
}

void TestPlanValueChoice::noChoiceKeepsBrief() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    {
        AtReview r;
        QVERIFY(toReview(r, d, "none.mgworkspace", planText("140", "3/4")));
        QVERIFY(r.panel->triggerPrimary());
        const QString status = r.flow->statusText();
        QVERIFY2(status.contains(QStringLiteral("tempo 84: the brief's value (kept)")), qPrintable(status));
        r.flow->waitForIdle();
        settle();
        const Adopted a = adoptedOf(r);
        QVERIFY(a.ok);
        QCOMPARE(a.draft.brief.tempoBpm, 84);
        QCOMPARE(a.draft.brief.meterNumerator, 4);
        QCOMPARE(a.decisions.at("tempo"), std::string("brief_kept/default"));
        QCOMPARE(a.decisions.at("meter"), std::string("brief_kept/default"));
    }
    {  // the Plan editor holds the plan's tempo, but no choice is ticked: the brief's tempo is used
        AtReview r;
        QVERIFY(toReview(r, d, "editor.mgworkspace", planText("140", "3/4")));
        auto* host = qobject_cast<WorkspacePanelHost*>(tab(*r.w, "plan_editor"));
        auto* editor = host ? qobject_cast<PlanEditorPanel*>(host->ensurePanel()) : nullptr;
        QVERIFY(editor);
        orch::PlanDraft typed = editor->draft();
        typed.brief.tempoBpm = 140;
        editor->setDraft(typed);
        QVERIFY(r.panel->triggerPrimary());
        r.flow->waitForIdle();
        settle();
        const Adopted a = adoptedOf(r);
        QVERIFY(a.ok);
        QCOMPARE(a.draft.brief.tempoBpm, 84);
        QCOMPARE(a.decisions.at("tempo"), std::string("brief_kept/default"));
    }
}

MG_QTEST_MAIN(test_plan_value_choice, TestPlanValueChoice)
#include "test_plan_value_choice.moc"
