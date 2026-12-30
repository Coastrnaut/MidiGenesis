// MG-3987: a change in the Plan editor that the song of this AI plan will not use is named before Approve, in the moment of the edit,
// also after Save and after a restart. An untouched plan, the acting fields and another plan show nothing. Through the window
// (offscreen) with a scripted mock; the song lies in a temporary folder.
#include "mg_test_main.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_plan_studio.h"

using namespace ai_plan;

namespace {
QString sentence(const QString& fields) {
    return QStringLiteral("These changes will not change this song: %1. To have them used, change the brief and ask for a new plan.").arg(fields);
}
}  // namespace

class TestPlanEditUnusedFields : public QObject {
    Q_OBJECT
private slots:
    void eachFieldIsNamed();
    void approvalGoesOn();
    void untouchedAndActingFieldsAreQuiet();
    void anotherPlanIsQuiet();
    void sameAfterSaveAndRestart();
};

void TestPlanEditUnusedFields::eachFieldIsNamed() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
    const orch::PlanDraft asFilled = s.editor().draft();
    auto* prompt = s.field<QPlainTextEdit>("planEditorPrompt");
    auto* constraints = s.field<QPlainTextEdit>("planEditorConstraints");
    auto* target = s.field<QSpinBox>("planEditorTarget");
    const auto line = [&s](const char* name) { return s.field<QLineEdit>(name); };
    const std::vector<std::pair<QString, std::function<void()>>> edits{
        {"Prompt", [&] { prompt->setPlainText("A loud piece."); }},
        {"Genre", [&] { line("planEditorGenre")->setText("techno"); }},
        {"Mood", [&] { line("planEditorMood")->setText("furious"); }},
        {"Target duration", [&] { target->setValue(180); }},
        {"Instruments", [&] { line("planEditorInstruments")->setText("piano, bass, strings"); }},
        {"Constraints", [&] { constraints->setPlainText("no drums"); }},
    };
    for (const auto& [name, edit] : edits) {
        QCOMPARE(s.unused(), QString());
        edit();
        QCOMPARE(s.unused(), sentence(name));
        s.editor().setDraft(asFilled);
    }
    const std::vector<std::pair<const char*, QString>> boxes{
        {"planEditorKindForm", "form"},   {"planEditorKindHarmony", "harmony"}, {"planEditorKindMotif", "motif"},
        {"planEditorKindReview", "review"}, {"planEditorKindBass", "bass"},     {"planEditorKindRhythm", "rhythm"},
        {"planEditorKindOrchestration", "orchestration"}, {"planEditorKindExpression", "expression"}};
    for (const auto& [object, name] : boxes) {
        auto* box = s.field<QCheckBox>(object);
        box->click();
        QCOMPARE(s.unused(), sentence(QStringLiteral("Work to plan (%1)").arg(name)));
        box->click();
        QCOMPARE(s.unused(), QString());
    }
    // Several at once, in the order of the form, and each goes when it is put back.
    s.field<QCheckBox>("planEditorKindRhythm")->click();
    s.field<QCheckBox>("planEditorKindBass")->click();
    line("planEditorInstruments")->setText("strings");
    target->setValue(180);
    QCOMPARE(s.unused(), sentence("Target duration, Instruments, Work to plan (bass, rhythm)"));
    target->setValue(asFilled.brief.targetSeconds);
    QCOMPARE(s.unused(), sentence("Instruments, Work to plan (bass, rhythm)"));
    QCOMPARE(s.w->findChild<QLabel*>("aiSongUnusedLine")->accessibleDescription(), QStringLiteral("Changes that this song will not use"));  // a label is read by its text; its name is its description
}

void TestPlanEditUnusedFields::approvalGoesOn() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.field<QLineEdit>("planEditorInstruments")->setText("piano, bass, strings");
    s.field<QSpinBox>("planEditorTarget")->setValue(180);
    QCOMPARE(s.unused(), sentence("Target duration, Instruments"));
    const QString attempt = s.flow->attempt();
    s.approveUsesTheEditor();  // one press, no question
    if (QTest::currentTestFailed()) return;
    const orch::PlanDraft used = s.approved(attempt);
    QCOMPARE(int(used.brief.instruments.size()), 3);
    QCOMPARE(used.brief.targetSeconds, 180);
    QCOMPARE(s.unused(), QString());  // it belongs to the review step
}

void TestPlanEditUnusedFields::untouchedAndActingFieldsAreQuiet() {
    QTemporaryDir dir;
    Studio s(dir);
    orch::PlanDraft base = orch::defaultPlanDraft();
    base.brief.prompt = "A calm piece for piano and bass.";
    base.brief.instruments = {"bass, fretless"};
    base.brief.tempoBpm = 96;  // as the plan, so that no box decides
    orch::SongSessionPlanner planner(s.svc());
    const auto provider = scripted();
    QVERIFY(planner.run(*provider, base, "brief-hash").ok());
    s.composeWithAi();
    QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
    QCOMPARE(int(s.flow->proposal()->draft.brief.instruments.size()), 1);
    QCOMPARE(int(s.editor().draft().brief.instruments.size()), 2);  // the editor writes it in its own way
    QCOMPARE(s.unused(), QString());

    s.setName("Another name");
    s.setBars(0, 12);
    s.field<QTableWidget>("planEditorSections")->item(1, 0)->setText("Story");
    s.field<QTableWidget>("planEditorSections")->selectRow(1);
    s.press("planEditorSectionUp");
    s.field<QSpinBox>("planEditorTempo")->setValue(110);
    s.field<QSpinBox>("planEditorMeterNumerator")->setValue(3);
    s.field<QLineEdit>("planEditorKey")->setText("F#m");
    QCOMPARE(s.unused(), QString());
    QVERIFY(!s.line().isEmpty());

    // A plan with 24 layers: the editor has no field for them.
    orch::PlanDraft layered = s.flow->proposal()->draft;
    layered.brief.layers = 24;
    layered.brief.tuning = "drop_d";
    s.editor().openAiDraft("another-attempt", layered);
    const ReviewedPlan reviewed = s.editor().reviewFor("another-attempt");
    QVERIFY(reviewed.refusal.isEmpty());
    QCOMPARE(reviewed.unused, QString());
}

void TestPlanEditUnusedFields::anotherPlanIsQuiet() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.field<QLineEdit>("planEditorInstruments")->setText("strings");
    QCOMPARE(s.unused(), sentence("Instruments"));
    s.press("planEditorNew");
    s.field<QLineEdit>("planEditorMood")->setText("furious");
    QCOMPARE(s.unused(), QString());
    QVERIFY(s.line().startsWith(QStringLiteral("Approve is not possible yet: ")));
}

void TestPlanEditUnusedFields::sameAfterSaveAndRestart() {
    QTemporaryDir dir;
    {
        Studio s(dir);
        s.askForPlan();
        s.field<QLineEdit>("planEditorInstruments")->setText("piano, bass, strings");
        s.press("planEditorSave");
        QCOMPARE(s.unused(), sentence("Instruments"));
    }
    Studio s(dir);
    QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
    const QString saved = s.editor().currentPlanId();
    QVERIFY(!saved.isEmpty());
    QCOMPARE(s.unused(), sentence("Instruments"));
    s.press("planEditorNew");
    QCOMPARE(s.unused(), QString());
    auto* plans = s.field<QComboBox>("planEditorPlans");
    const int row = plans->findData(saved);
    QVERIFY(row > 0);
    plans->setCurrentIndex(row);
    emit plans->activated(row);
    QCOMPARE(s.unused(), sentence("Instruments"));
}

MG_QTEST_MAIN(test_plan_edit_unused_fields, TestPlanEditUnusedFields)
#include "test_plan_edit_unused_fields.moc"
