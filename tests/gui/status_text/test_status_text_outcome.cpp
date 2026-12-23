// MG-1592: the last step of the AI song flow says how the generation really ended (finished, paused, failed) and names the
// sections with changes waiting for a decision. Text only: nothing is sent or resumed. Offscreen.
#include "mg_test_main.h"
#include <QtTest>

#include "ai_song_flow.h"

using namespace mg;
using mg::gui::AiSongFlow;

class TestStatusTextOutcome : public QObject {
    Q_OBJECT
private slots:
    void lastStepNamesTheRealEnding();
};

void TestStatusTextOutcome::lastStepNamesTheRealEnding() {
    AiSongFlow::GenerationEnd end;
    end.open = 2;
    end.details = "Service text.";
    end.staged = {"melody_specialist 1"};
    const QString finished = AiSongFlow::generationEndText(end);
    QVERIFY2(finished.contains("Step 5 of 5: generation finished") && finished.contains("Service text.") &&
                 finished.contains("Staged per role: melody_specialist 1."), qPrintable(finished));
    QVERIFY(!finished.contains("Did not work") && !finished.contains("Sections with changes"));
    end.waiting = {"verse (bars 9-24): 2"};
    QStringList others;
    for (const auto s : {orch::SessionStatus::BudgetExhausted, orch::SessionStatus::Cancelled, orch::SessionStatus::Failed}) {
        end.status = s;
        end.notRun = s == orch::SessionStatus::BudgetExhausted ? QStringLiteral("Did not work: reviewer.") : QString();
        others << AiSongFlow::generationEndText(end);
        QVERIFY2(!others.last().contains("finished"), qPrintable(others.last()));
    }
    QVERIFY2(others[0].contains("step limit") && others[0].contains("Did not work: reviewer."), qPrintable(others[0]));
    QVERIFY2(others[1].contains("cancelled"), qPrintable(others[1]));
    QVERIFY2(others[2].contains("failed"), qPrintable(others[2]));
    // Paused is not failed, and every ending names the sections that wait.
    for (int i = 0; i < 2; ++i) QVERIFY2(others[i].contains("paused") && !others[i].contains("failed"), qPrintable(others[i]));
    QVERIFY2(!others[2].contains("paused"), qPrintable(others[2]));
    for (const QString& t : others) QVERIFY2(t.contains("Sections with changes waiting: verse (bars 9-24): 2."), qPrintable(t));
}

MG_QTEST_MAIN(test_status_text_outcome, TestStatusTextOutcome)
#include "test_status_text_outcome.moc"
