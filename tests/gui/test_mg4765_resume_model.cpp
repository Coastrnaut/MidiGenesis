// MG-4765: a resumed AI run never goes on with another model without asking. The person's way through the studio window
// offscreen (tests/support/studio_accounts.h): an interrupted run, another model in the settings, "Resume interrupted run" and the
// real question. Invented keys and a MOCK adapter behind the window's real provider chain; nothing reaches a provider.
// Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QtTest>
#include <atomic>
#include <set>

#include "../support/studio_accounts.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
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
    QMessageBox* last = nullptr;
    QTimer timer;
    explicit Presser(const QString& press) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this, press] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last) return;
            last = box;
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

    void open(Way way) {
        Start how;
        how.way = way;
        s.open(how);
        if (QTest::currentTestFailed()) return;
        askForTools(s);
        ws::WorkspaceService* song = s.w->document()->workspaceService();
        auto head = song->snapshot("main");
        QVERIFY(head.ok());
        ws::IdGenerator& g = ws::processIdGenerator();
        const ws::UtcTime t = ws::utcNow();
        ws::WorkspaceSessionRecord sr{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                      ws::SessionStatus::Active, t, t};
        ws::TaskRecord tr;
        tr.id = g.next<ws::IdKind::Task>().value();
        tr.session = sr.id;
        tr.role = "composer";
        tr.baseRevision = head->revision.id;
        tr.providerProfile = "pp_00112233aabbccdd";
        tr.createdAt = tr.updatedAt = t;
        auto tx = song->store().write();
        QVERIFY(tx.ok());
        QVERIFY(tx.value()->insertSession(sr).ok() && tx.value()->insertTask(tr).ok() && tx.value()->commit().ok());
        task = tr.id;
        service(s)->setDurableLoopTaskResolver([id = tr.id](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return id; });
        service(s)->setDurableLoopSession(sr.id);
    }
    // A run with the AI that is chosen in the settings (the Session tab's way), interrupted during its second request.
    void run() {
        ComposerSessionService::StartParams p;
        p.useProvider = p.useTools = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        interruptAt(s, 2);
        QVERIFY2(service(s)->startFromPlanText(kPlan, p), qPrintable(service(s)->statusText()));
        interrupted(s, 2);
    }
    // Every request that was sent is one turn of a loop; a loop that began again would have a later generation.
    void nothingAskedTwice() {
        auto& store = s.w->document()->workspaceService()->store();
        std::set<std::string> loops;
        {
            auto rd = std::move(store.read()).take();
            for (const auto& e : rd->eventsFor(task->str()).value())
                if (e.kind == "toolloop.started") loops.insert(Json::parse(e.payload).value()["loop"].asString());
        }
        int answered = 0;
        for (const auto& l : loops) {
            QVERIFY2(l.find("-g") == std::string::npos, l.c_str());
            answered += ws::loopStatus(store, *task, l).value().turnsAnswered;
        }
        QCOMPARE(answered, s.requests.count());
    }
};

// Another choice in the Models panel: stored, and allowed for this session.
void choose(StudioWindow& s, qt::ProviderChoice provider, const QString& model) {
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
    if (provider != qt::ProviderChoice::Offline) s.w->consentStore().grant(qt::consentRequestFor(p), qt::ConsentScope::Session);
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
    void localModelHasItsName();
    void noAiIsNotResumed();
    void consentRefused();
    void olderRecordIsAsked();
    void modelWithoutANameIsAsked();
    void modelChangedWhileAsked();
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

    for (const QString& no : {QStringLiteral("Cancel"), QString(), QStringLiteral("(Escape)")}) {
        Presser answer(no);
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
        const QString asked = answer.asked.front();
        QVERIFY2(asked.startsWith("This run started with claude-test-model (Claude API). Now claude-other-model (Claude API) is chosen."), qPrintable(asked));
        QVERIFY2(asked.contains("the rest of the run is asked of claude-other-model (Claude API)") && asked.endsWith("Pressing Resume has sent nothing yet."), qPrintable(asked));
        QCOMPARE(answer.defaults.front(), QStringLiteral("Cancel"));
        notResumed(s, before, 2);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(toJson(s.w->document()->comp()).dump(), notes);
        QVERIFY2(service(s)->statusText().contains("Not resumed: this run started with claude-test-model (Claude API), and claude-other-model "
                                                   "(Claude API) is chosen now. To go on with claude-test-model (Claude API), choose it in the "
                                                   "Models panel and resume again. Resuming sent nothing."),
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
    QVERIFY2(answer.asked.front().startsWith("This run started with claude-test-model (Claude API). Now claude-test-model (local AI) is chosen."),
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
    QVERIFY2(answer.asked.front().startsWith("This run started with claude-test-model (local AI). Now another-local-model (local AI) is chosen."),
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
    QVERIFY2(said.contains("Not resumed: this run uses AI, claude-test-model (Claude API), and no AI can be used now.") &&
                 said.contains("The run can still be resumed."), qPrintable(said));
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
    QVERIFY2(answer.asked.front().startsWith("This run started with a model without a name (local AI). Now a model without a name (local AI) is chosen."),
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
                                               "(Claude API) while Resume was starting. Resuming sent nothing;"),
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
    QVERIFY2(service(s)->statusText().contains("no AI can be used now. Offline: network use was not allowed; nothing is sent."),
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
    QVERIFY(s.w->document()->saveDraftOn(s.w->document()->activeBranchId(), kRecord, QString::fromStdString(old.dump())).ok());
    (void)service(s)->restoreFromWorkspace();
    const QString before = record(s);
    {
        Presser answer(QStringLiteral("Cancel"));
        pressResume(s);
        QCOMPARE(answer.asked.size(), 1);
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

MG_QTEST_MAIN(test_mg4765_resume_model, TestMg4765ResumeModel)
#include "test_mg4765_resume_model.moc"
