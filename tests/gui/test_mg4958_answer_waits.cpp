// MG-4958: the panels alone, on a song in memory: the branch of an answer is gone, a question is open during a switch, an answer to
// a question is judged against its own branch, an edit window stays with the branch of its candidate, and an answer that waits for its
// branch is untouched by a request on another one. The AI is a stand-in.
#include "mg_test_main.h"
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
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

const char* const kNewSong = "an industrial metal song at 140 BPM with a half-time bridge";
const char* const kFiveSections = "It has 5 sections.";

// Asks for a change of the drums, or for a new song, on the branch in front.
bool send(AiVerbPanel& panel, ws::WorkspaceService& svc, const char* branch, bool newSong) {
    panel.setVerb(newSong ? v::Verb::Create : v::Verb::SectionEdit);
    if (!newSong) panel.setSelection(drums(svc, branch));
    panel.setSentence(newSong ? kNewSong : kHalfTime);
    return panel.prepare() && panel.confirmSend();
}
bool prepareAsk(AiVerbPanel& panel) {
    panel.setVerb(v::Verb::Ask);
    panel.setSentence("how many sections has the song");
    return panel.prepare();
}
bool ended(AiVerbPanel& panel) {
    return QTest::qWaitFor([&] { return !panel.busy(); }, 10000);
}
bool declined(const AiVerbPanel& panel) {
    for (const auto& o : panel.outcomes())
        if (o.kind == "declined") return true;
    return false;
}
// The line that names the branches whose answers wait in the tab; empty when it isn't shown.
QString waitingLine(const AiVerbPanel& panel) {
    const auto* line = panel.findChild<QLabel*>("aiVerbWaiting");
    return line && !line->isHidden() ? line->text() : QString();
}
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

    // The answer had arrived and waits on the screen; then its branch goes. It can be shown, copied and deleted, as the tab says.
    void itsBranchGoesBeforeTheSwitch() {
        Song s;
        QVERIFY(s.made);
        const std::string answer = halfTimeReply(*s.svc, "idea");
        AiVerbPanel panel(*s.svc, "idea");
        panel.setReplyQuestionRunner([](const QString&) { return true; });
        panel.setTransport(std::make_shared<StandIn>(answer, true));
        QVERIFY2(send(panel, *s.svc, "idea", false), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        QVERIFY(s.removeIdea());
        panel.setBranch("main");
        QVERIFY2(panel.statusText().startsWith("This answer was made for a branch that this song no longer has"), qPrintable(panel.statusText()));
        QCOMPARE(panel.keptReplyText().toStdString(), answer);
        QVERIFY(!panel.answerBox()->findChild<QPushButton*>("aiVerbReplyCopy")->isHidden());
        QVERIFY(!panel.applyResult());
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
    }

    // Closeout reading 39, M1: a request on another branch used to drop the paid answer and to record it as declined.
    void aRequestElsewhereLeavesTheAnswerAlone_data() {
        QTest::addColumn<bool>("newSong");
        QTest::addColumn<bool>("onDisk");
        QTest::newRow("Claude API, a section change") << false << true;
        QTest::newRow("Claude API, a new song") << true << true;
        QTest::newRow("Claude Code, a section change") << false << false;
        QTest::newRow("Claude Code, a new song") << true << false;
    }
    void aRequestElsewhereLeavesTheAnswerAlone() {
        QFETCH(bool, newSong);
        QFETCH(bool, onDisk);
        QTemporaryDir dir;
        Song s;
        QVERIFY(s.made);
        const std::string answer = newSong ? fixture("replies/create_valid.txt") : halfTimeReply(*s.svc, "idea");
        const std::string main = head(*s.svc, "main"), idea = head(*s.svc, "idea");
        AiVerbPanel panel(*s.svc, "idea");
        int questions = 0;
        panel.setReplyQuestionRunner([&](const QString&) { return ++questions > 0; });
        auto ai = std::make_shared<StandIn>(answer, true);
        ai->answerTo = [answer](const v::VerbRequest& r) { return r.verb == v::Verb::Ask ? std::string(kFiveSections) : answer; };
        if (onDisk) ai->file = dir.filePath("answer.txt").toStdString();
        panel.setTransport(ai);
        QVERIFY2(send(panel, *s.svc, "idea", newSong), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
        ai->file.clear();

        panel.setBranch("main");
        QCOMPARE(panel.statusText(), kResultOfIdea);
        for (const char* name : {"aiVerbReplyShow", "aiVerbReplyCopy", "aiVerbReplyDelete"})  // so the sentence doesn't name them
            QVERIFY(panel.answerBox()->findChild<QPushButton*>(name)->isHidden());
        QVERIFY(!panel.answerBox()->findChild<QPushButton*>("aiAnswerSave")->isHidden());
        QVERIFY2(prepareAsk(panel), qPrintable(panel.statusText()));
        QCOMPARE(questions, 0);  // nothing is lost, so nothing is asked
        QVERIFY(panel.outcomes().empty());
        if (!newSong) {
            const auto flow = orch::CandidateFlow::open(*s.svc, "idea");
            QVERIFY(flow.ok());
            QCOMPARE(flow.value().list().size(), std::size_t{1});
            QVERIFY(flow.value().discarded().empty());
        }
        QVERIFY2(waitingLine(panel).contains("idea"), qPrintable(waitingLine(panel)));
        QVERIFY2(panel.confirmSend(), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        QCOMPARE(ai->sends.load(), 2);
        QVERIFY2(panel.answerText().contains("5 sections"), qPrintable(panel.answerText()));
        QCOMPARE(questions, 0);

        panel.setBranch("idea");  // the way back
        QCOMPARE(panel.answerBox()->bytes(), answer);
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
        QVERIFY(panel.answerText().isEmpty());
        QVERIFY2(waitingLine(panel).contains("main"), qPrintable(waitingLine(panel)));
        panel.setBranch("main");  // the answer about main is there as well
        QCOMPARE(panel.answerBox()->bytes(), std::string(kFiveSections));
        QVERIFY(panel.answerText().contains("5 sections"));
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY(!panel.applyResult());
        panel.setBranch("idea");
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QCOMPARE(panel.outcomes().back().kind, std::string("applied"));
        QCOMPARE(panel.outcomes().back().callRecordId, std::string("stand-in-1"));
        QVERIFY(!declined(panel));
        QCOMPARE(ai->sends.load(), 2);
        QCOMPARE(questions, 0);
        QCOMPARE(head(*s.svc, "main"), main);
        QVERIFY(head(*s.svc, "idea") != idea);
    }

    void twoAnswersWaitForTheirBranches_data() {
        QTest::addColumn<bool>("whileAway");
        QTest::newRow("both arrive on their own branch") << false;
        QTest::newRow("the second arrives while the first branch is in front") << true;
    }
    void twoAnswersWaitForTheirBranches() {
        QFETCH(bool, whileAway);
        Song s;
        QVERIFY(s.made);
        const std::string forMain = halfTimeReply(*s.svc, "main"), forIdea = halfTimeReply(*s.svc, "idea");
        const std::string main = head(*s.svc, "main"), idea = head(*s.svc, "idea"), mainId = s.svc->snapshot("main").value().branch.id.str();
        AiVerbPanel panel(*s.svc, "idea");
        int questions = 0;
        panel.setReplyQuestionRunner([&](const QString&) { return ++questions > 0; });
        auto ai = std::make_shared<StandIn>("", true);
        ai->answerTo = [=](const v::VerbRequest& r) { return r.branch == mainId ? forMain : forIdea; };
        panel.setTransport(ai);
        QVERIFY2(send(panel, *s.svc, "idea", false), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        panel.setBranch("main");
        ai->held = whileAway;
        QVERIFY2(send(panel, *s.svc, "main", false), qPrintable(panel.statusText()));
        if (whileAway) {
            QTRY_COMPARE_WITH_TIMEOUT(ai->sends.load(), 2, 10000);
            panel.setBranch("idea");
            QVERIFY(!panel.applyResult());  // nothing changes places while a request runs
            ai->held = false;
        }
        QVERIFY(ended(panel));
        if (!whileAway) {
            QCOMPARE(panel.answerBox()->bytes(), forMain);
            QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
            panel.setBranch("idea");
        }
        QCOMPARE(panel.answerBox()->bytes(), forIdea);
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
        QVERIFY2(waitingLine(panel).contains("main"), qPrintable(waitingLine(panel)));
        panel.setBranch("main");
        QCOMPARE(panel.answerBox()->bytes(), forMain);
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QVERIFY(head(*s.svc, "main") != main);
        QCOMPARE(head(*s.svc, "idea"), idea);
        panel.setBranch("idea");
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QVERIFY(head(*s.svc, "idea") != idea);
        QVERIFY(waitingLine(panel).isEmpty());
        QCOMPARE(panel.outcomes().size(), std::size_t{2});
        QCOMPARE(panel.outcomes()[0].callRecordId, std::string("stand-in-2"));
        QCOMPARE(panel.outcomes()[1].callRecordId, std::string("stand-in-1"));
        QVERIFY(!declined(panel));
        QCOMPARE(ai->sends.load(), 2);
        QCOMPARE(questions, 0);
    }

    // The only copy of a new song is in the tab: closing asks about it, also while it waits for its branch.
    void closingAsksAboutAnAnswerThatWaits() {
        Song s;
        QVERIFY(s.made);
        AiVerbPanel panel(*s.svc, "idea");
        int questions = 0;
        bool yes = false;
        panel.setReplyQuestionRunner([&](const QString&) { return ++questions, yes; });
        panel.setTransport(std::make_shared<StandIn>(fixture("replies/create_valid.txt"), true));
        QVERIFY2(send(panel, *s.svc, "idea", true), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        panel.setBranch("main");
        (void)prepareAsk(panel);
        QCOMPARE(questions, 0);
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(questions, 1);
        panel.setBranch("idea");  // the person went back: it is all there, and the text prepared for main wasn't sent
        QVERIFY2(panel.statusText().startsWith(kPrepareAgain), qPrintable(panel.statusText()));
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
        panel.setBranch("main");
        (void)prepareAsk(panel);
        yes = true;
        QVERIFY(panel.mayLoseReply());
        QCOMPARE(questions, 2);
    }

    void itsBranchGoesWhileItWaits() {
        Song s;
        QVERIFY(s.made);
        const std::string answer = halfTimeReply(*s.svc, "idea"), main = head(*s.svc, "main");
        AiVerbPanel panel(*s.svc, "idea");
        panel.setReplyQuestionRunner([](const QString&) { return true; });
        auto ai = std::make_shared<StandIn>(answer, true);
        ai->answerTo = [answer](const v::VerbRequest& r) { return r.verb == v::Verb::Ask ? std::string(kFiveSections) : answer; };
        panel.setTransport(ai);
        QVERIFY2(send(panel, *s.svc, "idea", false), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        panel.setBranch("main");
        QVERIFY2(prepareAsk(panel) && panel.confirmSend(), qPrintable(panel.statusText()));
        QVERIFY(ended(panel));
        QVERIFY(s.removeIdea());
        panel.cancelResult();  // the answer about main; its place is free now
        QVERIFY2(panel.statusText().startsWith("This answer was made for a branch that this song no longer has"), qPrintable(panel.statusText()));
        QCOMPARE(panel.keptReplyText().toStdString(), answer);
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY(!panel.applyResult());
        QVERIFY(waitingLine(panel).isEmpty());
        QCOMPARE(ai->sends.load(), 2);
        QCOMPARE(head(*s.svc, "main"), main);
    }

    // Closeout reading 39, M2: the request is gone when the question returns.
    void aSwitchDuringAQuestionSendsNothing_data() {
        QTest::addColumn<bool>("imported");
        QTest::newRow("the question about the earlier reply") << false;
        QTest::newRow("the question about an imported song") << true;
    }
    void aSwitchDuringAQuestionSendsNothing() {
        QFETCH(bool, imported);
        Song s;
        QVERIFY(s.made);
        if (imported) {
            Composition c = score(*s.svc, "idea");
            c.metadata["source"] = "smf-import";
            QVERIFY(commitOn(*s.svc, "idea", c));
        }
        AiVerbPanel panel(*s.svc, "idea");
        auto ai = std::make_shared<StandIn>(kFiveSections, true);
        panel.setTransport(ai);
        if (!imported) {
            QVERIFY2(prepareAsk(panel) && panel.confirmSend(), qPrintable(panel.statusText()));
            QVERIFY(ended(panel));
        }
        const int before = ai->sends.load();
        int questions = 0;
        const auto switchAndSayYes = [&](const QString&) {
            ++questions;
            panel.setBranch("main");
            return true;
        };
        panel.setReplyQuestionRunner(switchAndSayYes);
        panel.setRightsRunner(switchAndSayYes);
        QVERIFY2(prepareAsk(panel), qPrintable(panel.statusText()));
        QVERIFY(!panel.confirmSend());
        QCOMPARE(questions, 1);
        QVERIFY(ended(panel));
        QCOMPARE(ai->sends.load(), before);
        QCOMPARE(panel.statusText(), kPrepareAgain);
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
