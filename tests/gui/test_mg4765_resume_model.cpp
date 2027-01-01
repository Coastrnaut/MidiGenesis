// MG-4765: a resumed AI run never goes on with another model without asking. The person's way through the studio window
// offscreen (tests/support/studio_accounts.h): an interrupted run, another model in the settings, "Resume interrupted run" and the
// real question. Invented keys and a MOCK adapter behind the window's real provider chain; nothing reaches a provider.
// Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <set>

#include "../support/studio_accounts.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const QString kRecord = QStringLiteral("composer.resume");  // the run's record, a draft in the song folder
const QString kOther = QStringLiteral("claude-other-model");
const QString kGoOn = QStringLiteral("Go on with the chosen model");
const QString kPlan = QStringLiteral(
    "MGL 1\nCOMPOSITION \"Same model\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");

// Answers each question of the studio with the button that starts with `press` (empty: Enter; no such button: Escape), and
// keeps what was asked.
struct Presser {
    QStringList asked, defaults;
    QTimer timer;
    explicit Presser(const QString& press) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this, press] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->property("answered").toBool()) return;  // not by address: the next box may lie at the same one
            box->setProperty("answered", true);
            if (box->text().contains("only in this window")) {  // MG-5293: an answer that no role could use; not what this test counts
                for (QAbstractButton* b : box->buttons())
                    if (b->text().remove(QLatin1Char('&')).startsWith(QStringLiteral("Discard"))) return b->click();
            }
            asked << box->text();
            defaults << (box->defaultButton() ? box->defaultButton()->text().remove(QLatin1Char('&')) : QString());
            for (QAbstractButton* b : box->buttons())
                if (!press.isEmpty() && b->text().remove(QLatin1Char('&')).startsWith(press)) return b->click();
            QTest::keyClick(box, press.isEmpty() ? Qt::Key_Return : Qt::Key_Escape);
        });
        timer.start();
    }
};

ComposerSessionService* service(StudioWindow& s) { return s.w->composerSession()->service(); }
QString record(StudioWindow& s) { return s.w->document()->draft(kRecord).value_or(QString()); }
Json fields(StudioWindow& s) {
    auto j = Json::parse(record(s).toStdString());
    return j.ok() ? j.value() : Json::object();
}
std::string runModel(StudioWindow& s) { return fields(s)["model"].asString() + "/" + fields(s)["provider"].asString(); }
std::string earlier(StudioWindow& s) {
    std::string out;
    const Json j = fields(s);
    if (j["earlier_models"].isArray())
        for (const auto& m : j["earlier_models"].asArray()) out += m["model"].asString() + "/" + m["provider"].asString() + ";";
    return out;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

// The MOCK asks for a tool each time, so a run has enough turns to be interrupted.
void askForTools(StudioWindow& s) {
    s.requests.shape = [id = std::make_shared<std::atomic<int>>(0)](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        for (const auto& t : req.tools)
            if (t.name == "song_summary") {
                r.text.clear();
                r.toolCalls = {ai::ToolCall{"t" + std::to_string(++*id), "song_summary", Json::object()}};
                r.stopReason = ai::StopReason::ToolUse;
                r.stopReasonRaw = "tool_use";
                return;
            }
    };
}
// The person interrupts the run while request `n` from now is on its way.
void interruptAt(StudioWindow& s, int n) {
    auto* svc = service(s);
    s.requests.onSend = [&s, svc, last = s.requests.count() + n] {
        if (s.requests.count() == last) QMetaObject::invokeMethod(svc, [svc] { svc->cancel(); }, Qt::BlockingQueuedConnection);
    };
}
void interrupted(StudioWindow& s, int requests) {
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    settle();
    s.requests.onSend = nullptr;
    QCOMPARE(s.requests.count(), requests);
    QVERIFY2(service(s)->resumeInfo().available, qPrintable(service(s)->resumeInfo().reason));
}

// The studio with a saved session whose one task records every role's requests.
struct Song {
    StudioWindow s;
    std::optional<ws::TaskId> task;
    bool tools = true;  // false: the models can't use tools
    bool paid = false;
    Start how;
    struct Model : MockRequests::Adapter {
        Model(MockRequests& r, const qt::AdapterSpec& spec, bool charges, bool tools, std::shared_ptr<int> alive, std::vector<std::weak_ptr<int>>& built,
              std::vector<int>& sentBy)
            : Adapter(r, spec), charges(charges), tools(tools), alive(std::move(alive)), own(int(built.size())), sentBy(sentBy) { built.push_back(life); }
        bool isMock() const override { return !charges; }
        ai::ProviderCapabilities capabilities() const override {
            auto c = Adapter::capabilities();
            c.toolUse = c.toolUse && tools;
            return c;
        }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            {
                std::lock_guard<std::mutex> l(requests.m);
                sentBy.push_back(own);
            }
            auto r = Adapter::send(req);
            r.isMock = !charges;
            return r;
        }
        bool charges, tools;
        std::shared_ptr<int> alive;  // its count is the number of connection objects that still exist, and one
        int own;                     // the number of this connection
        std::shared_ptr<int> life = std::make_shared<int>(0);
        std::vector<int>& sentBy;
    };
    std::vector<std::weak_ptr<int>> built;  // every connection; expired when its object is gone
    std::vector<int> sentBy;  // the connection of each request
    std::shared_ptr<int> connections = std::make_shared<int>(0);

    // `charges`: the MOCK counts as a real model at Claude's own address, so its requests cost money. No request can leave (NoWayOut).
    void open(Way way, bool charges = false) {
        how.way = way;
        how.paidAddress = paid = charges;
        window();
        if (QTest::currentTestFailed()) return;
        ws::WorkspaceService* song = s.w->document()->workspaceService();
        const auto session = orch::answerSession(song->store(), "main", {"music_theorist"});  // as the studio makes it for paid answers
        QVERIFY2(session.ok(), session.ok() ? "" : session.error().message.c_str());
        task = orch::sessionRoleTask(session.value())(song->store(), "music_theorist").value();
        QVERIFY(task.has_value());
        oneTask();
        service(s)->setDurableLoopSession(session.value());
    }
    void oneTask() {
        service(s)->setDurableLoopTaskResolver([id = *task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return id; });
    }
    void window() {
        s.open(how);
        if (QTest::currentTestFailed()) return;
        s.w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Model>(s.requests, spec, paid, tools, connections, built, sentBy);
        });
        askForTools(s);
        s.requests.answer = R"({"commentary":"Checked the song."})";
    }
    // The studio is closed, the run's record becomes `text`, and the song is opened again.
    void reopenWithRecord(const QString& text) {
        s.w.reset();
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(s.d.filePath("song.mgworkspace")).ok());
            QVERIFY(doc.saveDraftOn(doc.activeBranchId(), kRecord, text).ok());
        }
        window();
        if (QTest::currentTestFailed()) return;
        oneTask();
        QCOMPARE(record(s), text);
    }
    // What the song's records say, for the message of a failed check.
    QByteArray told() {
        QString out = service(s)->statusText();
        const auto all = ws::recordedLoops(s.w->document()->workspaceService()->store(), {});
        if (!all.ok()) return (out + "\n" + QString::fromStdString(all.error().code)).toUtf8();
        for (const auto& l : all.value())
            out += QStringLiteral("\n%1 %2: status %3, sent %4, answered %5, tools %6").arg(QString::fromStdString(l.task.str()), QString::fromStdString(l.loop))
                       .arg(int(l.status)).arg(l.countedSends).arg(l.turnsAnswered).arg(l.withTools);
        return out.toUtf8();
    }
    // A run with the AI that is chosen in the settings (the Session tab's way), interrupted during its request `n`.
    void run(int n = 2, int limit = 32, const std::vector<std::string>& roles = orch::aiSongSessionRoles()) {
        ComposerSessionService::StartParams p;
        p.useProvider = p.useTools = true;
        p.providerCalls = limit;
        p.roles = roles;
        interruptAt(s, n);
        QVERIFY2(service(s)->startFromPlanText(kPlan, p), qPrintable(service(s)->statusText()));
        interrupted(s, n);
    }
    // With so few roles each of them may send its four requests.
    static std::vector<std::string> twoRoles() { return {orch::kHarmonicAnalystRole, orch::kRhythmicAnalystRole}; }
    std::set<std::string> loops() {
        std::set<std::string> out;
        auto rd = std::move(s.w->document()->workspaceService()->store().read()).take();
        for (const auto& e : rd->eventsFor(task->str()).value())
            if (e.kind == "toolloop.started") out.insert(Json::parse(e.payload).value()["loop"].asString());
        return out;
    }
    // Every request that was sent is one turn of a loop; a loop that began again would have a later generation.
    void nothingAskedTwice() {
        auto& store = s.w->document()->workspaceService()->store();
        int answered = 0;
        for (const auto& l : loops()) {
            QVERIFY2(l.find("-g") == std::string::npos, l.c_str());
            answered += ws::loopStatus(store, *task, l).value().turnsAnswered;
        }
        QVERIFY2(answered == s.requests.count(), told());
    }
};

// Another choice in the Models panel: stored, and allowed for this session.
void choose(StudioWindow& s, qt::ProviderChoice provider, const QString& model, bool allow = true) {
    s.w->models()->setAccountAsk([](const QString&) { return true; });  // MG-5429: a run of a local model names no account; asked in test_mg5429
    auto p = s.stored();
    p.provider = provider;
    if (provider == qt::ProviderChoice::Claude) p.claudeModel = model;
    if (provider == qt::ProviderChoice::LocalCompatible) p.localModel = model;
    {
        QSettings ini(s.ini(), QSettings::IniFormat);
        qt::saveProviderSettings(ini, p);
        ini.sync();
    }
    s.w->models()->reloadProviderSettings();
    if (provider == qt::ProviderChoice::LocalCompatible) {
        s.w->models()->setEndpoint(p.localEndpoint);
        s.w->models()->setModelName(model);
    }
    if (allow && provider != qt::ProviderChoice::Offline) s.w->consentStore().grant(qt::consentRequestFor(p), qt::ConsentScope::Session);
}
// "Resume interrupted run" in the Session tab.
void pressResume(StudioWindow& s) {
    auto* button = s.w->composerSession()->resumeButton();
    QVERIFY(button->isEnabled());
    button->click();
}
void notResumed(StudioWindow& s, const QString& before, int requests) {
    QVERIFY(!service(s)->isRunning());
    QCOMPARE(s.requests.count(), requests);
    QCOMPARE(record(s), before);
    QVERIFY2(service(s)->resumeInfo().available, qPrintable(service(s)->resumeInfo().reason));
}
}  // namespace

class TestMg4765ResumeModel : public QObject {
    Q_OBJECT
private slots:
    void anotherModelIsAsked();
    void sameNameOtherKind();
    void windowThatCannotAsk();
    void sameModelIsNotAsked_data();
    void sameModelIsNotAsked();
    void flowNamesItsModel();
    void planNotAskedOverADamagedRecord();
    void localModelHasItsName();
    void noAiIsNotResumed();
    void consentRefused();
    void olderRecordIsAsked();
    void modelWithoutANameIsAsked();
    void modelChangedWhileAsked();
    void toolsSwitchedOffAsks();
    void savedInputLimitHoldsAfterResume();
    void unreadableRoleSettingsAreSaid();  // MG-1375
    void oneFailedReadIsSaid();
    void readFailsAtTheResumeOnly();
    void lostRequestAsksToo();
    void unusableAnswerAsks();
    void goingBackToTheSettingsAsks();
    void runLimitStopsByName();
    void noRunCallsLeftIsNotResumed();
    void fewerCallsThanRolesIsSaid();
    void lostAnswerWithoutCallsHasNoRetry();
    void noCallsLeftIsNotResumed();
    void otherAbilitiesAsk();
    void toolsOffKeepsAnswersAndPlan();
    void modelGoneKeepsTheRun();
    void decisionStoredAfterConsent();
    void decisionsStoredTogether();
    void noPriceIsNotResumed();
    void limitKeepsTheRun();
    void waitingPlanKeepsItsConnection_data();
    void waitingPlanKeepsItsConnection();
    void refusedResumeKeepsTheEndedRun();
    void cancelledPlanAllowsResume();
    void resumeWaitsForASong_data();  // MG-4707 FR-007, FR-009
    void resumeWaitsForASong();
};

void TestMg4765ResumeModel::anotherModelIsAsked() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(runModel(s), std::string("claude-test-model/claude"));
    const QString before = record(s);
    const std::string notes = toJson(s.w->document()->comp()).dump();
    choose(s, qt::ProviderChoice::Claude, kOther);
    s.w->composerSession()->providerCheck()->setChecked(false);
    // MG-4844 amendment 001: the AI of now stands beside the button before the press.
    QCOMPARE(s.w->composerSession()->findChild<QLabel*>("sessionGoesTo")->text(),
             "Resume interrupted run: Goes to: Claude API, claude-other-model (paid). Account: " + ModelManager::storedKeyName() + ".");

    for (const QString& no : {QStringLiteral("Cancel"), QString(), QStringLiteral("(Escape)")}) {
        Presser answer(no);
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        const QString asked = answer.asked.front();
        QVERIFY2(asked.startsWith("This run last went on with claude-test-model (Claude API). Now claude-other-model (Claude API) is chosen."), qPrintable(asked));
        QVERIFY2(asked.contains("the rest of the run is asked of claude-other-model (Claude API)") && asked.endsWith("This Resume has sent nothing yet."), qPrintable(asked));
        QCOMPARE(answer.defaults.front(), QStringLiteral("Cancel"));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(toJson(s.w->document()->comp()).dump(), notes);
        QVERIFY2(service(s)->statusText().contains("Not resumed: this run last went on with claude-test-model (Claude API), and claude-other-model "
                                                   "(Claude API) is chosen now. To go on with claude-test-model (Claude API), choose it in the "
                                                   "Models panel and resume again. Nothing was sent by this Resume."),
                 qPrintable(service(s)->statusText()));
    }
    {  // Yes: it goes on with the other model, and is interrupted again
        Presser answer(kGoOn);
        interruptAt(s, 1);
        pressResume(s);
        QVERIFY2(service(s)->isRunning(), qPrintable(service(s)->statusText()));
        QCOMPARE(runModel(s), std::string("claude-other-model/claude"));
        QCOMPARE(earlier(s), std::string("claude-test-model/claude;"));
        interrupted(s, 3);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(answer.asked.size(), 1);
        song.nothingAskedTwice();
        if (QTest::currentTestFailed()) return;
    }
    {  // the other model is the run's model now
        Presser answer(QStringLiteral("Cancel"));
        interruptAt(s, 1);
        pressResume(s);
        interrupted(s, 4);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
        QCOMPARE(earlier(s), std::string("claude-test-model/claude;"));
    }
    choose(s, qt::ProviderChoice::Claude, QString::fromLatin1(kStudioModel));
    Presser answer(kGoOn);
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 5);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);
    QCOMPARE(runModel(s), std::string("claude-test-model/claude"));
    QCOMPARE(earlier(s), std::string("claude-test-model/claude;claude-other-model/claude;"));
    song.nothingAskedTwice();
}

void TestMg4765ResumeModel::sameNameOtherKind() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    choose(s, qt::ProviderChoice::LocalCompatible, QString::fromLatin1(kStudioModel));
    Presser answer(QStringLiteral("Cancel"));
    pressResume(s);
    QCOMPARE(answer.asked.size(), 1);
    QVERIFY2(answer.asked.front().startsWith("This run last went on with claude-test-model (Claude API). Now claude-test-model (local AI) is chosen."),
             qPrintable(answer.asked.front()));
    notResumed(s, before, 2);
}

void TestMg4765ResumeModel::windowThatCannotAsk() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    choose(s, qt::ProviderChoice::Claude, kOther);
    service(s)->setModelChangePrompter({});
    QVERIFY(!service(s)->resumeRun());
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.contains("claude-test-model (Claude API)") && said.contains("claude-other-model (Claude API)"), qPrintable(said));
}

void TestMg4765ResumeModel::sameModelIsNotAsked_data() {
    QTest::addColumn<bool>("local");
    QTest::newRow("Claude") << false;
    QTest::newRow("local AI") << true;
}
void TestMg4765ResumeModel::sameModelIsNotAsked() {
    QFETCH(bool, local);
    Song song;
    auto& s = song.s;
    song.open(local ? Way::Local : Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    Presser answer(QStringLiteral("Cancel"));
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    QCOMPARE(runModel(s), std::string(local ? "claude-test-model/local-compatible" : "claude-test-model/claude"));
    QCOMPARE(earlier(s), std::string());
    song.nothingAskedTwice();
}

// "Compose with AI": plan, approve, generation. The run's record names the model of the flow's connection.
void TestMg4765ResumeModel::flowNamesItsModel() {
    StudioWindow s;
    s.open({});
    if (QTest::currentTestFailed()) return;
    s.requests.answer = kPlan.toStdString();
    askForTools(s);
    QVERIFY(s.w->composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A warm evening song with a walking bass line and soft keys.";
    brief.tempo = 100;
    s.w->findChild<BriefPanel*>()->setBrief(brief);
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    settle();
    QVERIFY2(flow->proposal().has_value(), qPrintable(flow->statusText()));
    const int planned = s.requests.count();
    interruptAt(s, 2);
    QVERIFY2(flow->approvePlan(), qPrintable(flow->statusText()));
    interrupted(s, planned + 2);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(runModel(s), std::string("claude-test-model/claude"));
    Presser answer(QStringLiteral("Cancel"));
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, planned + 3);
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
}

// MG-4783: the generation would be refused because of the earlier run's record, so the plan is not asked for and paid first.
void TestMg4765ResumeModel::planNotAskedOverADamagedRecord() {
    for (const bool charges : {true, false}) {
        Song song;
        auto& s = song.s;
        song.open(Way::Claude, charges);
        if (QTest::currentTestFailed()) return;
        song.run();
        if (QTest::currentTestFailed()) return;
        song.reopenWithRecord(QStringLiteral("not a record"));
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.w->composeWithAi());
        settle();
        composer::SongBrief brief;
        brief.prompt = "A warm evening song with a walking bass line and soft keys.";
        s.w->findChild<BriefPanel*>()->setBrief(brief);
        AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
        QVERIFY(!flow->askForPlan());
        flow->waitForIdle();
        settle();
        QCOMPARE(s.requests.count(), 2);
        QVERIFY2(flow->statusText().startsWith("Not started: the records of an earlier AI run in this song can't be read (composer.resume)"), qPrintable(flow->statusText()));
        QCOMPARE(record(s), QStringLiteral("not a record"));
    }
}

void TestMg4765ResumeModel::localModelHasItsName() {
    Song song;
    auto& s = song.s;
    song.open(Way::Local);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(runModel(s), std::string("claude-test-model/local-compatible"));
    const QString before = record(s);
    choose(s, qt::ProviderChoice::LocalCompatible, QStringLiteral("another-local-model"));
    Presser answer(QStringLiteral("Cancel"));
    pressResume(s);
    QCOMPARE(answer.asked.size(), 1);
    QVERIFY2(answer.asked.front().startsWith("This run last went on with claude-test-model (local AI). Now another-local-model (local AI) is chosen."),
             qPrintable(answer.asked.front()));
    notResumed(s, before, 2);
}

void TestMg4765ResumeModel::noAiIsNotResumed() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    choose(s, qt::ProviderChoice::Offline, {});
    Presser answer(kGoOn);
    pressResume(s);
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    const QString said = service(s)->statusText();
    QVERIFY2(said.contains("Not resumed: claude-test-model (Claude API) can't be used now. The run is kept. Offline: "), qPrintable(said));
}

// Two models without a name may be two different ones: the person is asked.
void TestMg4765ResumeModel::modelWithoutANameIsAsked() {
    Song song;
    auto& s = song.s;
    song.open(Way::Local);
    if (QTest::currentTestFailed()) return;
    s.w->composerSession()->setProviderSupplier([&s] {
        qt::AdapterSpec spec;
        spec.kind = ai::ProviderKind::LocalCompatible;
        ComposerSessionPanel::ProviderAccess a;
        a.provider = std::make_shared<MockRequests::Adapter>(s.requests, spec);
        return a;
    });
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    Presser answer(QStringLiteral("Cancel"));
    pressResume(s);
    QCOMPARE(answer.asked.size(), 1);
    QVERIFY2(answer.asked.front().startsWith("This run last went on with a model without a name (local AI). Now a model without a name (local AI) is chosen."),
             qPrintable(answer.asked.front()));
    notResumed(s, before, 2);
}

// The settings change after the question named a model: a third model gets nothing.
void TestMg4765ResumeModel::modelChangedWhileAsked() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    choose(s, qt::ProviderChoice::Claude, kOther);
    int asked = 0;
    service(s)->setModelChangePrompter([&](const QString&, const QString& now) {
        ++asked;
        if (now != QStringLiteral("claude-other-model (Claude API)")) return false;
        choose(s, qt::ProviderChoice::Claude, QStringLiteral("claude-third-model"));
        return true;
    });
    pressResume(s);
    QCOMPARE(asked, 1);
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(s)->statusText().contains("Not resumed: the chosen model changed from claude-other-model (Claude API) to claude-third-model "
                                               "(Claude API) while Resume was starting. Nothing was sent by this Resume;"),
             qPrintable(service(s)->statusText()));
}

// Yes to the other model is no consent: the person refuses that, and the run is not finished offline.
void TestMg4765ResumeModel::consentRefused() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    choose(s, qt::ProviderChoice::Claude, kOther);
    s.w->consentStore().revokeAll();
    int consentAsked = 0;
    s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
        ++consentAsked;
        return qt::ConsentScope::None;
    });
    Presser answer(kGoOn);
    pressResume(s);
    QCOMPARE(answer.asked.size(), 1);
    QCOMPARE(consentAsked, 1);
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(s)->statusText().contains("can't be used now. The run is kept. Offline: network use was not allowed; nothing is sent."),
             qPrintable(service(s)->statusText()));
}

void TestMg4765ResumeModel::olderRecordIsAsked() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    Json old = Json::object();
    const Json now = fields(s);
    for (const auto& [key, value] : now.asObject())
        if (key != "model" && key != "provider") old[key] = value;
    song.reopenWithRecord(QString::fromStdString(old.dump()));
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    {
        Presser answer(QStringLiteral("Cancel"));
        pressResume(s);
        QVERIFY2(answer.asked.size() == 1, qPrintable(service(s)->statusText()));
        QVERIFY2(answer.asked.front().startsWith("The record of this run doesn't say which model it started with. Now claude-test-model (Claude API) is chosen."),
                 qPrintable(answer.asked.front()));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
    }
    Presser answer(kGoOn);
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(runModel(s), std::string("claude-test-model/claude"));
    QCOMPARE(earlier(s), std::string("/;"));  // a model worked on it that nobody noted
}

// Ruling 366: the same model, but the role's tools are switched off since: its request is another one, so its answer would be
// asked and paid for again. The person decides that before anything is sent.
void TestMg4765ResumeModel::toolsSwitchedOffAsks() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    const auto loops = song.loops();
    service(s)->setRoleToolsDisabled([] {
        const auto all = orch::aiSongSessionRoles();
        return std::set<std::string>(all.begin(), all.end());
    });
    for (const QString& no : {QStringLiteral("Cancel"), QString(), QStringLiteral("(Escape)")}) {
        Presser answer(no);
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        const QString asked = answer.asked.front();
        QVERIFY2(asked.startsWith("1 role(s) that already answered would be asked again: ") && asked.contains(". That can cost money again."), qPrintable(asked));
        QCOMPARE(answer.defaults.front(), QStringLiteral("Cancel"));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
        QVERIFY(song.loops() == loops);  // the look recorded nothing
        QVERIFY2(service(s)->statusText().startsWith("Not resumed: ") && service(s)->statusText().endsWith("The run is kept. Nothing was sent by this Resume."),
                 qPrintable(service(s)->statusText()));
    }
    Presser answer(QStringLiteral("Ask again (may charge again)"));
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);  // not a second time while the run goes on
    const auto now = song.loops();
    QVERIFY2(now.size() == loops.size() + 1, song.told());  // MG-4749: a request without tools has a record of its own name
}

// MG-1375: the input limit saved for a role in this song holds in the window's run and after a resume: the paid turn counts, no
// role sends a second one, and the reason is shown with the role's offline part.
void TestMg4765ResumeModel::savedInputLimitHoldsAfterResume() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    ai::ProfileCapabilities caps;
    caps.toolUse = caps.remote = true;
    ai::ProviderProfileRegistry reg;
    const auto claude = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude test profile").take();
    QVERIFY(reg.add(claude).ok());
    orch::RoleConfigService saved(s.w->document()->workspaceService()->store());
    for (const auto& role : Song::twoRoles()) {
        auto c = orch::defaultRoleConfiguration(role);
        c.providerProfile = claude.id;
        c.model = claude.model;
        c.budget.maxRequests = 4;
        c.budget.maxLoopInputMultiple = 1;
        c.settings.toolsEnabled = true;
        const auto kept = saved.save(c, 0, orch::TaskActor::user(), true, reg, ai::ConsentPolicy{});
        QVERIFY2(kept.ok(), kept.ok() ? "" : kept.error().message.c_str());
    }
    song.run(1, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    Presser answer(QStringLiteral("Cancel"));
    pressResume(s);
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    settle();
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    const auto loops = ws::recordedLoops(s.w->document()->workspaceService()->store(), {});
    QVERIFY(loops.ok());
    int sent = 0;
    for (const auto& l : loops.value()) {
        QVERIFY2(l.countedSends <= 1, song.told());
        sent += l.countedSends;
    }
    QCOMPARE(sent, s.requests.count());
    int named = 0;
    for (const auto& o : service(s)->coordinator()->roleOutcomes()) named += o.limitText.find("it could go past the input limit of ") != std::string::npos;
    QVERIFY2(named >= 2, song.told());
    // The window says it with the two roles that the person set a limit for, and behind each which of its reviews went on offline.
    const QString said = service(s)->statusText();
    QVERIFY2(said.contains("2 role(s) were done offline (Harmonic analyst with its reviews Music theorist and Harmony specialist, Rhythmic analyst with its review "
                               "Rhythm specialist), ") && said.contains("because a request was not sent: ") && said.contains("input limit of ") &&
                 said.contains("It is not asked again."), song.told());
}

// MG-1375 with ruling 612: saved role settings that can't be read. A limit in them can't be kept, so the start is refused by name and nothing is sent.
void TestMg4765ResumeModel::unreadableRoleSettingsAreSaid() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    ws::WorkspaceService* svc = s.w->document()->workspaceService();
    {  // a record of the kind that keeps the role settings, with something else in it
        ws::IdGenerator ids;
        auto tx = std::move(svc->store().write()).take();
        const auto about = tx->workspace();
        QVERIFY(about.ok() && about.value().has_value());
        QVERIFY(tx->appendEvent({ids.next<ws::IdKind::Event>().value(), orch::kRoleConfigEvent, about.value()->id.str(), "{}", ws::utcNow()}).ok());
        QVERIFY(tx->commit().ok());
    }
    QVERIFY(!orch::RoleConfigService(svc->store()).all().ok());
    // Ruling 612 (MG-1313 against MG-4765, money): unreadable role settings refuse the start by name, and nothing is sent.
    ComposerSessionService::StartParams p;
    p.useProvider = p.useTools = true;
    p.providerCalls = 32;
    p.roles = Song::twoRoles();
    const int before = s.requests.count();
    QVERIFY2(!service(s)->startFromPlanText(kPlan, p), song.told());
    QCOMPARE(s.requests.count(), before);
    QVERIFY2(service(s)->statusText().contains("orch.roleconfig.corrupt") && service(s)->statusText().contains("Nothing was sent."), song.told());
}

// MG-1375: only one of the two reads at the start fails and the other one works: the run goes without tools, so this run says it. Its
// record keeps that: after a restart of the studio, with settings that can be read, the resumed run still has no tools and says it again.
void TestMg4765ResumeModel::oneFailedReadIsSaid() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    int reads = 0;
    service(s)->setRoleToolsDisabled([&reads]() -> Result<std::set<std::string>> {
        if (++reads == 1) return Error{"ws.busy", "the song was busy"};
        return std::set<std::string>{};
    });
    const QString notice = QStringLiteral("The saved settings of the roles could not be read: the song was busy. So no role used musical tools in this run.");
    song.run(1, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    QCOMPARE(reads, 1);
    for (const auto& l : ws::recordedLoops(s.w->document()->workspaceService()->store(), {}).value()) QVERIFY2(!l.withTools, song.told());
    QVERIFY2(service(s)->statusText().contains(notice), song.told());
    QCOMPARE(fields(s)["tools_off_why"].asString(), std::string("the song was busy"));

    song.reopenWithRecord(record(s));
    if (QTest::currentTestFailed()) return;
    Presser answer(kGoOn);
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 2);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    for (const auto& l : ws::recordedLoops(s.w->document()->workspaceService()->store(), {}).value()) QVERIFY2(!l.withTools, song.told());
    QVERIFY2(service(s)->statusText().contains(notice), song.told());
}

// MG-1375: the settings are read at the start, and the first part uses its tools; at the resume they can't be read. The window says that
// of the part after the resume only.
void TestMg4765ResumeModel::readFailsAtTheResumeOnly() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    int reads = 0;
    service(s)->setRoleToolsDisabled([&reads]() -> Result<std::set<std::string>> {
        if (++reads == 2) return Error{"ws.busy", "the song was busy"};
        return std::set<std::string>{};
    });
    song.run(2, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    QCOMPARE(reads, 1);
    QVERIFY(!fields(s).contains("tools_off_why"));
    const auto withTools = [&s] {
        int n = 0;
        for (const auto& l : ws::recordedLoops(s.w->document()->workspaceService()->store(), {}).value()) n += l.withTools ? 1 : 0;
        return n;
    };
    const int before = withTools();
    QVERIFY2(before > 0, song.told());
    Presser answer(QStringLiteral("Ask again (may charge again)"));  // ruling 366: without tools the role's request is another one
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);
    QCOMPARE(reads, 2);
    QCOMPARE(fields(s)["tools_off_why"].asString(), std::string("the song was busy"));
    QVERIFY(fields(s)["tools_off_since_resume"].asBool());  // so the next resume says the same
    QCOMPARE(withTools(), before);  // no tool loop after the resume
    const QString said = service(s)->statusText();
    QVERIFY2(said.contains("When the run was resumed, the saved settings of the roles could not be read: the song was busy. So no role used musical tools after the "
                           "resume; the part before it used them as set."), song.told());
    QVERIFY2(!said.contains("in this run"), song.told());
}

// A request of the first part got no answer and may have been charged. With the same settings too, the person decides about it before the
// run goes on; without an answer again the run stops at that role. With other settings the role's paid second review isn't given up unsaid.
void TestMg4765ResumeModel::lostRequestAsksToo() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = [tools = s.requests.shape, &s](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        if (s.requests.count() != 1 && s.requests.count() != 3) return tools(req, r);
        r.ok = false;
        r.text.clear();
        r.stopReason = ai::StopReason::None;
        r.failure = ai::makeFailure(ai::FailureKind::Timeout, "net.uncertain_delivery", "no answer came (test)");
        r.failure.held = true;
    };
    song.run();
    if (QTest::currentTestFailed()) return;
    {
        const QString before = record(s);
        Presser answer({});
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        QVERIFY2(answer.asked.front().startsWith("Turn 1 of ") && answer.asked.front().contains("was sent, but no answer came. It may already have been charged."),
                 qPrintable(answer.asked.front()));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
    }
    {
        Presser answer(QStringLiteral("Retry"));
        pressResume(s);
        interrupted(s, 3);
        if (QTest::currentTestFailed()) return;
        const QString said = service(s)->statusText();
        QVERIFY2(said.startsWith("Stopped at ") && said.contains("The last request may have been charged; Resume asks you about it first."),
                 song.told() + "\n" + answer.asked.join('\n').toUtf8());
        for (const auto& p : service(s)->coordinator()->proposals()) QVERIFY(p.author.kind != orch::ProposalAuthorKind::OfflineEngine);
    }
    const QString before = record(s);
    service(s)->setRoleToolsDisabled([] {
        const auto all = orch::aiSongSessionRoles();
        return std::set<std::string>(all.begin(), all.end());
    });
    {
        Presser answer({});
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        notResumed(s, before, 3);
        if (QTest::currentTestFailed()) return;
    }
    Presser answer(QStringLiteral("Retry"));  // is the answer for the changed request too: no second question
    pressResume(s);
    QVERIFY2(answer.asked.size() == 1, answer.asked.join('\n').toUtf8() + "\n" + song.told());
    // The role's second review was answered with tools. Without them it would be another request, and "Retry" takes the role's last call.
    QVERIFY2(service(s)->statusText().contains("these roles would be asked again, but their calls for this run are used up: "), song.told());
    notResumed(s, before, 3);
}

// Something came back, but it was not what the role asked for, so the song holds no answer. It was paid for all the same.
void TestMg4765ResumeModel::unusableAnswerAsks() {
    Song song;
    auto& s = song.s;
    song.tools = false;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.answer = "OK";
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    song.tools = true;
    choose(s, qt::ProviderChoice::Claude, QString::fromLatin1(kStudioModel));
    Presser answer(QStringLiteral("Cancel"));
    pressResume(s);
    QVERIFY2(answer.asked.size() == 1, answer.asked.join('\n').toUtf8() + "\n" + song.told());
    QVERIFY2(answer.asked.front().contains(" role(s) were asked and the song holds no answer; they would be asked again: ") &&
                 answer.asked.front().contains("The earlier request may have been charged. That can cost money again."),
             qPrintable(answer.asked.front()));
    notResumed(s, before, 2);
}

// Ruling 412: other settings, and then the first ones again. What was sent in between counts, and nothing is paid twice without the question.
void TestMg4765ResumeModel::goingBackToTheSettingsAsks() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run(2, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    service(s)->setRoleToolsDisabled([] {
        const auto all = orch::aiSongSessionRoles();
        return std::set<std::string>(all.begin(), all.end());
    });
    {
        Presser answer(QStringLiteral("Ask again (may charge again)"));
        interruptAt(s, 1);
        pressResume(s);
        interrupted(s, 3);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(answer.asked.size(), 1);
    }
    service(s)->setRoleToolsDisabled([] { return std::set<std::string>(); });
    const QString before = record(s);
    {
        Presser answer(QStringLiteral("Cancel"));
        pressResume(s);
        QVERIFY2(answer.asked.size() == 1, song.told());
        QVERIFY2(answer.asked.front().contains("1 role(s) that already answered would be asked again: "), qPrintable(answer.asked.front()));
        notResumed(s, before, 3);
        if (QTest::currentTestFailed()) return;
    }
    Presser answer(QStringLiteral("Ask again (may charge again)"));
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 4);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);
}

// Ruling 412: the run may send two requests, and both are sent. The role that needs a third stops the run; nothing is made offline.
void TestMg4765ResumeModel::runLimitStopsByName() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run(2, 2);
    if (QTest::currentTestFailed()) return;
    pressResume(s);
    interrupted(s, 2);
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    const auto* role = orch::findRoleProfile(service(s)->coordinator()->stoppedAt());
    QVERIFY(role);
    QVERIFY2(said.startsWith(QStringLiteral("Stopped at %1: this run has no calls left. Nothing more was sent and the run is kept.").arg(QString::fromStdString(role->title))),
             qPrintable(said));
    for (const auto& p : service(s)->coordinator()->proposals()) QVERIFY(p.author.kind != orch::ProposalAuthorKind::OfflineEngine);
}

// Ruling 412: the first role has a call left, the whole run has none. Its request has changed: no question, and nothing is sent.
void TestMg4765ResumeModel::noRunCallsLeftIsNotResumed() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = [tools = s.requests.shape, &s](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        if (s.requests.count() > 1) return tools(req, r);
        r.text = "{}";  // the first role is done after one of its two calls
    };
    song.run(3, 3);
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    service(s)->setRoleToolsDisabled([] { return std::set<std::string>{orch::aiSongSessionRoles().front()}; });
    Presser answer(QStringLiteral("Ask again"));
    pressResume(s);
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    notResumed(s, before, 3);
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Not resumed: with the settings of now these roles would be asked again, but this run has no calls left: ") &&
                 said.endsWith("The run is kept. Nothing was sent by this Resume."),
             qPrintable(said));
}

// Ruling 412: two roles would be asked again and the run may send one more request. The question says so, and one is sent.
void TestMg4765ResumeModel::fewerCallsThanRolesIsSaid() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = [tools = s.requests.shape, &s](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        if (s.requests.count() > 2) return tools(req, r);
        r.text = "{}";  // the first role is done after one request for each of its two reviews
    };
    song.run(3, 4);
    if (QTest::currentTestFailed()) return;
    service(s)->setRoleToolsDisabled([] {
        const auto all = orch::aiSongSessionRoles();
        return std::set<std::string>(all.begin(), all.end());
    });
    Presser answer(QStringLiteral("Ask again"));
    pressResume(s);
    interrupted(s, 4);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);
    QVERIFY2(answer.asked.front().contains("2 role(s) that already answered would be asked again: ") &&
                 answer.asked.front().contains("This run may send only 1 more request(s), so it stops before all of them are asked."),
             answer.asked.front().toUtf8() + "\n" + song.told());
    const QString said = service(s)->statusText();  // MG-5293: before it, whose answer could not be used
    QVERIFY2(said.contains(" Stopped at ") && said.contains(": this run has no calls left. Nothing more was sent and the run is kept."), qPrintable(said));
}

// Ruling 412: the first role's answer was lost and the run has sent all that it may. Retry isn't offered; nothing is sent.
void TestMg4765ResumeModel::lostAnswerWithoutCallsHasNoRetry() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = [tools = s.requests.shape, &s](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        if (s.requests.count() != 1) return tools(req, r);
        r.ok = false;
        r.text.clear();
        r.stopReason = ai::StopReason::None;
        r.failure = ai::makeFailure(ai::FailureKind::Timeout, "net.uncertain_delivery", "no answer came (test)");
        r.failure.held = true;
    };
    song.run(2, 2);
    if (QTest::currentTestFailed()) return;
    {
        const QString before = record(s);
        Presser answer(QStringLiteral("Retry"));  // no such button: Escape
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        QVERIFY2(answer.asked.front().contains("This run has no calls left, so the turn can't be sent again.") && !answer.asked.front().contains("Retry"),
                 qPrintable(answer.asked.front()));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
    }
    Presser answer(QStringLiteral("Abandon"));
    pressResume(s);
    interrupted(s, 2);
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Stopped at ") && said.contains(": this run has no calls left."), qPrintable(said));
}

// The first role has used its four calls. With other settings it can't be asked again: no question, and nothing is sent.
void TestMg4765ResumeModel::noCallsLeftIsNotResumed() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run(orch::kDefaultRoleToolTurns);
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    service(s)->setRoleToolsDisabled([] {
        const auto all = orch::aiSongSessionRoles();
        return std::set<std::string>(all.begin(), all.end());
    });
    Presser answer(QStringLiteral("Ask again"));
    pressResume(s);
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    notResumed(s, before, orch::kDefaultRoleToolTurns);
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Not resumed: with the settings of now these roles would be asked again, but their calls for this run are used up: ") &&
                 said.endsWith("The run is kept. Nothing was sent by this Resume."),
             qPrintable(said));
}

// A model that can't use tools is followed by one that can: after the question about the model comes the one about paying again.
void TestMg4765ResumeModel::otherAbilitiesAsk() {
    Song song;
    auto& s = song.s;
    song.tools = false;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    song.tools = true;
    choose(s, qt::ProviderChoice::Claude, kOther);
    Presser answer(kGoOn);  // the second question has no such button: Escape
    pressResume(s);
    QCOMPARE(answer.asked.size(), 2);
    QVERIFY2(answer.asked.back().contains("would be asked again: ") && answer.asked.back().contains("The model that is chosen now does not charge."),
             qPrintable(answer.asked.back()));
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    service(s)->setAskAgainPrompter({});  // a window that cannot ask
    pressResume(s);
    QCOMPARE(answer.asked.size(), 3);  // the model only
    notResumed(s, before, 2);
}

// Without tools, and then with a model on this computer: the stored answers are used, and the run can be resumed once more.
void TestMg4765ResumeModel::toolsOffKeepsAnswersAndPlan() {
    Song song;
    auto& s = song.s;
    song.tools = false;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    interruptAt(s, 2);
    QVERIFY2(service(s)->startFromPlanText(kPlan, p), qPrintable(service(s)->statusText()));
    interrupted(s, 2);
    if (QTest::currentTestFailed()) return;
    const std::string plan = fields(s)["plan"].asString();
    QVERIFY(!plan.empty());
    s.w->providerFactory().setAdapterBuilder([&s, &song](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<Song::Model>(s.requests, spec, false, false, song.connections, song.built, song.sentBy);
    });
    choose(s, qt::ProviderChoice::LocalCompatible, QStringLiteral("a-local-model"));
    Presser answer(kGoOn);
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answer.asked.size(), 1);  // the model only
    QCOMPARE(fields(s)["plan"].asString(), plan);
    song.nothingAskedTwice();
}

// Ruling 348: the provider doesn't offer the model any more. The run stops there; nothing is made offline in its place.
void TestMg4765ResumeModel::modelGoneKeepsTheRun() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const auto shape = s.requests.shape;
    s.requests.shape = [](const ai::StructuredRequest&, ai::StructuredResponse& r) {
        r.ok = false;
        r.text.clear();
        r.stopReason = ai::StopReason::None;
        r.failure = ai::makeFailure(ai::FailureKind::NotFound, "anthropic.not_found_error", "no such model (test)", 404);
    };
    pressResume(s);
    interrupted(s, 3);  // one request, and the run can be resumed
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Stopped at ") && said.contains(": claude-test-model (Claude API) can't be used now. The run is kept. no such model (test)"), qPrintable(said));
    QVERIFY2(!said.contains("may have been charged"), qPrintable(said));
    QVERIFY2(!said.contains("offline", Qt::CaseInsensitive), qPrintable(said));
    QCOMPARE(service(s)->coordinator()->status(), orch::SessionStatus::Cancelled);
    for (const auto& p : service(s)->coordinator()->proposals()) QVERIFY(p.author.kind != orch::ProposalAuthorKind::OfflineEngine);
    QVERIFY(service(s)->resumeInfo().decisions.empty());  // the provider refused it: nothing to decide
    s.requests.shape = shape;
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 4);
    if (QTest::currentTestFailed()) return;
    for (const auto& l : song.loops()) QVERIFY2(l.find("-g") == std::string::npos, l.c_str());
}

// An answer that never came is the person's decision. It is stored when the run goes on, not when the connection is refused.
void TestMg4765ResumeModel::decisionStoredAfterConsent() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run(2, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    const auto shape = s.requests.shape;
    s.requests.shape = [](const ai::StructuredRequest&, ai::StructuredResponse& r) {
        r.ok = false;
        r.text.clear();
        r.stopReason = ai::StopReason::None;
        r.failure = ai::makeFailure(ai::FailureKind::Timeout, "net.uncertain_delivery", "no answer came (test)");
        r.failure.held = true;
    };
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(s)->statusText().contains("The last request may have been charged; Resume asks you about it first."), qPrintable(service(s)->statusText()));
    QCOMPARE(int(service(s)->resumeInfo().decisions.size()), 1);
    s.requests.shape = shape;
    for (const QString& no : {QString(), QStringLiteral("(Escape)")}) {  // Enter never pays, and Escape decides nothing
        const QString kept = record(s);
        Presser answer(no);
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        QVERIFY2(answer.asked.front().contains("its answer was not saved"), qPrintable(answer.asked.front()));
        QCOMPARE(answer.defaults.front(), QStringLiteral("Cancel"));
        notResumed(s, kept, 3);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(int(service(s)->resumeInfo().decisions.size()), 1);
    }
    int decided = 0;
    service(s)->setLoopDecisionPrompter([&decided](const ComposerSessionService::LoopDecision&) {
        ++decided;
        return ComposerSessionService::LoopChoice::Retry;
    });
    const QString before = record(s);
    s.w->consentStore().revokeAll();
    s.w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::None; });
    pressResume(s);
    notResumed(s, before, 3);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(decided, 1);
    QCOMPARE(int(service(s)->resumeInfo().decisions.size()), 1);  // still open
    s.w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    interruptAt(s, 1);
    pressResume(s);
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    QVERIFY2(s.requests.count() == 4, song.told());
    interrupted(s, 4);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(decided, 2);
    QVERIFY(service(s)->resumeInfo().decisions.empty());
}

// Two answers were lost and the person decides about both. The second decision can't be stored: the first isn't kept either.
void TestMg4765ResumeModel::decisionsStoredTogether() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    s.requests.shape = [tools = s.requests.shape, &s](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        if (s.requests.count() > 2) return tools(req, r);
        r.ok = false;
        r.text.clear();
        r.stopReason = ai::StopReason::None;
        r.failure = ai::makeFailure(ai::FailureKind::Timeout, "net.uncertain_delivery", "no answer came (test)");
        r.failure.held = true;
    };
    song.run(3);
    if (QTest::currentTestFailed()) return;
    const auto open = service(s)->resumeInfo().decisions;
    QVERIFY2(open.size() == 2, song.told());
    const QString before = record(s);
    QStringList asked;
    service(s)->setLoopDecisionPrompter([&](const ComposerSessionService::LoopDecision& d) {
        asked << d.loop;
        if (asked.size() == 2)  // another window decides about it first
            if (const auto st = ws::resolveUnknownTurn(s.w->document()->workspaceService()->store(), d.task, d.loop.toStdString(), ws::Resolution::Abandon,
                                                       ws::Actor::user(), true, true);
                !st.ok())
                qFatal("%s", st.error().message.c_str());
        return ComposerSessionService::LoopChoice::Abandon;
    });
    pressResume(s);
    QCOMPARE(asked.size(), 2);
    notResumed(s, before, 3);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(s)->statusText().startsWith("Not resumed: ") && service(s)->statusText().contains("ws.toolloop.state"), song.told());
    const auto left = service(s)->resumeInfo().decisions;
    QVERIFY2(left.size() == 1 && left.front().loop == asked.front(), song.told());
}

// Ruling 348: a paid model without a price would refuse every request: Resume says so and changes nothing.
void TestMg4765ResumeModel::noPriceIsNotResumed() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    Start how;
    how.paidAddress = true;
    how.priced = false;
    s.setLimits(how);
    Presser answer(kGoOn);
    pressResume(s);
    notResumed(s, before, 2);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Not resumed: claude-test-model (Claude API) can't be used now. The run is kept. no price for the billable model"), qPrintable(said));
}

// The person's request limit is reached while a resumed run goes on: it stops there, says so and names Resume.
void TestMg4765ResumeModel::limitKeepsTheRun() {
    Song song;
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    Start how;
    how.paidAddress = true;
    how.maxRequests = 3;
    s.setLimits(how);
    pressResume(s);
    interrupted(s, 3);  // one more, then the limit
    if (QTest::currentTestFailed()) return;
    const QString said = service(s)->statusText();
    QVERIFY2(said.startsWith("Stopped at ") && said.contains(": a usage limit was reached. The run is kept; its remaining roles were not made offline. Choose Resume interrupted run"),
             qPrintable(said));
    QCOMPARE(service(s)->coordinator()->status(), orch::SessionStatus::Cancelled);
    how.maxRequests = 0;
    s.setLimits(how);
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 4);
    if (QTest::currentTestFailed()) return;
    song.nothingAskedTwice();
}

namespace {
void showBranch(StudioWindow& s, const char* branch) {
    QString why;
    QVERIFY2(s.w->document()->switchBranch(QString::fromLatin1(branch), nullptr, &why), qPrintable(why));
    settle();
}
// Branch "Other" has an interrupted run of two requests. Another run is made on main, which is shown.
void twoBranches(Song& song, const ComposerSessionService::StartParams& p) {
    auto& s = song.s;
    song.open(Way::Claude, true);
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.w->document()->workspaceService()->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    showBranch(s, "Other");
    song.run(2, 32, Song::twoRoles());
    if (QTest::currentTestFailed()) return;
    showBranch(s, "main");
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(s)->startFromPlanText(kPlan, p), qPrintable(service(s)->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    settle();
}
// The same, and the plan of the run on main waits for the person.
void planWaits(Song& song, ComposerSessionService::StartParams& p) {
    auto& s = song.s;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.roles = orch::defaultSessionRoles();
    p.roles.insert(p.roles.begin(), orch::kLeadComposerRole);
    p.leadBrief.emplace().durationSeconds = 30;
    twoBranches(song, p);
    if (QTest::currentTestFailed()) return;
    QVERIFY(service(s)->coordinator() && service(s)->coordinator()->status() == orch::SessionStatus::AwaitingApproval);
    QVERIFY(s.requests.count() > 2);
}
}  // namespace

// A run waits for the decision about its plan while something else asks for a connection and is refused, or the settings change.
// The run then goes on with its own connection only.
void TestMg4765ResumeModel::waitingPlanKeepsItsConnection_data() {
    QTest::addColumn<QString>("meanwhile");
    QTest::addColumn<bool>("approve");
    for (const char* meanwhile : {"consent refused", "ask again cancelled", "settings refused", "another model chosen"})
        for (const bool approve : {true, false})
            QTest::addRow("%s, %s", meanwhile, approve ? "approve" : "reject") << QString::fromLatin1(meanwhile) << approve;
}

void TestMg4765ResumeModel::waitingPlanKeepsItsConnection() {
    QFETCH(QString, meanwhile);
    QFETCH(bool, approve);
    Song song;
    auto& s = song.s;
    ComposerSessionService::StartParams p;
    planWaits(song, p);
    if (QTest::currentTestFailed()) return;
    const std::string run = fields(s)["run"].asString();
    const int before = s.requests.count();
    const int own = song.sentBy.back();
    int consentAsked = 0;
    Presser answer(QStringLiteral("Cancel"));
    if (meanwhile == "settings refused") {
        auto bad = p;
        bad.maxSteps = 0;
        bad.providerCalls = 1;
        bad.genre = "polka";
        QVERIFY(!service(s)->startFromPlanText(kPlan, bad));
        QVERIFY2(service(s)->statusText().startsWith("Cannot start: maxSteps"), qPrintable(service(s)->statusText()));
    } else if (meanwhile == "another model chosen") {
        choose(s, qt::ProviderChoice::Claude, kOther);
    } else {
        if (meanwhile == "consent refused") {
            choose(s, qt::ProviderChoice::Claude, kOther, false);
            {
                qt::StudioProviderPrefs prices;  // a model without a price is refused before the consent question
                prices.priceModel = kOther;
                prices.inputPerMTok = 3.0;
                prices.outputPerMTok = 15.0;
                QSettings ini(s.ini(), QSettings::IniFormat);
                qt::saveStudioProviderPrefs(ini, prices);
                ini.sync();
            }
            service(s)->setModelChangePrompter([](const QString&, const QString&) { return true; });
            s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
                ++consentAsked;
                return qt::ConsentScope::None;
            });
        } else {
            service(s)->setRoleToolsDisabled([] {
                const auto all = orch::aiSongSessionRoles();
                return std::set<std::string>(all.begin(), all.end());
            });
        }
        showBranch(s, "Other");
        if (QTest::currentTestFailed()) return;
        pressResume(s);
        // Refused before any question, and so before anything of the waiting run changes.
        QCOMPARE(service(s)->statusText(), QStringLiteral("Not resumed: the plan of run %1 waits for your decision. Approve or reject it, or cancel that run, "
                                                          "and resume again. Nothing was sent by this Resume.").arg(QString::fromStdString(run)));
        QVERIFY(!service(s)->isRunning());
        QCOMPARE(consentAsked, 0);
        QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
        showBranch(s, "main");
        if (QTest::currentTestFailed()) return;
    }
    QCOMPARE(s.requests.count(), before);
    QVERIFY2(!song.built[std::size_t(own)].expired(), "the connection of the run whose plan waits is gone");
    // The run's own record says that it goes on before its next request leaves.
    std::string goesOn;
    s.requests.onSend = [&] {
        if (s.requests.count() == before + 1)
            QMetaObject::invokeMethod(service(s), [&] { goesOn = fields(s)["run"].asString() + " " + fields(s)["state"].asString(); }, Qt::BlockingQueuedConnection);
    };
    const auto rows = service(s)->proposalRows();
    const auto row = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; }) - rows.begin();
    const bool decided = approve ? service(s)->approveRow(int(row)) : service(s)->rejectRow(int(row));
    QVERIFY2(decided, qPrintable(service(s)->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    s.requests.onSend = nullptr;
    QVERIFY2(s.requests.count() > before, qPrintable(service(s)->statusText()));
    for (std::size_t i = std::size_t(before); i < song.sentBy.size(); ++i) QVERIFY2(song.sentBy[i] == own, "a request went out over another connection");
    QCOMPARE(goesOn, run + " running");
    // The session's record names the settings of this run, not those of the start that was refused.
    const auto told = ws::parseSessionRecord(s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey)).value_or(QString()).toStdString());
    QVERIFY(told.ok());
    QCOMPARE(told.value().maxSteps, p.maxSteps);
    QCOMPARE(told.value().providerCalls, p.providerCalls);
    QCOMPARE(told.value().genre, p.genre.toStdString());
}

// A run that has ended is still shown, with changes that wait. A Resume on another branch that is refused changes nothing that its record says.
void TestMg4765ResumeModel::refusedResumeKeepsTheEndedRun() {
    Song song;
    auto& s = song.s;
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 31;
    p.maxSteps = 15;
    p.roles = orch::aiSongSessionRoles();
    twoBranches(song, p);
    if (QTest::currentTestFailed()) return;
    const auto waits = [&] {
        const auto rows = service(s)->proposalRows();
        return int(std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; }) - rows.begin());
    };
    const auto told = [&] { return s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey)).value_or(QString()).toStdString(); };
    QVERIFY(service(s)->coordinator()->status() == orch::SessionStatus::Completed);
    QVERIFY2(waits() < int(service(s)->proposalRows().size()), "no change waits");
    const std::string first = told();
    const auto before = ws::parseSessionRecord(first);
    QVERIFY(before.ok());
    const QString run = service(s)->runId();
    s.w->consentStore().revokeAll();
    int consentAsked = 0;
    s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
        ++consentAsked;
        return qt::ConsentScope::None;
    });
    showBranch(s, "Other");
    if (QTest::currentTestFailed()) return;
    pressResume(s);
    QCOMPARE(consentAsked, 1);
    QVERIFY2(service(s)->statusText().startsWith("Not resumed: "), qPrintable(service(s)->statusText()));
    showBranch(s, "main");
    if (QTest::currentTestFailed()) return;
    QCOMPARE(service(s)->runId(), run);
    QVERIFY2(service(s)->rejectRow(waits()), qPrintable(service(s)->statusText()));  // the record is written again
    const auto after = ws::parseSessionRecord(told());
    QVERIFY(after.ok());
    QVERIFY(told() != first);
    QCOMPARE(after.value().providerMode, before.value().providerMode);
    QCOMPARE(after.value().maxSteps, before.value().maxSteps);
    QCOMPARE(after.value().providerCalls, before.value().providerCalls);
}

// The way out that the refusal names: the run whose plan waits is cancelled, also from the other branch. It sends nothing more, and Resume goes on.
void TestMg4765ResumeModel::cancelledPlanAllowsResume() {
    Song song;
    auto& s = song.s;
    ComposerSessionService::StartParams p;
    planWaits(song, p);
    if (QTest::currentTestFailed()) return;
    const int before = s.requests.count(), own = song.sentBy.back();
    showBranch(s, "Other");
    if (QTest::currentTestFailed()) return;
    pressResume(s);
    QVERIFY2(service(s)->statusText().startsWith("Not resumed: the plan of run "), qPrintable(service(s)->statusText()));
    service(s)->cancel();
    QCOMPARE(service(s)->coordinator()->status(), orch::SessionStatus::Cancelled);
    interruptAt(s, 1);
    Presser letGo(QStringLiteral("Cancel"));  // the run before has an answer in the box (MG-5293)
    pressResume(s);
    interrupted(s, before + 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(letGo.asked.isEmpty(), qPrintable(letGo.asked.join('\n')));
    QVERIFY(song.sentBy.back() != own);
}

// MG-4707: a Resume in a song that can't be saved asks and sends nothing. The person reads that the stored answers stay in the song and
// how to go on; after that the run goes on, and no answer is asked for twice.
void TestMg4765ResumeModel::resumeWaitsForASong_data() {
    QTest::addColumn<bool>("readOnly");
    QTest::newRow("open read-only, held by another program") << true;
    QTest::newRow("saving fails") << false;
}
void TestMg4765ResumeModel::resumeWaitsForASong() {
    QFETCH(bool, readOnly);
    Song song;
    auto& s = song.s;
    song.open(Way::Claude);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    const QString before = record(s);
    std::optional<StudioDocument> other;
    const auto reopen = [&] {
        song.window();
        if (!QTest::currentTestFailed()) song.oneTask();
    };
    if (readOnly) {
        s.w.reset();
        QVERIFY(other.emplace().attachWorkspace(s.d.filePath("song.mgworkspace")).ok());
        reopen();
        if (QTest::currentTestFailed()) return;
    } else {
        s.w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    }
    QCOMPARE(s.w->document()->workspaceReadOnly(), readOnly);
    choose(s, qt::ProviderChoice::Claude, kOther);  // the question about the model waits too
    {
        Presser answer(kGoOn);
        pressResume(s);
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(answer.asked.isEmpty(), qPrintable(answer.asked.join('\n')));
    }
    const QString said = service(s)->statusText();
    QVERIFY2(said.contains("The answers that this run already has stay in the song and are not asked for again."), qPrintable(said));
    QVERIFY2(said.contains(readOnly ? "resume there, or close it there and open the song here again; otherwise open the song from a folder you can write to" : "Edit > Retry save"), qPrintable(said));

    if (readOnly) {
        s.w.reset();
        other.reset();
        reopen();
        if (QTest::currentTestFailed()) return;
    } else {
        s.w->document()->saveTracker()->clearFailure();
    }
    choose(s, qt::ProviderChoice::Claude, QString::fromLatin1(kStudioModel));
    interruptAt(s, 1);
    pressResume(s);
    interrupted(s, 3);
    if (QTest::currentTestFailed()) return;
    song.nothingAskedTwice();
}

MG_QTEST_MAIN(test_mg4765_resume_model, TestMg4765ResumeModel)
#include "test_mg4765_resume_model.moc"
