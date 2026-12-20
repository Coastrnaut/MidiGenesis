// MG-3775 (split from MG-1412 AC-1, AC-4). Offscreen Studio 2.0 window over real song workspace folders; the provider is a
// scripted mock (ai::ScriptedModelProvider, isMock true) at the flow's provider seam: nothing is sent over any network.
// - reopenShowsPlan: a song whose AI plan was approved and generated is opened again; the Compose with AI tab lists each
//   section of the approved plan with its bars and where it stands, the plan card shows the approved plan (not an empty
//   view), and the new mock is never called. Planted failure: an empty plan view after the reopen.
// - acceptPlanValueParity: for the accept lists none, tempo, meter and both, the window's adoption record (decisions with
//   their sources) and the adopted tempo and metre equal what the CLI's accept-plan-value path computes for the same list
//   on the same stored plan (orch::planValueDecisions then orch::applyPlanValueDecisions, the two calls `studio song`
//   makes). Planted failure: a window that adopts without passing the accepted values.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDockWidget>
#include <QListWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "plan_card_panel.h"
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

}  // namespace

class TestPlanReopenParity : public QObject {
    Q_OBJECT
private slots:
    void reopenShowsPlan();
    void acceptPlanValueParity();
};

void TestPlanReopenParity::reopenShowsPlan() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    {
        AtReview r;
        QVERIFY(toReview(r, d, "reopen.mgworkspace", planText("84", "4/4")));
        QVERIFY(!r.panel->planSectionsList()->isVisibleTo(r.panel));  // plan review: no adopted plan yet
        QVERIFY2(r.panel->triggerPrimary(), qPrintable(r.flow->statusText()));
        r.flow->waitForIdle();
        settle();
        QVERIFY(r.flow->step() == composer::AiFlowStep::Generate || r.flow->step() == composer::AiFlowStep::Approve);
        QCOMPARE(int(r.flow->planSections().size()), 2);
        QVERIFY(r.panel->planSectionsList()->isVisibleTo(r.panel));
    }
    // Reopen: a new window over the same song, with a new mock that must not be called.
    auto w = std::make_unique<MainWindow>(opts(d, "reopen.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    auto mock = mockProvider(planText("84", "4/4"));
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    QVERIFY(flow->step() == composer::AiFlowStep::Approve || flow->step() == composer::AiFlowStep::Generate);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);
    QListWidget* list = panel->planSectionsList();
    QCOMPARE(list->objectName(), QStringLiteral("aiSongPlanSections"));
    QCOMPARE(list->accessibleName(), QStringLiteral("Plan sections"));
    QVERIFY(list->isVisibleTo(panel));
    QCOMPARE(list->count(), 2);
    const QStringList states = {QString::fromLatin1(composer::kSectionPlanNotApproved), QString::fromLatin1(composer::kSectionWaiting),
                                QString::fromLatin1(composer::kSectionAttention),       QString::fromLatin1(composer::kSectionApproved),
                                QString::fromLatin1(composer::kSectionNotFinished),     QString::fromLatin1(composer::kSectionNoWork)};
    const char* names[] = {"A: bars 1-8 - ", "B: bars 9-16 - "};
    for (int i = 0; i < 2; ++i) {
        const QString row = list->item(i)->text();
        QVERIFY2(row.startsWith(QLatin1String(names[i])), qPrintable(row));
        QVERIFY2(states.contains(row.mid(int(std::strlen(names[i])))), qPrintable(row));
    }
    // The plan card shows the approved plan, not an empty view.
    auto* card = qobject_cast<PlanCardPanel*>(tab(*w, "plan_card"));
    QVERIFY(card && card->card().has_value());
    QCOMPARE(int(card->card()->sections.size()), 2);
    QVERIFY2(card->sourceText().contains(QStringLiteral("the approved plan")), qPrintable(card->sourceText()));
    QCOMPARE(mock->calls(), 0);  // reopening sends nothing
    qInfo("reopen: the Compose with AI tab lists %d sections with states (%s; %s); the plan card shows the approved plan; "
          "provider calls on reopen: 0 (scripted mock, not a real model)",
          list->count(), qPrintable(list->item(0)->text()), qPrintable(list->item(1)->text()));
}

void TestPlanReopenParity::acceptPlanValueParity() {
    const std::vector<std::vector<std::string>> lists = {{}, {"tempo"}, {"meter"}, {"tempo", "meter"}};
    int index = 0;
    for (const auto& list : lists) {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        AtReview r;
        QVERIFY(toReview(r, d, QStringLiteral("parity%1.mgworkspace").arg(index++), planText("140", "3/4")));
        for (const auto& f : list) {
            QCheckBox* box = choice(r.panel, f.c_str());
            QVERIFY(box);
            box->setChecked(true);
        }
        // The stored proposal, read the way the CLI reads it.
        ws::WorkspaceService* svc = r.w->document()->workspaceService();
        orch::SongSessionPlanner planner(*svc);
        auto before = planner.attempt(r.flow->attempt().toStdString());
        QVERIFY(before.ok() && before.value() && before.value()->draft);
        const orch::PlanAttemptView view = *before.value();
        QCOMPARE(int(view.divergences.size()), 2);
        // The CLI's accept-plan-value path for the same list (src/cli/studio/studio_song.cpp).
        auto expectedDecisions = orch::planValueDecisions(view.divergences, list);
        QVERIFY(expectedDecisions.ok());
        std::vector<orch::PlanValueDecision> decided = expectedDecisions.value();
        const orch::PlanDraft expectedDraft = orch::applyPlanValueDecisions(*view.draft, view.divergences, decided);

        QVERIFY2(r.panel->triggerPrimary(), qPrintable(r.flow->statusText()));
        r.flow->waitForIdle();
        settle();
        auto after = planner.attempt(r.flow->attempt().toStdString());
        QVERIFY(after.ok() && after.value() && after.value()->adoptedPlan);
        QVERIFY2(after.value()->planValueDecisions == decided, qPrintable(QString::fromStdString(orch::planValueDecisionsJson(after.value()->planValueDecisions).dump())));
        orch::PlanEditor editor(*svc);
        auto loaded = editor.load(*after.value()->adoptedPlan);
        QVERIFY(loaded.ok());
        const auto& adopted = loaded.value().draft.brief;
        QCOMPARE(adopted.tempoBpm, expectedDraft.brief.tempoBpm);
        QCOMPARE(adopted.meterNumerator, expectedDraft.brief.meterNumerator);
        QCOMPARE(adopted.meterDenominator, expectedDraft.brief.meterDenominator);
        for (const auto& dd : decided) {
            const bool chosen = std::find(list.begin(), list.end(), dd.field) != list.end();
            QCOMPARE(QString::fromStdString(dd.source), chosen ? QStringLiteral("accept_plan_value") : QStringLiteral("default"));
        }
        qInfo("parity [%s]: tempo %d, metre %d/%d, %zu decisions equal the CLI rule",
              qPrintable(QString::fromStdString(list.empty() ? std::string("none") : list.size() == 2 ? "tempo+meter" : list[0])), adopted.tempoBpm,
              adopted.meterNumerator, adopted.meterDenominator, decided.size());
    }
    qInfo("accept-plan-value parity: 4 of 4 lists equal (scripted mock provider, not a real model; network requests: 0)");
}

MG_QTEST_MAIN(test_plan_reopen_parity, TestPlanReopenParity)
#include "test_plan_reopen_parity.moc"
