// MG-3988: where the brief and the AI plan differ in tempo, metre or key, a value of the person's own in the Plan editor is in the
// approved plan, the song and the record. Typing the plan's or the brief's value moves the box, filling the form doesn't, and the
// line before approval names each value. Through the window (offscreen) with a scripted mock; the song lies in a temporary folder.
#include "mg_test_main.h"
#include <cmath>
#include <map>
#include <string>

#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_plan_studio.h"

using namespace ai_plan;

namespace {

// A plan is in review. The brief says 120 BPM, 3/4 and C major; the plan 96 BPM, 4/4 and A minor. The Brief tab has no key field, so
// the plan is asked for as `studio song create --key` does it, and the window opens it.
struct AtReview : Studio {
    explicit AtReview(const QTemporaryDir& dir) : Studio(dir) {
        composer::SongBrief b;
        b.prompt = "A calm piece for piano and bass.";
        b.tempo = 120;
        b.meter = composer::Meter{3, 4};
        orch::PlanDraft base = composer::planDraftFromBrief(b);
        base.brief.key = "C major";
        orch::SongSessionPlanner planner(svc());
        const auto provider = scripted();
        const auto out = planner.run(*provider, base, "brief-hash");
        if (!out.ok() || out.value().divergences.size() != 3) qFatal("no plan with three differences");
        composeWithAi();
    }
    QCheckBox* box(const char* name) { return w->findChild<QCheckBox*>(name); }
    QCheckBox* tempoBox() { return box("planValueChoice_tempo"); }
    QCheckBox* meterBox() { return box("planValueChoice_meter"); }
    QCheckBox* keyBox() { return box("planValueChoice_key"); }
    void tempo(int bpm) { field<QSpinBox>("planEditorTempo")->setValue(bpm); }
    void meter(int numerator, int denominator) {
        field<QSpinBox>("planEditorMeterNumerator")->setValue(numerator);
        auto* den = field<QComboBox>("planEditorMeterDenominator");
        den->setCurrentIndex(den->findData(denominator));
    }
    void key(const char* text) { field<QLineEdit>("planEditorKey")->setText(text); }
    QString planKey() {
        for (const auto& d : flow->proposal()->divergences)
            if (d.field == orch::kDivergenceKey) return QString::fromStdString(d.plan);
        return {};
    }
    std::map<std::string, orch::PlanValueDecision> decisions(const QString& attempt) {
        orch::SongSessionPlanner planner(svc());
        const auto view = planner.attempt(attempt.toStdString()).take();
        std::map<std::string, orch::PlanValueDecision> out;
        if (view)
            for (const auto& d : view->planValueDecisions) out[d.field] = d;
        return out;
    }
    // Approves and compares the approved plan and the song.
    void approveGives(int bpm, int numerator, int denominator, int tonic, bool minor) {
        const QString attempt = flow->attempt();
        approveUsesTheEditor();
        if (QTest::currentTestFailed()) return;
        const orch::PlanDraft used = approved(attempt);
        QCOMPARE(used.brief.tempoBpm, bpm);
        QCOMPARE(used.brief.meterNumerator, numerator);
        QCOMPARE(used.brief.meterDenominator, denominator);
        const auto snapshot = w->composerSession()->service()->state()->current();
        const Composition& song = snapshot->project.score;
        QCOMPARE(int(std::lround(song.timeMap.bpmAt(0))), bpm);
        QCOMPARE(song.timeMap.meterAtBar(0).numerator, numerator);
        QCOMPARE(song.timeMap.meterAtBar(0).denominator, denominator);
        QCOMPARE(song.key.tonic, tonic);
        QCOMPARE(QString::fromStdString(song.key.scale).contains("minor"), minor);
        // 16 bars, by hand: bars x quarters in a bar x 60 / BPM.
        const double seconds = 16.0 * numerator * 4.0 / denominator * 60.0 / bpm;
        QVERIFY(std::abs(song.timeMap.tickToSeconds(song.timeMap.barToTick(16)) - seconds) < 0.01);
    }
};

QString differ(const QString& fields) { return QStringLiteral(" Where brief and plan differ: ") + fields + QLatin1Char('.'); }
const QString kTempoBrief = QStringLiteral("tempo 120 (the brief's)"), kTempoPlan = QStringLiteral("tempo 96 (the AI plan's)");
const QString kMeterBrief = QStringLiteral("meter 3/4 (the brief's)"), kMeterPlan = QStringLiteral("meter 4/4 (the AI plan's)");
const QString kKeyBrief = QStringLiteral("key C major (the brief's)");

}  // namespace

class TestPlanEditThirdValue : public QObject {
    Q_OBJECT
private slots:
    void typedValueIsUsed();
    void unreadableKeyStops();
    void boxFollowsTyping();
    void keysAreComparedAsKeys();
    void fillingMovesNoBox();
    void savedPlanValueSurvivesARestart();
    void lineNamesEachValue();
};

void TestPlanEditThirdValue::typedValueIsUsed() {
    for (const bool ticked : {false, true}) {
        QTemporaryDir dir;
        AtReview s(dir);
        QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
        s.tempo(110);
        s.meter(6, 8);
        s.key("F#m");
        for (auto* box : {s.tempoBox(), s.meterBox(), s.keyBox()}) {
            QVERIFY(box);
            box->setChecked(ticked);
        }
        const QString yours = differ(QStringLiteral("tempo 110 (yours, from the Plan editor); meter 6/8 (yours, from the Plan editor); "
                                                    "key F#m (yours, from the Plan editor)"));
        QVERIFY2(s.line().endsWith(yours), qPrintable(s.line()));
        const QString attempt = s.flow->attempt();
        s.approveGives(110, 6, 8, 6, true);
        if (QTest::currentTestFailed()) return;
        const auto decided = s.decisions(attempt);
        const std::map<std::string, std::string> values{{"tempo", "110"}, {"meter", "6/8"}, {"key", "F#m"}};
        for (const auto& [field, value] : values) {
            QVERIFY(decided.count(field));
            QCOMPARE(decided.at(field).decision, std::string("editor_value"));
            QCOMPARE(decided.at(field).source, std::string("plan_editor"));
            QCOMPARE(decided.at(field).value, value);
        }
        QCOMPARE(decided.at("tempo").brief, std::string("120"));
        QCOMPARE(decided.at("tempo").plan, std::string("96"));
    }
}

void TestPlanEditThirdValue::unreadableKeyStops() {
    QTemporaryDir dir;
    AtReview s(dir);
    s.key("H sharp-ish");
    QVERIFY2(s.line().endsWith(QStringLiteral("; key \"H sharp-ish\" can't be read, so approval will stop.")), qPrintable(s.line()));
    for (const bool ticked : {false, true}) {
        s.keyBox()->setChecked(ticked);
        const std::size_t records = s.records(), sessions = s.sessions();
        s.press("aiSongPrimary");
        s.flow->waitForIdle();
        Studio::settle();
        QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
        QVERIFY2(s.status().startsWith(QStringLiteral("Not approved: the key field: \"H sharp-ish\" can't be read as a key")), qPrintable(s.status()));
        QCOMPARE(s.records(), records);
        QCOMPARE(s.sessions(), sessions);
        QCOMPARE(s.mock->calls(), 0);
    }
}

void TestPlanEditThirdValue::boxFollowsTyping() {
    QTemporaryDir dir;
    AtReview s(dir);
    QVERIFY(!s.tempoBox()->isChecked() && !s.meterBox()->isChecked() && !s.keyBox()->isChecked());
    s.tempo(96);
    QVERIFY(s.tempoBox()->isChecked());
    QVERIFY(!s.meterBox()->isChecked());
    s.tempo(120);
    QVERIFY(!s.tempoBox()->isChecked());
    s.tempo(96);
    s.tempoBox()->click();  // the box decides again
    QVERIFY2(s.line().contains(kTempoBrief), qPrintable(s.line()));
    s.meter(4, 4);
    QVERIFY(s.meterBox()->isChecked());
    QVERIFY2(s.line().endsWith(differ(kTempoBrief + "; " + kMeterPlan + "; " + kKeyBrief)), qPrintable(s.line()));
    const QString attempt = s.flow->attempt();
    s.approveGives(120, 4, 4, 0, false);
    if (QTest::currentTestFailed()) return;
    const auto decided = s.decisions(attempt);
    QCOMPARE(decided.at("tempo").decision, std::string("brief_kept"));
    QCOMPARE(decided.at("meter").decision, std::string("plan_accepted"));
}

void TestPlanEditThirdValue::keysAreComparedAsKeys() {
    QTemporaryDir dir;
    AtReview s(dir);
    QVERIFY(s.keyBox());  // each box has its own name
    QCOMPARE(int(s.w->findChildren<QCheckBox*>("planValueChoice_meter").size()), 1);
    s.key("Am");
    QVERIFY(s.keyBox()->isChecked());
    s.key("C");
    QVERIFY(!s.keyBox()->isChecked());
    s.key("A dorian");  // another mode is another key
    QVERIFY(!s.keyBox()->isChecked());
    QVERIFY2(s.line().contains(QStringLiteral("key A dorian (yours, from the Plan editor)")), qPrintable(s.line()));
    s.key("");  // no value: the box decides
    QVERIFY2(s.line().contains(kKeyBrief), qPrintable(s.line()));
    s.key("a minor");
    QVERIFY(s.keyBox()->isChecked());
    QVERIFY2(s.line().contains(QStringLiteral("key %1 (the AI plan's)").arg(s.planKey())), qPrintable(s.line()));
    s.approveGives(120, 3, 4, 9, true);
}

void TestPlanEditThirdValue::fillingMovesNoBox() {
    QTemporaryDir dir;
    AtReview s(dir);
    orch::PlanDraft filled = s.editor().draft();
    filled.brief.tempoBpm = 96;
    s.editor().setDraft(filled);
    QVERIFY(!s.tempoBox()->isChecked());
    QVERIFY2(s.line().contains(kTempoBrief), qPrintable(s.line()));
    s.tempoBox()->click();
    filled.brief.tempoBpm = 120;
    s.editor().setDraft(filled);
    QVERIFY(s.tempoBox()->isChecked());
    QVERIFY2(s.line().contains(kTempoPlan), qPrintable(s.line()));
    s.tempoBox()->click();
    s.press("planEditorNew");  // another plan says nothing about this one
    s.tempo(96);
    QVERIFY(!s.tempoBox()->isChecked());
}

void TestPlanEditThirdValue::savedPlanValueSurvivesARestart() {
    QTemporaryDir dir;
    {
        AtReview s(dir);
        s.tempo(96);
        s.composeWithAi();  // the boxes start again, and the editor still holds the plan's tempo
        QVERIFY(s.tempoBox()->isChecked());
        s.meter(6, 8);
        s.press("planEditorSave");
    }
    Studio s(dir);
    auto* tempo = s.w->findChild<QCheckBox*>("planValueChoice_tempo");
    QVERIFY(tempo && tempo->isChecked());
    const QString values = differ(kTempoPlan + QStringLiteral("; meter 6/8 (yours, from the Plan editor); ") + kKeyBrief);
    QVERIFY2(s.line().endsWith(values), qPrintable(s.line()));
    // The same when the person opens the plan from the list.
    const QString saved = s.editor().currentPlanId();
    tempo->click();
    s.press("planEditorNew");
    auto* plans = s.field<QComboBox>("planEditorPlans");
    const int row = plans->findData(saved);
    QVERIFY(row > 0);
    plans->setCurrentIndex(row);
    emit plans->activated(row);
    QVERIFY(tempo->isChecked());
    QVERIFY2(s.line().endsWith(values), qPrintable(s.line()));
    const QString attempt = s.flow->attempt();
    s.approveUsesTheEditor();
    if (QTest::currentTestFailed()) return;
    const orch::PlanDraft used = s.approved(attempt);
    QCOMPARE(used.brief.tempoBpm, 96);
    QCOMPARE(used.brief.meterNumerator, 6);
    QCOMPARE(used.brief.meterDenominator, 8);
}

void TestPlanEditThirdValue::lineNamesEachValue() {
    QTemporaryDir dir;
    AtReview s(dir);
    QCOMPARE(s.line(), QStringLiteral("Approve uses the AI's plan as it came.") + differ(kTempoBrief + "; " + kMeterBrief + "; " + kKeyBrief));
    s.tempo(110);
    s.meterBox()->click();
    QVERIFY2(s.line().endsWith(differ(QStringLiteral("tempo 110 (yours, from the Plan editor); ") + kMeterPlan + "; " + kKeyBrief)), qPrintable(s.line()));
    s.press("aiSongPrimary");
    const QString status = s.status();
    QVERIFY2(status.contains(QStringLiteral("tempo 110: your value from the Plan editor. meter 4/4: the plan's value (chosen). key C major: the brief's value (kept).")),
             qPrintable(status));
    s.flow->waitForIdle();
    Studio::settle();
}

MG_QTEST_MAIN(test_plan_edit_third_value, TestPlanEditThirdValue)
#include "test_plan_edit_third_value.moc"
