// MG-5429: another account or key of the same AI is named and asks before it pays: the plan request, Start generation, the Session tab and
// the region actions. Invented keys, a credential store in memory and a MOCK adapter behind the window's real chain; nothing reaches a provider.
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "mg_test_main.h"
#include "studio_accounts.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::kAna;
using mgtest::kBob;
using mgtest::kCredentialManager;

namespace {
struct Studio : mgtest::StudioWindow {
    QStringList questions;
    std::function<bool()> answer = [] { return false; };

    void start(const QString& chosen, bool storedKey = true) {
        w.reset();
        mgtest::Start how;
        how.file = mgtest::KeyFile::TwoAccounts;
        how.chosen = chosen;
        how.shell = QStringLiteral("studio2");
        how.workspace = true;
        how.storedKey = storedKey;
        for (const auto& e : mgl::modelExamples())
            if (e.id == "minimal_form") requests.answer = e.text;
        open(how);
        if (QTest::currentTestFailed()) return;
        w->models()->setAccountAsk([this](const QString& q) {
            questions << q;
            return answer();
        });
        composer::SongBrief brief;
        brief.prompt = "A warm evening song.";
        flow()->setBriefSource([brief] { return brief; });
        w->composeWithAi();
    }
    AiSongFlow* flow() const { return w->studioShell()->aiSongFlow(); }
    StudioAiConnection* connection() const { return findStudioAiConnection(w.get()); }
    // The page named the first account; the plan of its AI is approved and the generation waits for Start generation.
    void approved() {
        QVERIFY2(flow()->askForPlan(), qPrintable(flow()->statusText()));
        flow()->waitForIdle();
        QTRY_COMPARE(flow()->step(), composer::AiFlowStep::Review);
        w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        QVERIFY(!flow()->approvePlan());
        w->document()->saveTracker()->clearFailure();
        QVERIFY2(flow()->canStartGeneration(), qPrintable(flow()->statusText()));
        requests.owners.clear();
        QVERIFY(questions.isEmpty());  // the same account all the time
    }
    void waitForRun() {
        QTRY_VERIFY_WITH_TIMEOUT(!w->composerSession()->service()->isRunning(), 60000);
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    }
    // The window of Vary for marked bass notes, with the connected model chosen.
    ContextActionDialog* vary() {
        w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QString why;
        if (!w->document()->flushAutosave(&why)) return nullptr;
        std::vector<StableId> bass;
        const auto snap = song().snapshot("main");
        if (!snap.ok()) return nullptr;
        for (const auto& t : snap.value().envelope.score.tracks)
            if (t.name == "Bass")
                for (const auto& n : t.notes)
                    if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
        if (bass.empty() || !w->studioShell()->selection().setNotes(bass)) return nullptr;
        auto* dlg = w->findChild<ContextAiActions*>("contextAiActions")
                        ->openAction(w->studioShell()->layeredRoll(), orch::ContextActionKind::Vary, orch::ContextTargetKind::Selection);
        if (dlg) dlg->routeBox()->setCurrentIndex(1);  // Connected model
        if (dlg) dlg->findChild<QSpinBox*>(QStringLiteral("contextActionCount"))->setValue(1);  // one alternative: one request for each Create
        return dlg;
    }
    ws::WorkspaceService& song() const { return *w->document()->workspaceService(); }
    std::vector<orch::ContextActionView> actions() const {
        orch::SessionService sessions(song().store());
        const auto all = orch::ContextActionService(song(), sessions).list();
        return all.ok() ? all.value() : std::vector<orch::ContextActionView>(99);
    }
    // While the first request is on its way the person chooses another account.
    void switchDuringTheFirstRequest(const QString& to) { requests.onSend = switchOnce(to); }
    std::function<void()> switchOnce(const QString& to) {
        return [this, to, done = std::make_shared<std::atomic<bool>>(false)] {
            if (!done->exchange(true)) QMetaObject::invokeMethod(w.get(), [this, to] { (void)w->models()->switchAccount(to); }, Qt::BlockingQueuedConnection);
        };
    }
    void asked(int n, const QString& before, const QString& now) const {
        QCOMPARE(questions.size(), n);
        QVERIFY2(questions.last().contains("Before: " + before) && questions.last().contains("Now: " + now), qPrintable(questions.last()));
        QVERIFY(!questions.last().contains("sk-ant"));
    }
};
bool only(const QStringList& owners, const QString& who) { return !owners.isEmpty() && owners.count(who) == owners.size(); }
}  // namespace

class TestMg5429OtherAccount : public QObject {
    Q_OBJECT
private slots:
    void approveAsksForAnotherAccount();
    void retryAsksForAnotherAccount();
    void yesOutlivesAFailedStart();
    void repairIsNotPaidByAnotherAccount();
    void approvalOfAnUnknownAccount();
    void comingBackIsNoYes();
    void onlyTheComparedKeyIsSent();
    void planAsksForAnotherAccount();
    void startGenerationAsksForAnotherAccount();
    void olderApprovalAsks();
    void sessionAsksForAnotherAccount();
    void runStopsAtAnotherAccount();
    void offlineRunAsksAboutNoAccount();
    void regionActionAsksForAnotherAccount();
    void regionWindowNamesTheAccountThatPays();
    void regionQuestionComesBeforeTheRecord();
    void regionAsksForAReplacedKey();
    void pageAsksForAReplacedKey();
    void regionWithoutAKeyTellsWhy();
    void rolesWithoutAKeyWaitForTheNextPress();
};

void TestMg5429OtherAccount::planAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.flow()->planGoesTo().endsWith("Account: " + kAna + "."), qPrintable(s.flow()->planGoesTo()));
    QVERIFY(s.w->models()->switchAccount(kBob));
    for (int press = 1; press <= 2; ++press) {  // a No isn't a yes at the next press
        QVERIFY(!s.flow()->askForPlan());
        s.asked(press, kAna, kBob);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.flow()->statusText().startsWith("Nothing was started or sent: "), qPrintable(s.flow()->statusText()));
    }
    s.answer = [&s] { return s.w->models()->switchAccount(kCredentialManager); };  // yes, but the account changes behind the question
    QVERIFY(!s.flow()->askForPlan());
    QCOMPARE(s.requests.count(), 0);

    QVERIFY(s.w->models()->switchAccount(kBob));
    s.answer = [] { return true; };
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.flow()->waitForIdle();
    QTRY_COMPARE(s.flow()->step(), composer::AiFlowStep::Review);
    s.asked(4, kAna, kBob);
    QVERIFY2(only(s.requests.list(), kBob), qPrintable(s.requests.list().join(", ")));
    QVERIFY2(s.flow()->rolesGoTo().contains("Account: " + kBob + "."), qPrintable(s.flow()->rolesGoTo()));
}

void TestMg5429OtherAccount::startGenerationAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;

    s.start(kBob);  // the restart
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    QVERIFY(!s.flow()->startGeneration());
    s.asked(1, kAna, kBob);  // the studio still knows the account of the approval
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    QVERIFY(s.flow()->canStartGeneration());

    s.start(kAna);  // the account of the approval: no question
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    QVERIFY(s.w->models()->switchAccount(kBob));  // the page has named the first one
    s.answer = [] { return true; };
    QVERIFY2(s.flow()->startGeneration(), qPrintable(s.flow()->statusText()));
    s.asked(2, kAna, kBob);  // one question, not two
    if (QTest::currentTestFailed()) return;
    s.waitForRun();
    QVERIFY2(only(s.requests.list(), kBob), qPrintable(s.requests.list().join(", ")));
}

void TestMg5429OtherAccount::olderApprovalAsks() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.flow()->setNamedAiSource([c = s.connection()] {  // an approval of an earlier version names no account
        auto ai = c->namedNow();
        ai.account = {};
        return ai;
    });
    s.approved();
    if (QTest::currentTestFailed()) return;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    QVERIFY(!s.flow()->startGeneration());
    s.asked(1, "not known", kAna);
    QCOMPARE(s.requests.count(), 0);
}

void TestMg5429OtherAccount::sessionAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.questions.isEmpty() && only(s.requests.list(), kAna));
    auto* session = s.w->composerSession();
    QVERIFY(session->findChild<QLabel*>("sessionGoesTo")->text().endsWith("Account: " + kAna + "."));

    s.requests.owners.clear();
    QVERIFY(s.w->models()->switchAccount(kBob));
    s.sessionNoticesTheNewAi();  // a No, twice
    s.sessionNoticesTheNewAi();
    if (QTest::currentTestFailed()) return;
    s.asked(2, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    s.answer = [] { return true; };
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.questions.size(), 3);
    QVERIFY2(only(s.requests.list(), kBob), qPrintable(s.requests.list().join(", ")));

    QCOMPARE(s.keys->write(QString::fromLatin1(qt::kClaudeCredentialTarget), mgtest::keyOf(mgtest::kStored)).ok(), true);
    QVERIFY(s.w->models()->switchAccount(kCredentialManager));
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.keys->write(QString::fromLatin1(qt::kClaudeCredentialTarget), mgtest::keyOf(mgtest::kPasted)).ok(), true);  // a replaced key
    s.answer = [] { return false; };
    s.sessionNoticesTheNewAi();
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.questions.last().contains(ModelManager::storedKeyName() + ", with another key"), qPrintable(s.questions.last()));
}

void TestMg5429OtherAccount::runStopsAtAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;
    s.switchDuringTheFirstRequest(kBob);
    QVERIFY2(s.flow()->startGeneration(), qPrintable(s.flow()->statusText()));
    s.waitForRun();
    QCOMPARE(s.requests.list(), QStringList{kAna});
    QVERIFY(s.questions.isEmpty());
    auto* svc = s.w->composerSession()->service();
    // MG-5292: the answer that came while the account changed could not be stored; the person lets its words go before a Resume sends.
    svc->setAnswerDropCheck([] { return true; });
    QVERIFY2(svc->statusText().contains("another Claude account would have paid"), qPrintable(svc->statusText()));

    QVERIFY2(svc->resumeInfo().available, qPrintable(svc->resumeInfo().reason));
    QVERIFY(!s.w->composerSession()->resumeRun());
    QCOMPARE(s.questions.size(), 1);
    QCOMPARE(s.requests.count(), 1);
    QVERIFY(svc->resumeInfo().available);
    s.answer = [] { return true; };
    QVERIFY2(s.w->composerSession()->resumeRun(), qPrintable(svc->statusText()));
    s.waitForRun();
    QVERIFY2(only(s.requests.list().mid(1), kBob), qPrintable(s.requests.list().join(", ")));
}

// With MG-1313: every role is set to offline after the run met another account. Its Resume pays nothing, so nobody is asked, and the end of
// the earlier run doesn't stop it.
void TestMg5429OtherAccount::offlineRunAsksAboutNoAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;
    s.switchDuringTheFirstRequest(kBob);
    QVERIFY2(s.flow()->startGeneration(), qPrintable(s.flow()->statusText()));
    s.waitForRun();
    auto* svc = s.w->composerSession()->service();
    svc->setAnswerDropCheck([] { return true; });  // MG-5292, as above
    QVERIFY2(svc->statusText().contains("another Claude account would have paid"), qPrintable(svc->statusText()));
    QCOMPARE(s.requests.count(), 1);
    orch::RoleConfigService saved(s.song().store());
    for (const auto& role : orch::aiSongSessionRoles()) {
        const auto* profile = orch::findRoleProfile(role);
        if (!profile || !profile->mayUseProvider) continue;
        const auto before = saved.current(role);
        QVERIFY(before.ok());
        const auto kept = saved.save(orch::defaultRoleConfiguration(role), before.value() ? before.value()->version : 0, orch::TaskActor::user(), true, {}, {});
        QVERIFY2(kept.ok(), kept.ok() ? "" : kept.error().message.c_str());
    }
    QVERIFY2(s.w->composerSession()->resumeRun(), qPrintable(svc->statusText()));  // a No would refuse it
    s.waitForRun();
    QVERIFY2(s.questions.isEmpty(), qPrintable(s.questions.join('\n')));
    QCOMPARE(s.requests.count(), 1);
    QVERIFY2(!svc->statusText().contains("another Claude account would have paid"), qPrintable(svc->statusText()));
}

void TestMg5429OtherAccount::regionActionAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    orch::ContextProviderCall call;
    const auto connected = s.connection()->peek(qt::ProviderEntryPoint::StudioComposeClaude);
    call.providerProfile = connected.profileId.toStdString();
    call.model = connected.model.toStdString();
    call.content = ai::SongContent::noSong();
    call.action = "vary";
    call.role = "melody";
    call.payload = R"({"schema":"test"})";
    call.count = 3;
    const auto shown = std::make_shared<AccountInUse>(s.w->models()->accountInUse());
    QVERIFY(s.w->models()->switchAccount(kBob));
    const auto refused = s.connection()->contextReply(call, shown);  // the window asks, before it records the action; here it's too late
    QVERIFY(!refused.ok());
    QVERIFY(s.questions.isEmpty());
    QCOMPARE(s.requests.count(), 0);

    s.answer = [] { return true; };
    QString why;
    QVERIFY(shown->agreed(&why));
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "{}";  // an object, so the action asks for the next alternative
    s.switchDuringTheFirstRequest(kAna);
    (void)s.connection()->contextReply(call, shown);
    QCOMPARE(s.requests.list(), QStringList{kBob});
    QCOMPARE(s.questions.size(), 1);
}

// The window itself: it keeps the account that it named until a Yes, and names the new one after it.
void TestMg5429OtherAccount::regionWindowNamesTheAccountThatPays() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "{}";  // no usable answer, so the window can ask again
    ContextActionDialog* dlg = s.vary();
    QVERIFY(dlg);
    const auto names = [dlg](const QString& who) { return dlg->routeBox()->itemText(1).contains("Account: " + who + "."); };
    QVERIFY2(names(kAna), qPrintable(dlg->routeBox()->itemText(1)));
    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));

    QVERIFY(s.w->models()->switchAccount(kBob));
    (void)dlg->createCandidates();  // No
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    QVERIFY2(names(kAna), qPrintable(dlg->routeBox()->itemText(1)));

    s.answer = [] { return true; };
    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));
    (void)dlg->createCandidates();
    s.asked(2, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.list(), QStringList{kBob});
    QVERIFY2(names(kBob), qPrintable(dlg->routeBox()->itemText(1)));

    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));
    (void)dlg->createCandidates();  // Bob was agreed to
    QCOMPARE(s.questions.size(), 2);
    QCOMPARE(s.requests.list(), (QStringList{kBob, kBob}));
    QVERIFY(names(kBob));
}

// What the song would say after a crash while the question is open, and after a No: nothing about this action.
void TestMg5429OtherAccount::regionQuestionComesBeforeTheRecord() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "{}";
    ContextActionDialog* dlg = s.vary();
    QVERIFY(dlg);
    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));
    QVERIFY(s.w->models()->switchAccount(kBob));
    std::vector<std::size_t> recorded;
    bool yes = false;
    s.answer = [&] {
        recorded.push_back(s.actions().size());
        return yes;
    };
    QVERIFY(!dlg->createCandidates());
    QCOMPARE(recorded, (std::vector<std::size_t>{0}));
    QCOMPARE(s.actions().size(), std::size_t(0));
    QVERIFY2(dlg->statusText().startsWith("Not created: you didn't agree that " + kBob + " pays."), qPrintable(dlg->statusText()));
    yes = true;
    (void)dlg->createCandidates();
    QCOMPARE(recorded, (std::vector<std::size_t>{0, 0}));
    QCOMPARE(s.actions().size(), std::size_t(1));
    QCOMPARE(s.requests.list(), QStringList{kBob});
}

// The account changes after the last check, in the instant before the key is read: nothing leaves.
void TestMg5429OtherAccount::onlyTheComparedKeyIsSent() {
    {
        Studio s;
        s.start(kAna);
        if (QTest::currentTestFailed()) return;
        s.requests.beforeKey = s.switchOnce(kBob);
        (void)s.flow()->askForPlan();
        s.flow()->waitForIdle();
        QCOMPARE(s.requests.count(), 0);
        QVERIFY(s.questions.isEmpty());
    }
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.requests.beforeKey = s.switchOnce(kBob);
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    auto* svc = s.w->composerSession()->service();
    QVERIFY2(svc->statusText().contains("another Claude account would have paid"), qPrintable(svc->statusText()));
}

// The person leaves the page, switches the account and comes back: the page goes on naming the account from before, and the press asks once.
void TestMg5429OtherAccount::comingBackIsNoYes() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.flow()->planGoesTo().endsWith("Account: " + kAna + "."));
    QVERIFY(s.w->models()->switchAccount(kBob));
    s.flow()->nameThePlansAi(true);  // what the page does when it is shown again
    QVERIFY2(s.flow()->planGoesTo().endsWith("Account: " + kAna + "."), qPrintable(s.flow()->planGoesTo()));
    QVERIFY(!s.flow()->askForPlan());
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    s.answer = [] { return true; };
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.asked(2, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    s.flow()->waitForIdle();
    QTRY_COMPARE(s.flow()->step(), composer::AiFlowStep::Review);
    QVERIFY(only(s.requests.list(), kBob));
    QVERIFY2(s.flow()->rolesGoTo().contains("Account: " + kBob + "."), qPrintable(s.flow()->rolesGoTo()));
}

// The key of the approval was replaced: no account that the studio knows fits, so it is described and not named.
void TestMg5429OtherAccount::approvalOfAnUnknownAccount() {
    Studio s;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.keys->write(QString::fromLatin1(qt::kClaudeCredentialTarget), mgtest::keyOf(mgtest::kPasted)).ok());
    s.start(kCredentialManager, false);
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    QVERIFY(!s.flow()->startGeneration());
    s.asked(1, "the account that this plan was approved with", ModelManager::storedKeyName());
    QCOMPARE(s.requests.count(), 0);
}

// The start fails after the Yes: the next press doesn't ask about the same account again.
void TestMg5429OtherAccount::yesOutlivesAFailedStart() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;
    s.start(kBob);
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    s.answer = [&s] {
        s.w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        return true;
    };
    QVERIFY(!s.flow()->startGeneration());
    s.w->document()->saveTracker()->clearFailure();
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    QVERIFY2(s.flow()->startGeneration(), qPrintable(s.flow()->statusText()));
    s.waitForRun();
    QCOMPARE(s.questions.size(), 1);
    QVERIFY2(only(s.requests.list(), kBob), qPrintable(s.requests.list().join(", ")));
}

// The plan's last check: the first answer is no plan and the account changes before the repair. The page says so in words.
void TestMg5429OtherAccount::repairIsNotPaidByAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "no plan";
    s.switchDuringTheFirstRequest(kBob);
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.flow()->waitForIdle();
    QTRY_VERIFY(!s.flow()->isBusy());
    QCOMPARE(s.requests.list(), QStringList{kAna});
    QVERIFY(s.questions.isEmpty());
    QVERIFY2(s.flow()->statusText().contains("another Claude account would pay than the one you agreed to"), qPrintable(s.flow()->statusText()));
}

void TestMg5429OtherAccount::approveAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.flow()->waitForIdle();
    QTRY_COMPARE(s.flow()->step(), composer::AiFlowStep::Review);
    s.requests.owners.clear();
    QVERIFY(s.w->models()->switchAccount(kBob));
    QVERIFY(!s.flow()->approvePlan());
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    QCOMPARE(s.flow()->step(), composer::AiFlowStep::Review);
    s.answer = [] { return true; };
    QVERIFY2(s.flow()->approvePlan(), qPrintable(s.flow()->statusText()));
    s.asked(2, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    s.waitForRun();
    QVERIFY2(only(s.requests.list(), kBob), qPrintable(s.requests.list().join(", ")));
}

void TestMg5429OtherAccount::retryAsksForAnotherAccount() {
    Studio s;
    s.start(kAna);
    if (QTest::currentTestFailed()) return;
    s.requests.rateLimited = true;
    (void)s.flow()->askForPlan();
    s.flow()->waitForIdle();
    QTRY_VERIFY2(s.flow()->retryAvailable(), qPrintable(s.flow()->statusText()));
    s.requests.rateLimited = false;
    s.requests.owners.clear();
    QVERIFY(s.w->models()->switchAccount(kBob));
    QVERIFY(!s.flow()->retryPlanStep());
    s.asked(1, kAna, kBob);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    QVERIFY(s.flow()->retryAvailable());
}

// Ruling 639: the window names the stored key by its name, without reading it. Another key is saved under that name while the window is open.
void TestMg5429OtherAccount::regionAsksForAReplacedKey() {
    Studio s;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "{}";
    ContextActionDialog* dlg = s.vary();
    QVERIFY(dlg);
    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));
    QVERIFY(s.w->models()->saveApiKey(mgtest::keyOf(mgtest::kPasted)));
    for (int press = 1; press <= 2; ++press) {  // No, twice
        QVERIFY(!dlg->createCandidates());
        s.asked(press, ModelManager::storedKeyName(), ModelManager::storedKeyName() + ", with another key");
        if (QTest::currentTestFailed()) return;
        QCOMPARE(s.requests.count(), 0);
        QCOMPARE(s.actions().size(), std::size_t(0));
    }
    s.answer = [] { return true; };
    (void)dlg->createCandidates();
    QCOMPARE(s.questions.size(), 3);
    QCOMPARE(s.requests.list(), QStringList{mgtest::kPasted});
}

// The same on the Compose page, also when the person leaves it and comes back. The same key saved once more is no other account.
void TestMg5429OtherAccount::pageAsksForAReplacedKey() {
    Studio s;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.flow()->planGoesTo().endsWith("Account: " + ModelManager::storedKeyName() + "."));
    QVERIFY(s.w->models()->saveApiKey(mgtest::keyOf(mgtest::kPasted)));
    s.flow()->nameThePlansAi(true);  // what the page does when it is shown again
    (void)s.flow()->planGoesTo();
    QVERIFY(!s.flow()->askForPlan());
    s.asked(1, ModelManager::storedKeyName(), ModelManager::storedKeyName() + ", with another key");
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 0);
    s.answer = [] { return true; };
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.flow()->waitForIdle();
    QVERIFY2(only(s.requests.list(), mgtest::kPasted), qPrintable(s.requests.list().join(", ")));

    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.questions.clear();
    s.requests.owners.clear();
    (void)s.flow()->planGoesTo();
    QVERIFY(s.w->models()->saveApiKey(mgtest::keyOf(mgtest::kStored)));
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    s.flow()->waitForIdle();
    QVERIFY2(s.questions.isEmpty(), qPrintable(s.questions.join('\n')));
    QVERIFY2(only(s.requests.list(), mgtest::kStored), qPrintable(s.requests.list().join(", ")));
}

// Claude is chosen and no key is stored any more: the press starts nothing and the window says why.
void TestMg5429OtherAccount::regionWithoutAKeyTellsWhy() {
    Studio s;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.keys->items.clear();
    ContextActionDialog* dlg = s.vary();
    QVERIFY(dlg);
    QVERIFY2(dlg->refreshPreview(), qPrintable(dlg->statusText()));
    QVERIFY(!dlg->createCandidates());
    QVERIFY2(dlg->statusText().contains("no Claude key is stored; connect Claude with your API key"), qPrintable(dlg->statusText()));
    QCOMPARE(s.requests.count(), 0);
    const auto all = s.actions();
    QCOMPARE(all.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(all[0].reason), QStringLiteral("no Claude key is stored; connect Claude with your API key"));
    QVERIFY(all[0].candidates.empty());
}

// The same for the roles of an approved plan: the first press starts nothing and the page says that they would run offline, and why. Only
// the next press starts them. A key that is stored in between is named before it pays.
void TestMg5429OtherAccount::rolesWithoutAKeyWaitForTheNextPress() {
    Studio s;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.approved();
    if (QTest::currentTestFailed()) return;
    s.start(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    s.keys->items.clear();
    const QString why = QStringLiteral("No AI can be used (no Claude key is stored; connect Claude with your API key), so the roles run offline.");
    QTRY_VERIFY2(s.flow()->canStartGeneration(), qPrintable(s.flow()->statusText()));
    auto* run = s.w->composerSession()->service();
    QVERIFY(!s.flow()->startGeneration());
    QVERIFY(!run->isRunning());
    QVERIFY2(s.flow()->statusText().startsWith("Nothing was started or sent: ") && s.flow()->statusText().contains(why), qPrintable(s.flow()->statusText()));
    QVERIFY2(s.flow()->rolesGoTo().startsWith(why), qPrintable(s.flow()->rolesGoTo()));
    QVERIFY(s.flow()->canStartGeneration());

    QVERIFY(s.w->models()->saveApiKey(mgtest::keyOf(mgtest::kStored)));
    QVERIFY(!s.flow()->startGeneration());  // the page said that no AI can be used
    QVERIFY2(s.flow()->rolesGoTo().contains("Account: " + ModelManager::storedKeyName() + "."), qPrintable(s.flow()->rolesGoTo()));
    QCOMPARE(s.requests.count(), 0);

    s.keys->items.clear();
    QVERIFY(!s.flow()->startGeneration());
    QVERIFY(!run->isRunning());
    QVERIFY2(s.flow()->startGeneration(), qPrintable(s.flow()->statusText()));  // seen, and pressed again
    s.waitForRun();
    QCOMPARE(s.requests.count(), 0);
    QVERIFY(s.questions.isEmpty());
}

MG_QTEST_MAIN(test_mg5429_other_account, TestMg5429OtherAccount)
#include "test_mg5429_other_account.moc"
