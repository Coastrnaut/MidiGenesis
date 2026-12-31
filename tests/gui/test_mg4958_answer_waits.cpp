// MG-4958: the panels alone, on a song in memory: the branch of an answer is gone, a question is open during a switch, an answer to
// a question is judged against its own branch, and an edit window stays with the branch of its candidate. The AI is a stand-in.
#include "mg_test_main.h"
#include <QLabel>
#include <QPointer>
#include <QtTest>

#include <optional>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "candidate_edit_window.h"
#include "candidate_flow_panel.h"
#include "document.h"
#include "mg4958_song.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
using namespace mg4958;

namespace {
struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(bool chart = true) {
        svc.emplace(ws::WorkspaceService::create(store, "waits").take());
        made = chart ? twoChartBranches(*svc) : twoNoteBranches(*svc);
    }
    bool removeIdea() {
        const auto all = svc->branches();
        auto tx = store.write();
        if (!all.ok() || !tx.ok()) return false;
        for (const auto& b : all.value())
            if (b.name == "idea" && !tx.value()->deleteBranch(b.id).ok()) return false;
        return tx.value()->commit().ok();
    }
    bool made = false;
};
}  // namespace

class TestMg4958AnswerWaits : public QObject {
    Q_OBJECT
private slots:
    // In a song with one branch there is nothing to mix up: the scope stands alone, as before.
    void oneBranchIsNotNamed() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "one").take();
        AiVerbPanel panel(svc, "main");
        const auto* scope = panel.findChild<QLabel*>("aiVerbScope");
        QVERIFY(scope);
        for (const auto verb : {v::Verb::Create, v::Verb::Ask, v::Verb::GlobalChange}) {
            panel.setVerb(verb);
            QCOMPARE(scope->text(), panel.scopeText());
        }
    }

    void itsBranchIsGone_data() {
        QTest::addColumn<bool>("newSong");
        QTest::newRow("a section change") << false;
        QTest::newRow("a new song") << true;
    }
    void itsBranchIsGone() {
        QFETCH(bool, newSong);
        Song s;
        QVERIFY(s.made);
        const std::string answer = newSong ? fixture("replies/create_valid.txt") : halfTimeReply(*s.svc, "idea"), main = head(*s.svc, "main");
        AiVerbPanel panel(*s.svc, "idea");
        panel.setReplyQuestionRunner([](const QString&) { return true; });
        auto ai = std::make_shared<StandIn>(answer, true);
        ai->held = true;
        panel.setTransport(ai);
        panel.setVerb(newSong ? v::Verb::Create : v::Verb::SectionEdit);
        if (!newSong) panel.setSelection(drums(*s.svc, "idea"));
        panel.setSentence(newSong ? "an industrial metal song at 140 BPM with a half-time bridge" : kHalfTime);
        QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(ai->sends.load(), 1, 10000);
        panel.setBranch("main");
        QVERIFY(s.removeIdea());
        ai->held = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY2(panel.statusText().startsWith("This answer was made for a branch that this song no longer has, so it can't be applied. "
                                               "You can show, copy, save or delete it."),
                 qPrintable(panel.statusText()));
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY(!panel.applyResult());
        QVERIFY(panel.hasKeptReply());
        QCOMPARE(panel.keptReplyText().toStdString(), answer);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
        QVERIFY(!panel.confirmSend());
        QCOMPARE(ai->sends.load(), 1);
        QCOMPARE(head(*s.svc, "main"), main);
    }

    void anOpenQuestionGoesWithItsBranch() {
        Song s;
        QVERIFY(s.made);
        AiVerbPanel panel(*s.svc, "idea");
        auto ai = std::make_shared<StandIn>("It has 8 bars.");
        panel.setTransport(ai);
        panel.setVerb(v::Verb::Ask);
        panel.setSentence("make the chorus louder");
        QVERIFY(panel.prepare());
        QCOMPARE(panel.questionChoices().size(), 2);
        panel.setBranch("main");
        QVERIFY(panel.questionChoices().isEmpty());
        QVERIFY(!panel.answerQuestion(1));
        QVERIFY(!panel.confirmSend());
        QCOMPARE(panel.statusText(), kPrepareAgain);
        QCOMPARE(ai->sends.load(), 0);
    }

    void anAnswerIsJudgedAgainstItsOwnBranch() {
        Song s;
        QVERIFY(s.made);
        AiVerbPanel panel(*s.svc, "idea");
        auto ai = std::make_shared<StandIn>("It has 5 sections.");
        ai->held = true;
        panel.setTransport(ai);
        panel.setVerb(v::Verb::Ask);
        panel.setSentence("how many bars has the song");
        QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(ai->sends.load(), 1, 10000);
        panel.setBranch("main");
        ai->held = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes().back().kind, std::string("answered"));
        QCOMPARE(panel.outcomes().back().code, std::string());  // not "older version"
        QVERIFY(!panel.answerText().isEmpty());
    }

    void theEditWindowStaysOnItsBranch() {
        Song s(false);
        QVERIFY(s.made);
        const std::string parent = keepRaised(*s.svc, "idea", 2);
        QVERIFY(!parent.empty());
        CandidateFlowPanel panel(*s.svc, "idea");
        QCOMPARE(panel.rowCount(), 1);
        panel.selectRow(0);
        QVERIFY2(panel.editSelectedAsChild(), qPrintable(panel.statusText()));
        QPointer<CandidateEditWindow> window = panel.editWindow();
        QVERIFY(window);
        panel.setBranch("main");
        QCOMPARE(panel.rowCount(), 0);
        Composition c = window->document()->comp();
        for (auto& n : c.tracks[0].notes)
            if (n.start == 1920) n.pitch += 1;
        window->document()->setComposition(c, "edit");
        const QString child = window->keepAsChild();
        QVERIFY2(!child.isEmpty(), qPrintable(window->statusText()));
        QCOMPARE(panel.rowCount(), 0);
        panel.setBranch("idea");
        QCOMPARE(panel.rowCount(), 2);
    }
};

MG_QTEST_MAIN(test_mg4958_answer_waits, TestMg4958AnswerWaits)
#include "test_mg4958_answer_waits.moc"
