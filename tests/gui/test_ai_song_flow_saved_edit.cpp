// MG-3985: approving an AI plan uses what the Plan editor shows, saved or not and also after a restart. With another plan, or a
// saved one that can't be used, approval stops, says why, stores nothing and sends nothing. Everything goes through the
// buttons of the window (offscreen) over a song in a temporary folder; the provider is a scripted mock.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QtTest>

#include "ai_plan_studio.h"

using namespace ai_plan;

namespace {

const QString kAsItCame = QStringLiteral("Approve uses the AI's plan as it came.");
const QString kChanged = QStringLiteral("Approve uses the AI's plan with your changes in the Plan editor. They are not saved.");
QString savedLine(const char* name) { return QStringLiteral("Approve uses your saved plan \"%1\", made from this AI plan.").arg(name); }
QString savedChangedLine(const char* name) {
    return QStringLiteral("Approve uses your saved plan \"%1\", made from this AI plan, with your later changes. They are not saved.").arg(name);
}
QString otherPlan(const char* name) {
    return QStringLiteral("the Plan editor holds \"%1\", which was not made from the AI plan in review. Choose File > Compose with AI to bring "
                          "the AI's plan back.").arg(name);
}

}  // namespace

class TestAiSongFlowSavedEdit : public QObject {
    Q_OBJECT
private slots:
    void savedEditIsUsed();
    void changeAfterSaveIsUsed();
    void unsavedAndUntouched();
    void alternativeIsUsed();
    void anotherPlanStops();
    void earlierAiPlanIsAnotherPlan();
    void unusableSavedPlanStops();
    void unreadableSavedPlanStops();
    void editPlanOpensTheAiDraft();
    void savedEditSurvivesARestart();
    void editorMadeDuringReviewShowsThePlan();
    void lineNamesThePlan();
    void composeAgainKeepsTheEditor();
};

void TestAiSongFlowSavedEdit::savedEditIsUsed() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.setName("Longer");
    s.press("planEditorSave");
    QVERIFY(!s.editor().currentPlanId().isEmpty());
    QCOMPARE(s.line(), savedLine("Longer"));
    s.approveUsesTheEditor();
    QCOMPARE(s.bars(1), 12);
}

void TestAiSongFlowSavedEdit::changeAfterSaveIsUsed() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.setName("Longer");
    s.press("planEditorSave");
    s.setBars(0, 4);
    QCOMPARE(s.line(), savedChangedLine("Longer"));
    s.approveUsesTheEditor();
    QCOMPARE(s.bars(0), 4);
    QCOMPARE(s.bars(1), 12);
}

void TestAiSongFlowSavedEdit::unsavedAndUntouched() {
    for (const bool changed : {true, false}) {
        QTemporaryDir dir;
        Studio s(dir);
        s.askForPlan();
        QVERIFY(s.editor().draft() == s.flow->proposal()->draft);
        if (changed) s.setBars(1, 12);
        QCOMPARE(s.line(), changed ? kChanged : kAsItCame);
        s.approveUsesTheEditor();
        QCOMPARE(s.bars(1), changed ? 12 : 8);
    }
}

void TestAiSongFlowSavedEdit::alternativeIsUsed() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.press("planEditorSave");
    s.field<QLineEdit>("planEditorAlternativeName")->setText("Second idea");
    s.press("planEditorAlternative");
    QCOMPARE(s.line(), savedLine("Second idea"));
    s.approveUsesTheEditor();
    QCOMPARE(s.bars(1), 12);
}

void TestAiSongFlowSavedEdit::anotherPlanStops() {
    QTemporaryDir dir;
    Studio s(dir);
    // A plan of the person's own, saved before there is an AI plan. It has no id, like a plan from an older version.
    s.press("planEditorNew");
    s.setName("Mine");
    s.setBars(0, 6);
    s.press("planEditorSave");
    const QString mine = s.editor().currentPlanId();
    s.askForPlan();
    QCOMPARE(s.line(), kAsItCame);
    s.setBars(1, 12);
    s.setName("Longer");
    s.press("planEditorSave");

    QVERIFY(s.editor().openPlan(mine));
    s.approveStops(otherPlan("Mine"));
    s.press("planEditorNew");
    s.approveStops(otherPlan("Plan"));
    QVERIFY(qobject_cast<BriefPanel*>(s.tab("brief"))->planSong());  // "Plan song" of the Brief tab
    Studio::settle();
    QVERIFY(s.line().startsWith(QStringLiteral("Approve is not possible yet: the Plan editor holds")));

    // The way back that the reason names.
    s.composeWithAi();
    QCOMPARE(s.line(), savedLine("Longer"));
    QCOMPARE(s.mock->calls(), 1);
    s.approveUsesTheEditor();
    QCOMPARE(s.bars(1), 12);
}

void TestAiSongFlowSavedEdit::earlierAiPlanIsAnotherPlan() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.setName("Longer");
    s.press("planEditorSave");
    const QString longer = s.editor().currentPlanId();
    s.press("aiSongNewPlan");  // the AI is asked for a new plan
    s.flow->waitForIdle();
    Studio::settle();
    QCOMPARE(s.mock->calls(), 2);
    QCOMPARE(s.line(), kAsItCame);
    QCOMPARE(s.bars(1), 8);
    QVERIFY(s.editor().openPlan(longer));  // saved from the first AI plan
    s.approveStops(otherPlan("Longer"));
}

void TestAiSongFlowSavedEdit::unusableSavedPlanStops() {
    const QString rejected = QStringLiteral("you rejected \"Longer\". Save it again to use it, or choose Edit plan in the Plan card for the AI's own plan.");
    const QString started = QStringLiteral("\"Longer\" already started a session. Choose Edit plan in the Plan card for the AI's own plan.");
    for (const bool reject : {true, false}) {
        QTemporaryDir dir;
        Studio s(dir);
        s.askForPlan();
        s.setBars(1, 12);
        s.setName("Longer");
        s.press("planEditorSave");
        s.press(reject ? "planEditorReject" : "planEditorStart");
        s.approveStops(reject ? rejected : started);
        s.composeWithAi();  // the same after the page was opened again: no older or other plan is taken
        s.approveStops(reject ? rejected : started);
        if (reject) {
            s.press("planEditorSave");
            QCOMPARE(s.line(), savedLine("Longer"));
            QCOMPARE(s.bars(1), 12);
        } else {
            s.press("planCardEdit");
            QCOMPARE(s.line(), kAsItCame);
            QCOMPARE(s.bars(1), 8);
        }
        s.approveUsesTheEditor();
    }
}

void TestAiSongFlowSavedEdit::unreadableSavedPlanStops() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.setName("Longer");
    s.press("planEditorSave");
    {  // a later plan of the same AI plan whose content is missing
        ws::IdGenerator ids;
        const auto id = ids.next<ws::IdKind::Event>().take();
        Json p = Json::object();
        p["schema"] = Json(orch::kPlanEventSchema);
        p["plan"] = Json(id.str());
        p["hash"] = Json(orch::planDraftHash(orch::PlanDraft{}));
        p["parent"] = Json();
        p["name"] = Json("Lost");
        p["actor"] = Json("user");
        p["aiPlan"] = Json(s.flow->attempt().toStdString());
        auto tx = s.svc().store().write().take();
        const ws::UtcTime later{ws::utcNow().ms + 60000};
        QVERIFY(tx->appendEvent(ws::EventRecord{id, orch::kPlanRevisionEvent, s.svc().info().id.str(), p.dump(), later}).ok());
        QVERIFY(tx->commit().ok());
    }
    s.press("planEditorNew");
    s.composeWithAi();
    QVERIFY2(s.line().startsWith(QStringLiteral("Approve is not possible yet: your saved plan of this AI plan can't be read (")), qPrintable(s.line()));
    s.approveStops(s.line().mid(QStringLiteral("Approve is not possible yet: ").size()));
    s.press("planCardEdit");
    QCOMPARE(s.line(), kAsItCame);
    s.approveUsesTheEditor();
}

void TestAiSongFlowSavedEdit::editPlanOpensTheAiDraft() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    // While the editor holds the AI plan, Edit plan only shows it.
    s.setBars(1, 12);
    s.press("planCardEdit");
    QCOMPARE(s.bars(1), 12);
    QCOMPARE(s.line(), kChanged);
    // With another plan in it, the AI's stored plan is opened, field for field.
    s.press("planEditorNew");
    s.press("planCardEdit");
    QVERIFY(s.editor().draft() == s.flow->proposal()->draft);
    QCOMPARE(s.line(), kAsItCame);
    // A card that shows something else opens what it shows, and that is another plan.
    s.press("planCardPreview");
    s.press("planCardEdit");
    QVERIFY2(s.line().startsWith(QStringLiteral("Approve is not possible yet: the Plan editor holds")), qPrintable(s.line()));
}

void TestAiSongFlowSavedEdit::savedEditSurvivesARestart() {
    QTemporaryDir dir;
    {
        Studio s(dir);
        s.askForPlan();
        s.setBars(1, 12);
        s.setName("Longer");
        s.press("planEditorSave");
        const QString longer = s.editor().currentPlanId();
        s.field<QLineEdit>("planEditorAlternativeName")->setText("Second idea");
        s.press("planEditorAlternative");
        QVERIFY(s.editor().openPlan(longer));
        s.setBars(1, 16);
        QTest::qWait(5);  // a later time for the last save
        s.press("planEditorSave");
        s.setBars(0, 2);  // never saved
    }
    Studio s(dir);
    QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
    QCOMPARE(s.line(), savedLine("Longer"));  // saved last, although the other plan is newer
    QCOMPARE(s.bars(0), 8);
    QCOMPARE(s.bars(1), 16);
    QCOMPARE(s.mock->calls(), 0);
    s.approveUsesTheEditor();

    // Without a saved plan the AI's own comes back, and the line says so.
    QTemporaryDir plain;
    {
        Studio t(plain);
        t.askForPlan();
        t.setBars(1, 12);
    }
    Studio t(plain);
    QCOMPARE(t.line(), kAsItCame);
    QCOMPARE(t.bars(1), 8);
}

// The composer's panels are made only when they are needed. A Plan editor that is made while an AI plan is already in review shows that
// plan, not the brief, and the page's line follows it.
void TestAiSongFlowSavedEdit::editorMadeDuringReviewShowsThePlan() {
    for (const bool saved : {false, true}) {
        QTemporaryDir dir;
        {
            Studio s(dir);
            s.askForPlan();
            if (saved) {
                s.setBars(1, 12);
                s.setName("Longer");
                s.press("planEditorSave");
            }
        }
        Studio s(dir, true);
        auto* host = qobject_cast<WorkspacePanelHost*>(s.tab("plan_editor"));
        QVERIFY(host && !host->panel());  // precondition: the plan is in review and there is no editor yet
        QCOMPARE(s.flow->step(), composer::AiFlowStep::Review);
        (void)s.editor();  // made now, as when its tab is opened
        Studio::settle();
        QCOMPARE(s.editor().draft().sections.size(), std::size_t(2));
        QCOMPARE(s.bars(0), 8);
        QCOMPARE(s.bars(1), saved ? 12 : 8);
        QCOMPARE(s.line(), saved ? savedLine("Longer") : kAsItCame);
        QCOMPARE(s.mock->calls(), 0);
        s.approveUsesTheEditor();
    }
}

void TestAiSongFlowSavedEdit::lineNamesThePlan() {
    QTemporaryDir dir;
    Studio s(dir);
    QVERIFY(s.line().isEmpty());
    composer::SongBrief b;
    b.tempo = 84;  // the plan says 96
    s.askForPlan(b);
    const QString boxes = QStringLiteral(" Where brief and plan differ: tempo 84 (the brief's).");
    QCOMPARE(s.line(), kAsItCame + boxes);
    auto* kind = s.field<QCheckBox>("planEditorKindBass");  // a field that isn't a text
    kind->click();
    QCOMPARE(s.line(), kChanged + boxes);
    kind->click();  // undone: nothing is changed any more
    QCOMPARE(s.line(), kAsItCame + boxes);
    s.field<QLineEdit>("planEditorName")->setText(QString(40, QChar(0x00FC)));  // 80 bytes: a Save that is refused keeps the link
    s.press("planEditorSave");
    QVERIFY(s.editor().currentPlanId().isEmpty());
    QCOMPARE(s.line(), kChanged + boxes);
    s.setName("Mine now");
    s.press("planEditorSave");
    QCOMPARE(s.line(), savedLine("Mine now") + boxes);
    QCOMPARE(s.w->findChild<QLabel*>("aiSongReviewLine")->textFormat(), Qt::PlainText);
}

void TestAiSongFlowSavedEdit::composeAgainKeepsTheEditor() {
    QTemporaryDir dir;
    Studio s(dir);
    s.askForPlan();
    s.setBars(1, 12);
    s.composeWithAi();
    QCOMPARE(s.bars(1), 12);
    QCOMPARE(s.line(), kChanged);
    s.setName("Longer");
    s.press("planEditorSave");
    s.setBars(0, 4);
    s.composeWithAi();
    QCOMPARE(s.bars(0), 4);
    QCOMPARE(s.line(), savedChangedLine("Longer"));
    QCOMPARE(s.mock->calls(), 1);
    s.approveUsesTheEditor();
}

MG_QTEST_MAIN(test_ai_song_flow_saved_edit, TestAiSongFlowSavedEdit)
#include "test_ai_song_flow_saved_edit.moc"
