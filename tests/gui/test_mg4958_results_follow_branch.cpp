// MG-4958: the AI verbs, the kept candidates and the plan editor work on the branch that the studio window shows, and an answer
// waits for the branch it was asked on. Everything here goes through the window and its named controls, so the same file also builds
// on the code before the repair and shows the fault there. Every AI is a stand-in; nothing is sent anywhere. A branch that is gone,
// an open question and the edit window, with the panels alone: test_mg4958_answer_waits.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>
#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "brief_editor.h"
#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "mg4958_song.h"
#include "midigenesis/ai/api_verb_route.h"
#include "plan_editor_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg4958;
namespace ar = mg::ai::apiroute;

namespace {
// The studio window on a song folder with the branches "main" and "idea"; "idea" is in front.
struct Studio {
    QTemporaryDir d;
    QString folder = d.filePath("song");  // a second window gets the folder of the first
    std::unique_ptr<MainWindow> w;

    StudioDocument& doc() { return *w->document(); }
    ws::WorkspaceService& svc() { return *w->document()->workspaceService(); }

    bool show() {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = 0;
        o.audioDevice = false;
        o.workspaceRecoveryPrompt = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = folder;
        w = std::make_unique<MainWindow>(o);
        return doc().workspaceService() != nullptr;
    }
    bool open(bool chart) {
        if (!show()) return false;
        const bool stored = chart ? twoChartBranches(svc()) : twoNoteBranches(svc());
        return stored && doc().followCommittedHead() && doc().switchBranch("idea");
    }
    // The program ends and is started again on the same song.
    bool reopen() {
        w->close();
        w.reset();
        releaseKeptAnswerClaims();
        return show();
    }

    template <class Panel>
    Panel* tab(const char* id) {
        auto* dock = w->findChild<QDockWidget*>("dockComposer");
        auto* tabs = dock ? dock->findChild<QTabWidget*>("composerTabs") : nullptr;
        for (int i = 0; tabs && i < tabs->count(); ++i) {
            if (tabs->widget(i)->property("mgTab").toString() != QLatin1String(id)) continue;
            auto* host = qobject_cast<WorkspacePanelHost*>(tabs->widget(i));
            if (!host) host = tabs->widget(i)->findChild<WorkspacePanelHost*>();
            QWidget* panel = host ? host->ensurePanel() : nullptr;
            if (!panel) return nullptr;
            if (auto* p = qobject_cast<Panel*>(panel)) return p;
            return panel->findChild<Panel*>();
        }
        return nullptr;
    }
};

void askForHalfTime(AiVerbPanel& panel, ws::WorkspaceService& svc, std::shared_ptr<VerbTransport> ai) {
    panel.setTransport(std::move(ai));
    panel.setVerb(v::Verb::SectionEdit);
    panel.setSelection(drums(svc, "idea"));
    panel.setSentence(kHalfTime);
}

bool resultShown(AiVerbPanel& panel) {
    return QTest::qWaitFor([&] { return !panel.busy() && panel.preview()->applyEnabled(); }, 10000);
}

// Empty when `text` holds the music of `own` and none that only `other` has; else what is wrong.
std::string wrongMusic(const std::string& text, const char* const (&own)[2], const char* const (&other)[2]) {
    for (const char* m : own)
        if (text.find(m) == std::string::npos) return std::string("not there: ") + m + "\n" + text;
    for (const char* m : other)
        if (text.find(m) != std::string::npos) return std::string("of the other branch: ") + m + "\n" + text;
    return {};
}

// The Claude API route with a scripted provider that is reported as a real one, so its answers count as paid. Nothing real is called.
class Paid : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    bool isMock() const override { return false; }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++arrived;
        for (int i = 0; i < 2000 && held; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return ScriptedModelProvider::send(r);
    }
    std::atomic<bool> held{false};  // the answer waits, at most 20 seconds
    std::atomic<int> arrived{0};
};
std::shared_ptr<Paid> paid(std::vector<std::string> texts) {
    std::vector<ai::StructuredResponse> script;
    for (std::string& t : texts) {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = std::move(t);
        r.stopReason = ai::StopReason::EndTurn;
        r.requestId = "req-stand-in";
        r.usage.reported = true;
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 2000;
        script.push_back(std::move(r));
    }
    return std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::move(script));
}
std::shared_ptr<ApiRouteVerbTransport> apiTransport(std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = std::filesystem::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return std::make_shared<ApiRouteVerbTransport>(ar::ApiVerbRoute::create(std::move(p), std::move(o)).value(),
                                                   [](const ar::Preview&, const QString&) { return true; });
}
// The answer for `branch` is stored, and the program ends before any tab has it.
bool answerLeftBehind(ws::WorkspaceService& svc, const QString& folder, const char* branch = "idea") {
    const Composition base = score(svc, branch);
    auto t = apiTransport(paid({halfTimeReply(svc, branch)}), folder);
    t->setProject(svc.info().id.str());
    t->setSongStored(true);
    const VerbSendResult r = t->send(halfTimeRequest(svc, branch, base));
    return r.ok && r.replyFileComplete;
}
}  // namespace

class TestMg4958ResultsFollowBranch : public QObject {
    Q_OBJECT
private slots:
    void theAiGetsTheSongInTheWindow_data() {
        QTest::addColumn<bool>("switched");
        QTest::newRow("another branch from the start") << false;
        QTest::newRow("a switch after the tab was built") << true;
    }
    void theAiGetsTheSongInTheWindow() {
        QFETCH(bool, switched);
        Studio s;
        QVERIFY(s.open(true));
        if (switched) QVERIFY(s.doc().switchBranch("main"));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        auto ai = std::make_shared<StandIn>("It has 5 sections.");
        panel->setTransport(ai);
        panel->setVerb(v::Verb::Ask);
        panel->setSentence("how many bars has the song");
        if (switched) {  // the control: the main line is asked about while it is in front
            QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
            QCOMPARE(wrongMusic(panel->outboundText().toStdString(), kMainOnly, kIdeaOnly), std::string());
            QVERIFY(s.doc().switchBranch("idea"));
        }
        QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
        const std::string shown = panel->outboundText().toStdString();
        QCOMPARE(wrongMusic(shown, kIdeaOnly, kMainOnly), std::string());
        QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QCOMPARE(ai->sends.load(), 1);
        QCOMPARE(ai->asked, shown);
    }

    // The branch stands beside the scope of the request before the person presses Send, and as long as the request runs or its
    // answer waits it is the branch the request was made for.
    void theTabNamesTheBranchBeforeTheSend() {
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const auto* scope = panel->findChild<QLabel*>("aiVerbScope");
        QVERIFY(scope);
        auto ai = std::make_shared<StandIn>(halfTimeReply(s.svc(), "idea"));
        ai->held = true;
        askForHalfTime(*panel, s.svc(), ai);
        QVERIFY2(scope->text().endsWith(". Branch: idea"), qPrintable(scope->text()));
        QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
        QVERIFY2(scope->text().endsWith(". Branch: idea"), qPrintable(scope->text()));
        QCOMPARE(ai->sends.load(), 0);
        QVERIFY(s.doc().switchBranch("main"));  // the prepared text is gone; the next request is for main
        QVERIFY2(scope->text().endsWith(". Branch: main"), qPrintable(scope->text()));

        QVERIFY(s.doc().switchBranch("idea"));
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(ai->sends.load(), 1, 10000);
        QVERIFY(s.doc().switchBranch("main"));
        QVERIFY2(scope->text().endsWith(". Branch: idea"), qPrintable(scope->text()));
        ai->held = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QCOMPARE(panel->statusText(), kResultOfIdea);
        QVERIFY2(scope->text().endsWith(". Branch: idea"), qPrintable(scope->text()));
    }

    // A second window on the same song shows another branch: the text prepared in the first one is sent for its own branch.
    void aSecondWindowOnAnotherBranchChangesNothing() {
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        auto ai = std::make_shared<StandIn>(halfTimeReply(s.svc(), "idea"));
        askForHalfTime(*panel, s.svc(), ai);
        QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
        const std::string shown = panel->outboundText().toStdString();
        QCOMPARE(wrongMusic(shown, kIdeaOnly, kMainOnly), std::string());

        Studio second;
        second.folder = s.folder;
        QVERIFY(second.show());
        QVERIFY(second.doc().workspaceReadOnly());  // the first window holds the song
        QVERIFY(second.doc().switchBranch("main"));
        auto* other = second.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(other);
        const auto line = [](AiVerbPanel* p) { return p->findChild<QLabel*>("aiVerbScope")->text(); };
        QVERIFY2(line(other).endsWith(". Branch: main"), qPrintable(line(other)));
        QCOMPARE(s.doc().activeBranch(), QStringLiteral("idea"));
        QVERIFY2(line(panel).endsWith(". Branch: idea"), qPrintable(line(panel)));

        QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
        QVERIFY2(resultShown(*panel), qPrintable(panel->statusText()));
        QCOMPARE(ai->sends.load(), 1);
        QCOMPARE(ai->asked, shown);
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
        QCOMPARE(second.doc().activeBranch(), QStringLiteral("main"));
    }

    void sectionChangeGoesToTheBranchInFront() {
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        askForHalfTime(*panel, s.svc(), std::make_shared<StandIn>(halfTimeReply(s.svc(), "idea")));
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QVERIFY2(resultShown(*panel), qPrintable(panel->statusText()));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
        // the window shows the result
        QCOMPARE(edit::canonicalEventHash(s.doc().comp()), edit::canonicalEventHash(score(s.svc(), "idea")));
        // and the candidate list, to which the tab points for Undo, has it
        auto* kept = s.tab<CandidateFlowPanel>("kept_candidates");
        QVERIFY(kept && kept->refresh());
        QCOMPARE(kept->rowCount(), 1);
    }

    void newSongGoesToTheBranchInFront() {
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const std::string main = head(s.svc(), "main");
        panel->setTransport(std::make_shared<StandIn>(fixture("replies/create_valid.txt")));
        panel->setVerb(v::Verb::Create);
        panel->setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QVERIFY2(resultShown(*panel), qPrintable(panel->statusText()));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QCOMPARE(score(s.svc(), "idea").sections.size(), std::size_t{2});
    }

    void aSwitchBeforeTheRequestLeavesSendsNothing_data() {
        QTest::addColumn<bool>("pressed");
        QTest::newRow("after Prepare") << false;
        QTest::newRow("after Send, before the request leaves") << true;
    }
    void aSwitchBeforeTheRequestLeavesSendsNothing() {
        QFETCH(bool, pressed);
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        auto ai = std::make_shared<StandIn>(halfTimeReply(s.svc(), "idea"));
        askForHalfTime(*panel, s.svc(), ai);
        QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
        bool switched = false;
        const auto toMain = [&] { switched = s.doc().switchBranch("main"); };
        if (pressed) {
            ai->beforeSend = [&] { QMetaObject::invokeMethod(panel, toMain, Qt::BlockingQueuedConnection); };
            QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
        } else {
            toMain();
            (void)panel->confirmSend();
        }
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QVERIFY(switched);
        QCOMPARE(ai->sends.load(), 0);
        QCOMPARE(panel->statusText(), kPrepareAgain);
        QVERIFY2(panel->outboundText().isEmpty(), qPrintable(panel->outboundText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QCOMPARE(head(s.svc(), "idea"), idea);
    }

    void anAnswerOnItsWayWaitsForItsBranch_data() {
        QTest::addColumn<bool>("newSong");
        QTest::newRow("a section change") << false;
        QTest::newRow("a new song") << true;
    }
    void anAnswerOnItsWayWaitsForItsBranch() {
        QFETCH(bool, newSong);
        Studio s;
        QVERIFY(s.open(true));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        const std::string answer = newSong ? fixture("replies/create_valid.txt") : halfTimeReply(s.svc(), "idea");
        auto ai = std::make_shared<StandIn>(answer);
        ai->held = true;
        if (newSong) {
            panel->setTransport(ai);
            panel->setVerb(v::Verb::Create);
            panel->setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        } else {
            askForHalfTime(*panel, s.svc(), ai);
        }
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(ai->sends.load(), 1, 10000);
        QVERIFY(s.doc().switchBranch("main"));
        ai->held = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QCOMPARE(panel->statusText(), kResultOfIdea);
        QVERIFY(!panel->preview()->applyEnabled());
        QVERIFY(!panel->applyResult());
        QCOMPARE(panel->answerBox()->bytes(), answer);
        QCOMPARE(head(s.svc(), "main"), main);
        QCOMPARE(head(s.svc(), "idea"), idea);

        QVERIFY(s.doc().switchBranch("idea"));
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY(s.doc().switchBranch("main"));  // and away once more, with the result on the screen
        QCOMPARE(panel->statusText(), kResultOfIdea);
        QVERIFY(!panel->applyResult());
        QVERIFY(s.doc().switchBranch("idea"));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(ai->sends.load(), 1);
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
    }

    void aStoredAnswerComesBackToItsBranch_data() {
        QTest::addColumn<bool>("mainFirst");
        QTest::newRow("its branch is in front") << false;
        QTest::newRow("main is in front, then a switch") << true;
    }
    void aStoredAnswerComesBackToItsBranch() {
        QFETCH(bool, mainFirst);
        Studio s;
        QVERIFY(s.open(true));
        const QString folder = s.d.filePath("stand-in-answers");
        QVERIFY(answerLeftBehind(s.svc(), folder));
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        QVERIFY(s.reopen());
        QVERIFY(s.doc().switchBranch(mainFirst ? "main" : "idea"));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        auto never = paid({});
        panel->setTransport(apiTransport(never, folder));
        QVERIFY(panel->answerBox()->hasAnswer());
        if (mainFirst) {
            QCOMPARE(panel->statusText(), kOfIdea);
            QVERIFY(!panel->preview()->applyEnabled());
            QVERIFY(s.doc().switchBranch("idea"));
        }
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
        QCOMPARE(never->calls(), 0);
    }

    // The Claude API route keeps each answer in a file. A request on main leaves the answer for "idea" as it is.
    void aRequestOnMainLeavesTheStoredAnswer_data() {
        QTest::addColumn<bool>("reopened");
        QTest::newRow("the answer came in this session") << false;
        QTest::newRow("the answer came back after a restart") << true;
    }
    void aRequestOnMainLeavesTheStoredAnswer() {
        QFETCH(bool, reopened);
        Studio s;
        QVERIFY(s.open(true));
        const QString folder = s.d.filePath("stand-in-answers");
        const std::string answer = halfTimeReply(s.svc(), "idea");
        if (reopened) {
            QVERIFY(answerLeftBehind(s.svc(), folder));
            QVERIFY(s.reopen());
            QVERIFY(s.doc().switchBranch("main"));
        }
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        int questions = 0;
        panel->setReplyQuestionRunner([&](const QString&) { return ++questions > 0; });
        const std::string fiveSections = "It has 5 sections.";
        auto ai = paid(reopened ? std::vector<std::string>{fiveSections} : std::vector<std::string>{answer, fiveSections});
        if (reopened) {
            panel->setTransport(apiTransport(ai, folder));
        } else {
            askForHalfTime(*panel, s.svc(), apiTransport(ai, folder));
            QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
            QVERIFY2(resultShown(*panel), qPrintable(panel->statusText()));
            QVERIFY(s.doc().switchBranch("main"));
        }
        QCOMPARE(panel->statusText(), reopened ? kOfIdea : kResultOfIdea);
        panel->setVerb(v::Verb::Ask);
        panel->setSentence("how many sections has the song");
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QVERIFY2(panel->answerText().contains("5 sections"), qPrintable(panel->statusText()));
        for (const auto& o : panel->outcomes()) QCOMPARE(o.kind, std::string("answered"));

        QVERIFY(s.doc().switchBranch("idea"));
        QCOMPARE(panel->answerBox()->bytes(), answer);
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(ai->calls(), reopened ? 1 : 2);
        QCOMPARE(questions, 0);
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
    }

    // An answer with nothing to apply counts as seen once the tab shows it, not when it is put away for the branch in front.
    void anAnswerNobodySawIsOfferedAgain_data() {
        QTest::addColumn<bool>("declined");
        QTest::addColumn<bool>("backOnMain");
        QTest::newRow("a question, the program ends") << false << false;
        QTest::newRow("a decline, the program ends") << true << false;
        QTest::newRow("a question, seen on main") << false << true;
        QTest::newRow("a decline, seen on main") << true << true;
    }
    void anAnswerNobodySawIsOfferedAgain() {
        QFETCH(bool, declined);
        QFETCH(bool, backOnMain);
        Studio s;
        QVERIFY(s.open(true));
        const QString folder = s.d.filePath("stand-in-answers");
        const std::string ofIdea = halfTimeReply(s.svc(), "idea");
        const std::string ofMain = declined ? fixture("replies/decline.txt") : std::string("It has 5 sections.");
        auto ai = paid({ofIdea, ofMain});
        {
            auto* panel = s.tab<AiVerbPanel>("ai_verbs");
            QVERIFY(panel);
            askForHalfTime(*panel, s.svc(), apiTransport(ai, folder));
            QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
            QVERIFY2(resultShown(*panel), qPrintable(panel->statusText()));
            QVERIFY(s.doc().switchBranch("main"));
            panel->setVerb(declined ? v::Verb::SectionEdit : v::Verb::Ask);
            if (declined) panel->setSelection(drums(s.svc(), "main"));
            panel->setSentence(declined ? QString::fromLatin1(kHalfTime) : QStringLiteral("how many sections has the song"));
            ai->held = true;
            QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
            QTRY_COMPARE_WITH_TIMEOUT(ai->arrived.load(), 2, 10000);
            QVERIFY(s.doc().switchBranch("idea"));
            ai->held = false;
            QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
            QCOMPARE(panel->answerBox()->bytes(), ofIdea);  // the other answer was put away before anybody saw it
            QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
            if (backOnMain) {
                QVERIFY(s.doc().switchBranch("main"));
                QCOMPARE(panel->answerBox()->bytes(), ofMain);
            }
        }
        QVERIFY(s.reopen());
        QVERIFY(s.doc().switchBranch("main"));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        auto never = paid({});
        panel->setTransport(apiTransport(never, folder));
        QCOMPARE(panel->answerBox()->bytes(), backOnMain ? std::string() : ofMain);
        if (!declined && !backOnMain)
            QVERIFY2(panel->statusText().startsWith("An earlier answer from the Claude API to your question ("), qPrintable(panel->statusText()));
        QCOMPARE(never->calls(), 0);
    }

    // Two answers were left behind, one per branch: once the first is used, put aside or deleted, the tab shows the next one.
    void theNextStoredAnswerFollowsTheFirst_data() {
        QTest::addColumn<QString>("way");
        for (const char* way : {"apply", "put aside", "delete"}) QTest::newRow(way) << QString(way);
    }
    void theNextStoredAnswerFollowsTheFirst() {
        QFETCH(QString, way);
        Studio s;
        QVERIFY(s.open(true));
        const QString folder = s.d.filePath("stand-in-answers");
        const std::string ofIdea = halfTimeReply(s.svc(), "idea"), ofMain = halfTimeReply(s.svc(), "main");
        QVERIFY(answerLeftBehind(s.svc(), folder, "idea"));
        QVERIFY(answerLeftBehind(s.svc(), folder, "main"));
        if (way == "delete") {  // main went on, so its answer can only be shown
            Composition c = score(s.svc(), "main");
            const auto played = std::find_if(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
            QVERIFY(played != c.tracks.end());
            played->notes.front().velocity = played->notes.front().velocity == 90 ? 91 : 90;
            QVERIFY(commitOn(s.svc(), "main", c));
        }
        QVERIFY(s.reopen());
        QVERIFY(s.doc().switchBranch("main"));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        auto never = paid({});
        panel->setTransport(apiTransport(never, folder));
        panel->setReplyQuestionRunner([](const QString&) { return true; });
        QCOMPARE(panel->answerBox()->bytes(), ofMain);
        if (way == "apply") {
            QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        } else {
            auto* button = panel->answerBox()->findChild<QPushButton*>(way == "delete" ? "aiVerbReplyDelete" : "aiAnswerPutAside");
            QVERIFY(button && !button->isHidden());
            button->click();
        }
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        QCOMPARE(panel->answerBox()->bytes(), ofIdea);
        const QString said = panel->statusText();  // first what became of the one before
        QVERIFY2(said.endsWith(QLatin1Char(' ') + kOfIdea), qPrintable(said));
        QVERIFY(!panel->preview()->applyEnabled());

        QVERIFY(s.doc().switchBranch("idea"));
        QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
        QVERIFY(!panel->answerBox()->hasAnswer());
        QCOMPARE(never->calls(), 0);
    }

    // An answer that came in this session and was laid aside before anybody saw it has an unused file as well. It waits in the tab, so
    // it isn't offered a second time as an earlier answer once the stored one was applied.
    void anAnswerLaidAsideIsNotOfferedTwice_data() {
        QTest::addColumn<bool>("newSong");
        QTest::newRow("a question") << false;
        QTest::newRow("a new song") << true;
    }
    void anAnswerLaidAsideIsNotOfferedTwice() {
        QFETCH(bool, newSong);
        Studio s;
        QVERIFY(s.open(true));
        const QString folder = s.d.filePath("stand-in-answers");
        const std::string ofIdea = halfTimeReply(s.svc(), "idea");
        const std::string ofMain = newSong ? fixture("replies/create_valid.txt") : std::string("It has 5 sections.");
        QVERIFY(answerLeftBehind(s.svc(), folder, "idea"));
        QVERIFY(s.reopen());
        QVERIFY(s.doc().switchBranch("main"));
        auto* panel = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(panel);
        const auto* waits = panel->findChild<QLabel*>("aiVerbWaiting");
        QVERIFY(waits);
        auto ai = paid({ofMain});
        panel->setTransport(apiTransport(ai, folder));
        QCOMPARE(panel->answerBox()->bytes(), ofIdea);
        panel->setVerb(newSong ? v::Verb::Create : v::Verb::Ask);
        panel->setSentence(newSong ? "an industrial metal song at 140 BPM with a half-time bridge" : "how many sections has the song");
        ai->held = true;
        QVERIFY2(panel->prepare() && panel->confirmSend(), qPrintable(panel->statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(ai->arrived.load(), 1, 10000);
        QVERIFY(s.doc().switchBranch("idea"));
        ai->held = false;
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
        QCOMPARE(panel->answerBox()->bytes(), ofIdea);
        const std::string main = head(s.svc(), "main");
        QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));

        QVERIFY2(!panel->answerBox()->hasAnswer(), qPrintable(panel->statusText()));  // no copy of the answer for main
        QVERIFY2(panel->statusText().startsWith("Applied as version "), qPrintable(panel->statusText()));
        QVERIFY2(!panel->statusText().contains("earlier answer") && !panel->statusText().contains("(main)"), qPrintable(panel->statusText()));
        QVERIFY2(!waits->isHidden() && waits->text().contains("main"), qPrintable(waits->text()));

        QVERIFY(s.doc().switchBranch("main"));
        QCOMPARE(panel->answerBox()->bytes(), ofMain);
        QCOMPARE(panel->preview()->applyEnabled(), newSong);
        QVERIFY(waits->isHidden());
        if (newSong) {
            QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
            QVERIFY(head(s.svc(), "main") != main);
            QVERIFY(!panel->answerBox()->hasAnswer());
        }
        QVERIFY(s.doc().switchBranch("idea"));
        QVERIFY(waits->isHidden());
        QCOMPARE(ai->calls(), 1);
    }

    void thePlanEditorStartsOnTheBranchInFront() {
        Studio s;
        QVERIFY(s.open(false));
        auto* editor = s.tab<PlanEditorPanel>("plan_editor");
        QVERIFY(editor);
        auto* field = editor->findChild<QLineEdit*>("planEditorBranch");
        auto* start = editor->findChild<QPushButton*>("planEditorStart");
        QVERIFY(field && start);
        QCOMPARE(field->text(), QStringLiteral("idea"));
        QVERIFY2(editor->save(), qPrintable(editor->statusText()));
        start->click();
        const auto sessions = s.svc().store().read().value()->sessions().value();
        QVERIFY2(sessions.size() == 1, qPrintable(editor->statusText()));
        QCOMPARE(sessions.front().branch.str(), s.svc().snapshot("idea").value().branch.id.str());

        QVERIFY(s.doc().switchBranch("main"));
        QCOMPARE(field->text(), QStringLiteral("main"));
        field->selectAll();
        QTest::keyClicks(field, "other");  // the person's own choice stays
        QVERIFY(s.doc().switchBranch("idea"));
        QCOMPARE(field->text(), QStringLiteral("other"));
    }

    void keptCandidatesOfTheBranchInFront() {
        Studio s;
        QVERIFY(s.open(false));
        const std::string onMain = keepRaised(s.svc(), "main", 2), onIdea = keepRaised(s.svc(), "idea", 3);
        QVERIFY(!onMain.empty() && !onIdea.empty());
        auto* panel = s.tab<CandidateFlowPanel>("kept_candidates");
        QVERIFY(panel);
        QVERIFY(panel->refresh());
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        QCOMPARE(panel->rowCount(), 1);
        QCOMPARE(panel->idAt(0).toStdString(), onIdea);

        // an Apply that nobody confirmed is closed by a switch
        panel->selectRow(0);
        QVERIFY2(panel->requestApply(), qPrintable(panel->statusText()));
        QVERIFY(s.doc().switchBranch("main"));
        QVERIFY(panel->previewText().isEmpty());
        QVERIFY(!panel->confirmApply());
        QCOMPARE(panel->rowCount(), 1);
        QCOMPARE(panel->idAt(0).toStdString(), onMain);
        QCOMPARE(head(s.svc(), "main"), main);
        QCOMPARE(head(s.svc(), "idea"), idea);

        QVERIFY(s.doc().switchBranch("idea"));
        panel->selectRow(0);
        QVERIFY2(panel->requestApply() && panel->confirmApply(), qPrintable(panel->statusText()));
        QCOMPARE(head(s.svc(), "main"), main);
        QVERIFY(head(s.svc(), "idea") != idea);
    }

    // MG-3603: the brief part of the AI tab writes the song itself, its main line, whatever branch is in front.
    void theBriefPartWritesTheMainLine() {
        Studio s;
        QVERIFY(s.open(false));
        auto* verbs = s.tab<AiVerbPanel>("ai_verbs");
        QVERIFY(verbs);
        const std::string main = head(s.svc(), "main"), idea = head(s.svc(), "idea");
        ProofEPanel* brief = verbs->proofE();
        brief->setSentence("a tight funk song at 104 BPM with slap bass");
        QVERIFY2(brief->localBrief() && brief->write(), qPrintable(brief->statusText()));  // without an AI
        QVERIFY2(brief->apply(), qPrintable(brief->statusText()));
        QVERIFY(head(s.svc(), "main") != main);
        QCOMPARE(head(s.svc(), "idea"), idea);
    }
};

MG_QTEST_MAIN(test_mg4958_results_follow_branch, TestMg4958ResultsFollowBranch)
#include "test_mg4958_results_follow_branch.moc"
