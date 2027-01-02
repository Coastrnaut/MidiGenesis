// MG-592 AI song creation flow gate (offscreen Studio 2.0 window over a real song workspace folder). The provider is a
// scripted mock (ai::ScriptedModelProvider, isMock true) injected at the flow's provider seam: nothing is sent over any
// network and no result here describes a real model (the real run is MG-606/MG-607 within the owner cap).
// Journey: Compose with AI -> brief saved before anything is asked -> the request recorded, the checked plan stored and
// only then shown in the plan card and opened in the plan editor -> approval adopts the plan (session started, root
// tasks ready) and generates through the roles from it -> the staged changes are stored before they are listed and one
// approval changes main by one version -> reopening derives the step from the saved work without any provider call.
// Fallback: with no connection the reason is announced in the step tab and Continue offline appears; the offline
// planner runs only after that choice.
// MG-1982: a plan without notes is said in the status line of plan review, with what the person can do, also after the
// song is opened again; the step then offers a new plan.
// MG-4416: a stored plan that can't be read in this copy of the song is not offered for review: the page stands at the step Plan, says
// so and sends nothing.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <vector>
#include <QAccessible>
#include <QCheckBox>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QFutureWatcher>
#include <QTimer>
#include <QtTest>
#include <memory>
#include <mutex>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "mgl_editor.h"
#include "plan_card_panel.h"
#include "plan_editor_panel.h"
#include "composer_tabs.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    return o;
}

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

std::shared_ptr<ai::ScriptedModelProvider> mockProvider(const std::string& text) {
    ai::StructuredResponse r;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 800;
    r.usage.outputTokens = 100;
    r.usage.reported = true;
    return std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false),
                                                       std::vector<ai::StructuredResponse>{r});
}

QTabWidget* composerTabs(MainWindow& w) { return w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs"); }
QString currentTab(MainWindow& w) { return composerTabs(w)->currentWidget()->property("mgTab").toString(); }
QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = composerTabs(w);
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}

std::size_t events(ws::WorkspaceService& svc, const char* kind) {
    auto rd = std::move(svc.store().read()).take();
    std::size_t n = 0;
    for (const auto& e : rd->events(100000).value()) n += e.kind == kind ? 1 : 0;
    return n;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

// ---- MG-4043: a song with locks in the open song folder ----
Composition compiled(const std::string& mglText) { return *mgl::compile(*mgl::parseText(mglText).document).composition; }
// The person's own song: the example with a track name, a chord and loudness values that no plan here gives.
Composition ownSong() {
    Composition c = compiled(exampleMgl());
    c.tracks[0].name = "SOLO";
    for (auto& n : c.tracks[0].notes) n.velocity = 61;
    c.chords[1].symbol = "Bdim";
    c.chords[1].root = 11;
    c.chords[1].pitchClasses = {11, 2, 5};
    return c;
}
void setRegions(Composition& c, bool on) {
    RegionLock l;
    l.id = "rl1";
    l.start = c.timeMap.barToTick(2);
    l.end = c.timeMap.barToTick(4);
    l.tracks = {c.tracks[0].id};
    l.kinds = kRegionNotes;
    l.reason = "test";
    QVERIFY(setRegionLocks(c, on ? std::vector<RegionLock>{l} : std::vector<RegionLock>{}).ok());
}
struct LockCase {
    const char* what;
    const char* named;
    std::function<void(Composition&, bool)> set;
};
const std::vector<LockCase>& lockCases() {
    static const std::vector<LockCase> all{
        {"track", "SOLO", [](Composition& c, bool on) { c.tracks[0].locked = on; }},
        {"section", "'B'", [](Composition& c, bool on) { c.sections[1].locked = on; }},
        {"chord", "Bdim", [](Composition& c, bool on) { c.chords[1].locked = on; }},
        {"note", "SOLO", [](Composition& c, bool on) { c.tracks[0].notes[0].locked = on; }},
        {"region", "rl1", [](Composition& c, bool on) { setRegions(c, on); }}};
    return all;
}

// The scripted AI, and every text it was given.
class ListeningProvider : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::string all = req.system;
        for (const auto& t : req.turns) {
            all += "\n" + t.text;
            for (const auto& block : t.contentBlocks) all += "\n" + block.dump();
        }
        const std::scoped_lock lock(m_);
        heard_.push_back(std::move(all));
        return ai::ScriptedModelProvider::send(req);
    }
    std::vector<std::string> heard() {
        const std::scoped_lock lock(m_);
        return heard_;
    }

private:
    std::mutex m_;
    std::vector<std::string> heard_;
};

// A window over a song folder with the AI song page open. The AI is scripted; `connections` counts how often it was asked for.
struct Page {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<ai::ScriptedModelProvider> mock;
    AiSongFlow* flow = nullptr;
    AiSongFlowPanel* panel = nullptr;
    int connections = 0;
    bool connected = true;

    explicit Page(const Composition& song) {
        w = std::make_unique<MainWindow>(opts(dir, "locks.mgworkspace"));
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qFatal("the window did not open");
        if (const auto st = doc().loadSong(song, "load"); !st.ok()) qFatal("load: %s", st.error().message.c_str());
        mock = mockProvider(exampleMgl());
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([this] {
            ++connections;
            return connected ? AiSongFlow::Connection{mock, {}, {}} : AiSongFlow::Connection{nullptr, QStringLiteral("not connected"), {}};
        });
        w->composeWithAi();
        settle();
        panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        setBrief("A warm evening song.");
    }
    StudioDocument& doc() { return *w->document(); }
    ws::WorkspaceService& svc() { return *w->document()->workspaceService(); }
    void setBrief(const char* prompt) {
        composer::SongBrief b;
        b.prompt = prompt;
        b.tempo = 96;
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(b);
    }
    bool ask() {
        const bool sent = flow->askForPlan();
        flow->waitForIdle();
        settle();
        return sent;
    }
    // MG-4871: approved, and the start of its generation refused, so that nothing in the song tells of a run.
    bool approveWithoutARun() {
        if (!ask()) return false;
        doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        const bool started = flow->approvePlan();
        doc().saveTracker()->clearFailure();
        settle();
        return !started && flow->canStartGeneration();
    }
    void reopen() {
        w.reset();
        w = std::make_unique<MainWindow>(opts(dir, "locks.mgworkspace"));
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qFatal("the window did not open");
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([this] {
            ++connections;
            return connected ? AiSongFlow::Connection{mock, {}, {}} : AiSongFlow::Connection{nullptr, QStringLiteral("not connected"), {}};
        });
        w->composeWithAi();
        settle();
        panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    }
    bool lock(const LockCase& c, bool on) {
        return doc().apply("lock", [&](Composition& s) {
            c.set(s, on);
            return okStatus();
        });
    }
    std::string song() { return toJson(doc().comp()).dump(); }
};

// MG-4871: while this lives, the song folder refuses one kind of record, else that of an approval (another program's rule in the song file).
class NoApprovals {
public:
    explicit NoApprovals(const QString& song, const char* kind = orch::kLlmPlanAdoptedEvent) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4871_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        ok = db_.open() && QSqlQuery(db_).exec(QStringLiteral("CREATE TRIGGER mg4871 BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                                              "BEGIN SELECT RAISE(ABORT, 'full'); END").arg(QString::fromUtf8(kind)));
    }
    ~NoApprovals() {
        QSqlQuery(db_).exec(QStringLiteral("DROP TRIGGER IF EXISTS mg4871"));
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4871_other"));
    }
    bool ok = false;

private:
    QSqlDatabase db_;
};

// MG-4871 T016: gives the plan, answers the roles' first tool turn, then holds the next request until it is released and
// reports it as cancelled before it left (the studio was closed meanwhile). It counts as a model that costs money, because only then
// does every role have a task to record its turns on; nothing leaves this computer.
class PlanThenOneTurn final : public ai::ModelProvider {
public:
    std::string name() const override { return "scripted-flow-mock"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const int n = ++calls;
        ai::StructuredResponse r;
        r.providerName = name();
        r.ok = true;
        if (n == 1) {
            r.text = exampleMgl();
            r.stopReason = ai::StopReason::EndTurn;
            r.usage = {800, 100, 0, 0, true};
            return r;
        }
        if (!turnGiven.load() && !req.tools.empty()) {
            turnGiven = true;
            r.toolCalls = {ai::ToolCall{"t1", "song_summary", Json::parse("{}").value()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
            r.usage = {10, 5, 0, 0, true};
            return r;
        }
        blocked = true;
        while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        r.ok = false;
        r.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
        return r;
    }
    std::atomic<int> calls{0};
    std::atomic<bool> turnGiven{false}, blocked{false}, release{false};
};

// MG-3985: gives the plan, then keeps which role asked and what it was told. The roles get an empty answer that they can't use.
class PlanThenRoles final : public ai::ModelProvider {
public:
    std::string name() const override { return "scripted-flow-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const std::lock_guard<std::mutex> hold(mutex_);
        ai::StructuredResponse r;
        r.providerName = name();
        r.isMock = true;
        r.ok = true;
        r.text = planGiven_ ? std::string("{}") : exampleMgl();
        r.stopReason = ai::StopReason::EndTurn;
        r.usage = {10, 5, 0, 0, true};
        if (planGiven_) asked_[req.role] += req.turns.empty() ? std::string() : req.turns.front().text;
        planGiven_ = true;
        return r;
    }
    std::map<std::string, std::string> asked() {
        const std::lock_guard<std::mutex> hold(mutex_);
        return asked_;
    }

private:
    std::mutex mutex_;
    bool planGiven_ = false;
    std::map<std::string, std::string> asked_;  // role -> the text of its requests
};

}  // namespace

class TestAiSongFlow : public QObject {
    Q_OBJECT
private slots:
    void journey();
    void fallbackIsAnnouncedBeforeOffline();
    void grammarOptionConstrainsOrRefuses();
    void planWithoutNotesIsExplained();
    void damagedPlan_data();
    void damagedPlan();
    void layersAreChosenBeforeAsking();
    void lockedSongIsNotAsked();
    void lockThatThePlanKeepsIsAsked();
    void lockSetDuringTheRequest();
    void lockSetBeforeTheRepair();
    void cancelStopsTheRepair();
    void cancelNamesTheCharge();
    void lockWhileARequestWaits();
    void rolesAskOnlyTheNamedAi();
    void planRequestNamesItsAi();
    void startGenerationNamesItsAi();
    void olderApprovalNamesThePlansModel();
    void editedKeyAndNameAreUsedOrRefused();
    void refusedSectionNameStoresNothing();
    void retryRateLimitedPlanStep();
    void retryIsCheckedLikeTheFirstRequest();
    void retryWithoutGrammarOrConnection();
    void askForPlanWaitsWhileSavingFails();  // MG-4707 FR-002
    void startGenerationAfterReopen();       // MG-4871 T012 (user path)
    void approvalFailureStoresNothing();     // MG-4871 T008
    void readOnlySongStartsNothing();        // MG-4871 T012, FR-006
    void interruptedRunIsNotStartedAgain();  // MG-4871 T016
    void journalsRefuseWhileSavingFails();   // MG-4707 FR-003 (T008, T018, T019)
    void finishedOfflineRunIsNotOffered();   // MG-4871 FR-009 (outside reading S3)
    void runWithoutResumeNamesTheWay();      // MG-4871 (outside reading S4)
    void repairWaitsWhileSavingFails();      // MG-4707 FR-002 (outside reading S1, S2)
    void olderRunIsNotOfferedAgain();        // MG-4871 (second reading N1)
    void refusedStartOfAPaidRunIsOffered();  // MG-4871 (second reading N1)
    void unclearRunIsAskedOnce();            // MG-4871 (second reading N1)
    void olderPlanWithoutATraceIsAskedAbout();  // MG-4871 (ruling 502)
    void runThatCouldNotBeNotedIsTold();     // MG-4871 (second reading N2)
    void approvedRolesAreUsedAfterReopen();  // MG-3985 FR-013
    void onlyApprovedRolesAskTheAi();         // MG-3985 FR-013
    void approvalWithoutRolesIsAskedAbout();  // MG-3985 FR-014
    void rightsAreNotSent();  // MG-4351
};

// MG-4844: the page names the AI that the roles will ask. Another one, chosen since or while the recipient question is open, is not
// asked: nothing is approved, the page names it, and the next press goes on.
void TestAiSongFlow::rolesAskOnlyTheNamedAi() {
    Page p(ownSong());
    AiSongFlow::NamedAi now{"a", "Goes to: LM Studio on this computer, model-a", {}};
    p.flow->setNamedAiSource([&now] { return now; });
    QVERIFY(p.ask());
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    auto* line = p.panel->findChild<QLabel*>(QStringLiteral("aiSongRolesGoTo"));
    QVERIFY(line && line->isVisibleTo(p.panel));
    QCOMPARE(line->text(), QStringLiteral("Goes to: LM Studio on this computer, model-a. The roles send up to 32 requests."));
    const int asked = p.connections, sent = int(p.mock->calls());
    const std::string before = p.song();

    now = {"b", "Goes to: Claude API, model-b (paid)", {}};
    QVERIFY(!p.panel->triggerPrimary());
    qInfo("%s", qPrintable(p.flow->statusText()));
    QCOMPARE(p.connections, asked);
    QVERIFY2(p.flow->statusText().contains("Nothing was started or sent") && p.flow->statusText().contains("model-a") &&
                 p.flow->statusText().contains("model-b (paid)"), qPrintable(p.flow->statusText()));
    QVERIFY(line->text().contains("model-b (paid)"));
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);

    // The change comes while the connection asks its own question.
    p.flow->setProviderSource([&p, &now] {
        now = {"c", "Goes to: Claude API, model-c (paid)", {}};
        return AiSongFlow::Connection{p.mock, {}, {}};
    });
    QVERIFY(!p.panel->triggerPrimary());
    QVERIFY(line->text().contains("model-c (paid)"));
    QCOMPARE(int(p.mock->calls()), sent);
    QCOMPARE(p.song(), before);
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);

    QVERIFY2(p.panel->triggerPrimary(), qPrintable(p.flow->statusText()));  // unchanged since: the plan is approved
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Generate);
}

// MG-4844 amendment 002: the page names the AI beside "Ask AI for a plan". Another one, chosen since or while the connection asks its own
// question, gets nothing: no request is recorded or sent, the page names it, and the next press goes on. The same for a new plan.
void TestAiSongFlow::planRequestNamesItsAi() {
    Page p(ownSong());
    AiSongFlow::NamedAi now{{}, {}, "networking is off", {}};
    p.flow->setNamedAiSource([&now] { return now; });
    composerTabs(*p.w)->setCurrentWidget(p.panel);
    settle();
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Brief);
    auto* line = p.panel->findChild<QLabel*>(QStringLiteral("aiSongRolesGoTo"));
    QVERIFY(line && line->isVisibleTo(p.panel));
    QCOMPARE(line->text(), QStringLiteral("No AI can be used (networking is off)."));
    now = {"a", "Goes to: LM Studio on this computer, model-a", {}, {}};
    p.panel->showConnection();  // an AI was connected
    const QString first = "Goes to: LM Studio on this computer, model-a. One request for the plan; one repair request may follow.";
    QCOMPARE(line->text(), first);

    now = {"b", "Goes to: Claude API, model-b (paid)", {}, {}};
    p.panel->showConnection();
    QCOMPARE(line->text(), first);  // a name that the person has seen changes only at the press
    const auto requests = [&p] { return events(p.svc(), orch::kLlmPlanRequestEvent); };
    QVERIFY(!p.panel->triggerPrimary());
    const QString said = p.flow->statusText();
    QVERIFY2(said.startsWith("Nothing was asked or sent: ") && said.contains("model-a") && said.contains("model-b (paid)") &&
                 said.contains("Press Ask AI for a plan again"), qPrintable(said));
    QCOMPARE(p.connections, 0);  // no question about the recipient either
    QVERIFY(line->text().startsWith("Goes to: Claude API, model-b (paid)."));

    bool change = true;
    p.flow->setProviderSource([&] {  // while the connection asks its own question
        ++p.connections;
        if (std::exchange(change, false)) now = {"c", "Goes to: Claude API, model-c (paid)", {}, {}};
        return AiSongFlow::Connection{p.mock, {}, {}};
    });
    QVERIFY(!p.panel->triggerPrimary());
    QCOMPARE(p.connections, 1);
    QVERIFY(line->text().startsWith("Goes to: Claude API, model-c (paid)."));
    QVERIFY(!p.flow->isBusy());
    QCOMPARE(int(p.mock->calls()), 0);
    QCOMPARE(requests(), std::size_t(0));

    QVERIFY2(p.panel->triggerPrimary(), qPrintable(p.flow->statusText()));  // unchanged since
    p.flow->waitForIdle();
    settle();
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    const int sent = int(p.mock->calls());
    QVERIFY(sent >= 1 && requests() == std::size_t(1));

    now = {"d", "Goes to: Claude API, model-d (paid)", {}, {}};  // "Ask for a new plan"; the plan in review stays
    QVERIFY(!p.flow->askForPlan());
    QVERIFY2(p.flow->statusText().contains("Press Ask for a new plan again"), qPrintable(p.flow->statusText()));
    QVERIFY(p.flow->proposal() && p.flow->step() == composer::AiFlowStep::Review);
    QVERIFY(int(p.mock->calls()) == sent && requests() == std::size_t(1));
}

// MG-4844 amendment 001: the page names the AI beside Start generation, also after a restart, and says when the plan was approved with
// another one. An AI that was chosen since, or while the recipient question is open, is not asked.
void TestAiSongFlow::startGenerationNamesItsAi() {
    Page p(ownSong());
    const auto ai = [](const char* key, const QString& who) { return AiSongFlow::NamedAi{key, "Goes to: " + who, {}, who}; };
    AiSongFlow::NamedAi now = ai("a|model-a", "Claude API, model-a (paid)");
    const auto named = [&now] { return now; };
    p.flow->setNamedAiSource(named);
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    const auto line = [&p] {
        auto* l = p.panel->findChild<QLabel*>(QStringLiteral("aiSongRolesGoTo"));
        return l && l->isVisibleTo(p.panel) ? l->text() : QStringLiteral("(not shown)");
    };
    QCOMPARE(line(), QStringLiteral("Goes to: Claude API, model-a (paid). The roles send up to 32 requests."));  // approved with this one
    const auto reopened = [&] {
        p.reopen();
        p.flow->setNamedAiSource(named);
        (void)p.flow->begin();
        settle();
    };
    now = {{}, {}, "networking is off", {}};
    reopened();
    QCOMPARE(line(), QStringLiteral("No AI can be used (networking is off), so the roles run offline. The plan was approved with Claude API, model-a (paid)."));
    now = ai("a2|model-a", "Claude API, model-a (paid)");
    reopened();
    QVERIFY2(line().endsWith("The plan was approved with the same model at another address."), qPrintable(line()));

    now = ai("b|model-b", "Claude API, model-b (paid)");
    reopened();
    const int asked = p.connections, sent = int(p.mock->calls());
    const std::size_t approvals = events(p.svc(), orch::kLlmPlanAdoptedEvent);
    QCOMPARE(line(), QStringLiteral("Goes to: Claude API, model-b (paid). The roles send up to 32 requests. The plan was approved with Claude API, model-a (paid)."));

    now = ai("c|model-c", "Claude API, model-c (paid)");  // between the line and the press
    QVERIFY(!p.panel->triggerPrimary());
    const QString said = p.flow->statusText();
    QVERIFY2(said.startsWith("Nothing was started or sent: ") && said.contains("model-b") && said.contains("model-c") && said.contains("Press Start generation again"),
             qPrintable(said));
    QCOMPARE(p.connections, asked);  // no recipient question either
    QVERIFY(line().startsWith("Goes to: Claude API, model-c (paid)."));

    p.flow->setProviderSource([&] {  // while the connection asks its own question
        ++p.connections;
        now = ai("d|model-d", "Claude API, model-d (paid)");
        return AiSongFlow::Connection{p.mock, {}, {}};
    });
    QVERIFY(!p.panel->triggerPrimary());
    QCOMPARE(p.connections, asked + 1);
    QVERIFY(line().startsWith("Goes to: Claude API, model-d (paid)."));
    QCOMPARE(int(p.mock->calls()), sent);
    QCOMPARE(events(p.svc(), orch::kLlmPlanRunEvent), std::size_t(0));
    QVERIFY(p.flow->canStartGeneration());

    QVERIFY2(p.panel->triggerPrimary(), qPrintable(p.flow->statusText()));  // unchanged since
    QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), approvals);
    QCOMPARE(line(), QStringLiteral("(not shown)"));
}

// MG-4844 amendment 001: an approval without the AI's name (an earlier version), and one that was given when no AI could be used.
void TestAiSongFlow::olderApprovalNamesThePlansModel() {
    for (const bool none : {false, true}) {
        Page p(ownSong());
        AiSongFlow::NamedAi now{{}, {}, "networking is off", {}};
        p.flow->setNamedAiSource([&now] { return now; });
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        if (!none) {
            std::optional<ws::EventRecord> approval;
            {
                auto rd = std::move(p.svc().store().read()).take();
                for (const auto& e : rd->events(100000).value())
                    if (e.kind == orch::kLlmPlanAdoptedEvent) approval = e;
            }
            QVERIFY(approval);
            Json payload = Json::parse(approval->payload).value();
            Json without = Json::object();
            for (const auto& [key, value] : payload["run"].asObject())
                if (key != "asks") without[key] = value;
            payload["run"] = without;
            approval->id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
            approval->payload = payload.dump();
            auto tx = std::move(p.svc().store().write()).take();
            QVERIFY(tx->appendEvent(*approval).ok() && tx->commit().ok());
        }
        const std::string author = orch::SongSessionPlanner(p.svc()).attempt(p.flow->attempt().toStdString()).value()->provenance.model;
        p.reopen();
        now = {"b|model-b", "Goes to: Claude API, model-b (paid)", {}, "Claude API, model-b (paid)"};
        p.flow->setNamedAiSource([&now] { return now; });
        (void)p.flow->begin();
        settle();
        const QString more = none               ? QStringLiteral(" The plan was approved when no AI could be used.")
                             : author.empty() ? QString()
                                              : " The plan was made by " + QString::fromStdString(author) + "; its approval doesn't say which AI was named then.";
        QCOMPARE(p.flow->rolesGoTo(), "Goes to: Claude API, model-b (paid). The roles send up to 32 requests." + more);
    }
}

void TestAiSongFlow::journey() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const std::string mglText = exampleMgl();
    QVERIFY(!mglText.empty());
    composer::SongBrief brief;
    brief.prompt = "A warm evening song with a walking bass line and soft keys.";
    brief.tempo = 96;
    QString attempt;
    {
        auto w = std::make_unique<MainWindow>(opts(d, "flow.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        ws::WorkspaceService* svc = w->document()->workspaceService();
        QVERIFY(svc);
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        QVERIFY(flow);
        auto mock = mockProvider(mglText);
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });

        // Entry point: the AI composer opens; nothing is saved yet, so the Brief step selects the Brief tab.
        QVERIFY(w->composeWithAi());
        settle();
        QVERIFY(w->findChild<QDockWidget*>("dockComposer")->isVisible());
        QCOMPARE(flow->step(), composer::AiFlowStep::Brief);
        QCOMPARE(currentTab(*w), QStringLiteral("brief"));
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        QVERIFY(panel);
        QCOMPARE(composerTabs(*w)->indexOf(panel), 1);  // first composer tab after Session (MG-596 x MG-600: Workbench is in Review)
        QVERIFY2(!panel->primaryButton()->accessibleName().isEmpty(), qPrintable(panel->primaryButton()->text()));
        // Labels speak their text (MG-529 exposeLabelText moves a label's name into its description).
        QVERIFY(!panel->statusLabel()->text().isEmpty() && !panel->statusLabel()->accessibleDescription().isEmpty());
        QVERIFY(panel->stepsLabel()->text().contains(QStringLiteral("1. Brief - current step")));
        QVERIFY(!panel->offlineButton()->isVisibleTo(panel));

        auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
        QVERIFY(briefTab);
        briefTab->setBrief(brief);
        QVERIFY(!composer::loadBriefDraft(*svc, "main").value().has_value());

        // AI plan: the stored result exists when planReady is emitted (saved before display).
        std::size_t resultsAtDisplay = 0, requestsAtDisplay = 0;
        bool shown = false;
        connect(flow, &AiSongFlow::planReady, this, [&](const orch::PlanDraft&, const QString&, const QString& source) {
            resultsAtDisplay = events(*svc, orch::kLlmPlanResultEvent);
            requestsAtDisplay = events(*svc, orch::kLlmPlanRequestEvent);
            shown = source.contains(QStringLiteral("mock"));
        });
        const std::string mainBefore = svc->snapshot("main").value().token.str();
        QVERIFY(panel->triggerPrimary());
        // The mock has returned, but the GUI has not consumed its result.
        auto* worker = flow->findChild<QFutureWatcherBase*>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(worker);
        worker->waitForFinished();
        QVERIFY(!flow->askForPlan());
        QVERIFY(flow->isBusy());
        QCOMPARE(events(*svc, orch::kLlmPlanRequestEvent), std::size_t{1});
        flow->waitForIdle();
        settle();
        auto stored = composer::loadBriefDraft(*svc, "main");
        QVERIFY(stored.ok() && stored.value() && *stored.value() == brief);  // the brief was saved first
        QCOMPARE(mock->calls(), 1);
        QVERIFY(shown);
        QCOMPARE(requestsAtDisplay, std::size_t(1));
        QCOMPARE(resultsAtDisplay, std::size_t(1));
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QVERIFY(flow->proposal().has_value());
        attempt = flow->attempt();
        QCOMPARE(currentTab(*w), QStringLiteral("plan_card"));
        auto* card = qobject_cast<PlanCardPanel*>(tab(*w, "plan_card"));
        QVERIFY(card && card->card().has_value());
        QVERIFY2(card->sourceText().contains(QStringLiteral("mock")), qPrintable(card->sourceText()));
        QCOMPARE(int(card->card()->sections.size()), 2);
        auto* host = qobject_cast<WorkspacePanelHost*>(tab(*w, "plan_editor"));
        auto* editor = host ? qobject_cast<PlanEditorPanel*>(host->ensurePanel()) : nullptr;
        QVERIFY(editor);
        QVERIFY(editor->currentPlanId().isEmpty());  // reviewed in the editor, not saved yet
        QVERIFY(editor->draft() == flow->proposal()->draft);
        QCOMPARE(editor->draft().brief.tempoBpm, 96);
        QCOMPARE(svc->snapshot("main").value().token.str(), mainBefore);
        QVERIFY(panel->primaryButton()->text().contains(QStringLiteral("Approve")));

        // The person edits one section length in the plan editor and approves: plan saved, session started from it,
        // root tasks ready, generation through the roles from the approved plan.
        orch::PlanDraft reviewed = editor->draft();
        reviewed.sections[1].bars = 12;
        editor->setDraft(reviewed);
        QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
        QCOMPARE(flow->step(), composer::AiFlowStep::Generate);
        flow->waitForIdle();
        settle();
        QCOMPARE(flow->step(), composer::AiFlowStep::Approve);
        QCOMPARE(currentTab(*w), QStringLiteral("session"));
        orch::SongSessionPlanner planner(*svc);
        auto view = planner.attempt(attempt.toStdString()).take();
        QVERIFY(view && view->adoptedPlan && view->session);
        auto pv = planner.provenanceOf(*view->adoptedPlan).take();
        QVERIFY(pv && pv->source == orch::kPlanSourceModel && pv->mock && pv->edited && pv->provider == "scripted-flow-mock");
        {
            orch::SessionService sessions(svc->store());
            orch::GuidedMode guided(*svc, sessions);
            QVERIFY(guided.status(*view->session).value().planApproved);
            auto sv = sessions.load(*view->session).take();
            int ready = 0;
            for (const auto& t : sv.tasks) ready += t.state == orch::TaskState::Ready ? 1 : 0;
            QVERIFY(ready > 0);
            int bars = 0;
            for (const auto& r : orch::previewPlan(reviewed).ranges) bars = std::max(bars, r.toBar);
            QCOMPARE(bars, 20);  // 8 + 12: the session holds the reviewed plan
        }
        ComposerSessionService* composer = w->composerSession()->service();
        QVERIFY(composer->providerModeText().contains(QStringLiteral("mock")));
        int approvable = -1, open = 0;
        const auto rows = composer->proposalRows();
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[std::size_t(i)].approvable) {
                ++open;
                if (approvable < 0) approvable = i;
            }
        QVERIFY2(open > 0, qPrintable(composer->statusText()));
        QCOMPARE(svc->snapshot("main").value().token.str(), mainBefore);  // nothing applied without the person
        QVERIFY(flow->statusText().contains(QStringLiteral("Step 5 of 5")));
        {  // MG-3013 (AC-1, backlog.cap_3013.ac01_flow_roles_line): the roles line is its own sentence, once, after step 5
            const QString st = flow->statusText();
            const int all = int(st.count(QStringLiteral("All roles finished."))), notDone = int(st.count(QStringLiteral("Not finished: ")));
            QVERIFY2(all + notDone == 1, qPrintable(st));
            const int at = all ? st.indexOf(QStringLiteral("All roles finished.")) : st.indexOf(QStringLiteral("Not finished: "));
            QVERIFY2(at > st.indexOf(QStringLiteral("Step 5 of 5")) && st.mid(at - 2, 2) == QStringLiteral(". "), qPrintable(st));
        }
        // MG-614: the generation ran the specialists too (within the 32-call budget) and the status names the staged counts.
        {
            const orch::Coordinator* coord = composer->coordinator();
            QVERIFY(coord);
            const auto& order = coord->roleOrder();
            for (const auto& r : orch::specialistRoles())
                QVERIFY2(std::find(order.begin(), order.end(), r) != order.end(), r.c_str());
            QVERIFY(coord->usage().providerCalls <= 32);
            QVERIFY2(flow->statusText().contains(QStringLiteral("Staged per role: ")) && flow->statusText().contains(QStringLiteral("melody_specialist")),
                     qPrintable(flow->statusText()));
            // MG-3517: the four specialists that the flow does not use are named.
            for (const char* name : {"harmony specialist (", "percussion specialist (", "counterpoint specialist (", "expression specialist ("})
                QVERIFY2(flow->statusText().contains(QLatin1String(name)), qPrintable(flow->statusText()));
        }
        // One approval changes main by one version, by the person.
        QVERIFY2(composer->approveRow(approvable), qPrintable(composer->statusText()));
        const auto head = svc->snapshot("main").value();
        QVERIFY(head.token.str() != mainBefore);
        QCOMPARE(QString::fromStdString(head.revision.author), QStringLiteral("user"));
    }

    // Reopen: the step comes from the saved work; the new mock is never called.
    {
        auto w = std::make_unique<MainWindow>(opts(d, "flow.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        auto mock = mockProvider(exampleMgl());
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        QVERIFY(flow->step() == composer::AiFlowStep::Approve || flow->step() == composer::AiFlowStep::Generate);
        QCOMPARE(mock->calls(), 0);
        orch::SongSessionPlanner planner(*w->document()->workspaceService());
        QVERIFY(planner.attempt(attempt.toStdString()).take()->adoptedPlan.has_value());
    }
    qInfo("ai song flow: brief saved, request recorded, plan stored before display, adopted (edited), generated through the roles, "
          "one approval; reopen sent nothing. Provider: scripted mock (not a real model); network requests: 0");
}

// MG-3986: a key that can't be read is refused by name and nothing is stored; "F#m" and a new section name are used in full. An
// approved plan whose text can't be made any more says why when the song is opened again.
void TestAiSongFlow::editedKeyAndNameAreUsedOrRefused() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    {
        MainWindow w(opts(d, "edits.mgworkspace"));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        AiSongFlow* flow = w.studioShell()->aiSongFlow();
        auto mock = mockProvider(exampleMgl());
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w.composeWithAi());
        settle();
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(w, "ai_song"));
        auto* briefTab = qobject_cast<BriefPanel*>(tab(w, "brief"));
        QVERIFY(panel && briefTab);
        composer::SongBrief brief;
        brief.prompt = "A calm piece for piano and bass.";
        briefTab->setBrief(brief);
        QVERIFY(panel->triggerPrimary());
        flow->waitForIdle();
        settle();
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        auto* host = qobject_cast<WorkspacePanelHost*>(tab(w, "plan_editor"));
        auto* editor = host ? qobject_cast<PlanEditorPanel*>(host->ensurePanel()) : nullptr;
        QVERIFY(editor);
        auto* key = editor->findChild<QLineEdit*>("planEditorKey");
        auto* rows = editor->findChild<QTableWidget*>("planEditorSections");
        QVERIFY(key && rows);
        ws::WorkspaceService* svc = w.document()->workspaceService();

        const std::string attempt = flow->attempt().toStdString();
        key->setText("H sharp-ish");
        const std::size_t before = svc->store().read().value()->events(100000).value().size();
        QVERIFY(!flow->approvePlan());
        QVERIFY2(flow->statusText().contains(QStringLiteral("Not approved: the key field: \"H sharp-ish\" can't be read as a key; write it like F#m")),
                 qPrintable(flow->statusText()));
        QCOMPARE(svc->store().read().value()->events(100000).value().size(), before);
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);

        key->setText("F#m");
        rows->item(0, 0)->setText("Story");
        QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
        flow->waitForIdle();
        settle();
        orch::SongSessionPlanner planner(*svc);
        const auto view = planner.attempt(attempt).take();
        QVERIFY(view && view->adoptedPlan);
        orch::PlanEditor plans(*svc);
        const auto approved = plans.load(*view->adoptedPlan).take();
        const auto text = composer::generationPlanText(view->mgl, approved.draft);
        QVERIFY(text.ok());
        QVERIFY2(text.value().find("KEY F#_MINOR") != std::string::npos, text.value().c_str());
        QVERIFY2(text.value().find("SECTION Story 8 BARS { TYPE VERSE; ENERGY 0.4 }") != std::string::npos, text.value().c_str());

        orch::PlanDraft unreadable = approved.draft;  // as an older version could store it
        unreadable.brief.key = "H sharp-ish";
        const auto refused = plans.save(*view->adoptedPlan, unreadable, approved.record.headHash, orch::TaskActor::user());
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QString("orch.plan.started"));  // so it is written into the store itself
        const std::string subject = svc->info().id.str(), bytes = orch::planDraftToJson(unreadable).dump();
        auto tx = svc->store().write().take();
        QVERIFY(tx->writeBlobs().put(ws::BlobKind::Brief, bytes).ok());
        Json revision = Json::object();
        revision["schema"] = Json(orch::kPlanEventSchema);
        revision["plan"] = Json(*view->adoptedPlan);
        revision["hash"] = Json(orch::planDraftHash(unreadable));
        revision["parent"] = Json(approved.record.headHash);
        revision["name"] = Json(unreadable.name);
        revision["actor"] = Json("user");
        ws::IdGenerator ids;
        QVERIFY(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), orch::kPlanRevisionEvent, subject, revision.dump(), ws::utcNow()}).ok());
        QVERIFY(tx->commit().ok());
    }
    MainWindow w(opts(d, "edits.mgworkspace"));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.composeWithAi());
    settle();
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    QVERIFY2(flow->planSectionsNote().contains(QStringLiteral("The approved plan can't be shown: the key field: \"H sharp-ish\"")), qPrintable(flow->planSectionsNote()));
    QCOMPARE(int(flow->planSections().size()), 2);  // the sections are still listed
}

// MG-3538: the number is chosen in the AI start step or in the Brief tab, with its limits shown while nothing is sent.
void TestAiSongFlow::layersAreChosenBeforeAsking() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(opts(d, "layers.mgworkspace"));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    QVERIFY(flow);
    auto mock = mockProvider(exampleMgl());
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w.composeWithAi());
    settle();
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(w, "ai_song"));
    auto* briefTab = qobject_cast<BriefPanel*>(tab(w, "brief"));
    QVERIFY(panel && briefTab);
    auto* layers = panel->findChild<QSpinBox*>("aiSongLayers");
    auto* info = panel->findChild<QLabel*>("aiSongLayersInfo");
    QVERIFY(layers && info);
    QVERIFY(!briefTab->brief().layers && info->text().isEmpty());
    composer::SongBrief brief;
    brief.prompt = "A wide night piece.";
    briefTab->setBrief(brief);
    layers->setValue(24);
    QVERIFY(briefTab->brief().layers == 24);
    QVERIFY2(info->text().contains(QStringLiteral("24 layers")), qPrintable(info->text()));
    QCOMPARE(mock->calls(), 0);
    QVERIFY(panel->triggerPrimary());
    flow->waitForIdle();
    settle();
    QVERIFY(flow->proposal().has_value());
    QCOMPARE(flow->proposal()->draft.brief.layers, 24);
    QVERIFY(!layers->isVisibleTo(panel));  // the plan is there, so the number is decided
}

void TestAiSongFlow::fallbackIsAnnouncedBeforeOffline() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    auto w = std::make_unique<MainWindow>(opts(d, "fallback.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    flow->setProviderSource([] { return AiSongFlow::Connection{nullptr, QStringLiteral("Claude is not connected"), {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
    composer::SongBrief brief;
    brief.prompt = "A short calm piano piece.";
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(!flow->continueOffline());  // nothing announced yet
    QCOMPARE(events(*svc, orch::kLlmPlanResultEvent), std::size_t(0));
    QVERIFY(!panel->triggerPrimary());  // no connection: announced, nothing planned
    settle();
    QVERIFY(flow->fallbackAnnounced());
    QCOMPARE(currentTab(*w), QStringLiteral("ai_song"));
    QVERIFY(panel->isVisible());
    QVERIFY2(panel->statusLabel()->text().contains(QStringLiteral("Claude is not connected")), qPrintable(panel->statusLabel()->text()));
    QVERIFY(panel->offlineButton()->isVisible());
    QCOMPARE(events(*svc, orch::kLlmPlanRequestEvent), std::size_t(0));
    QCOMPARE(events(*svc, orch::kLlmPlanResultEvent), std::size_t(0));
    QVERIFY(composer::loadBriefDraft(*svc, "main").value().has_value());  // the brief itself was saved
    panel->offlineButton()->click();
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QVERIFY(flow->proposal() && flow->proposal()->provenance.source == orch::kPlanSourceOffline);
    QCOMPARE(QString::fromStdString(flow->proposal()->provenance.fallbackReason), QStringLiteral("Claude is not connected"));
    auto* card = qobject_cast<PlanCardPanel*>(tab(*w, "plan_card"));
    QVERIFY(card->sourceText().contains(QStringLiteral("offline")));
    QCOMPARE(events(*svc, orch::kLlmPlanRequestEvent), std::size_t(0));  // the offline plan sends nothing
}

// MG-1254: with the option on, a server that takes a grammar gets it and the request record names it; any other provider
// is refused with the reason, nothing is recorded or sent, and no other provider is tried.
void TestAiSongFlow::grammarOptionConstrainsOrRefuses() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    auto w = std::make_unique<MainWindow>(opts(d, "grammar.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    const auto connection = [](std::shared_ptr<ai::ModelProvider> p) {
        AiSongFlow::Connection c{std::move(p), {}, {}};
        c.constrainToGrammar = true;
        return c;
    };
    auto plain = mockProvider(exampleMgl());
    flow->setProviderSource([plain, connection] { return connection(plain); });
    QVERIFY(w->composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A short calm piano piece.";
    qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(!panel->triggerPrimary());
    settle();
    QVERIFY2(flow->fallbackReason().contains("Nothing was sent"), qPrintable(flow->fallbackReason()));
    QCOMPARE(plain->calls(), 0);
    QCOMPARE(events(*svc, orch::kLlmPlanRequestEvent), std::size_t(0));

    auto caps = ai::localCompatibleCapabilities(false);
    caps.grammarConstrained = true;
    caps.grammarFormat = ai::kGrammarFormatGbnf;
    ai::StructuredResponse reply;
    reply.ok = true;
    reply.text = exampleMgl();
    reply.stopReason = ai::StopReason::EndTurn;
    auto server = std::make_shared<ai::ScriptedModelProvider>("scripted-grammar-mock", caps, std::vector<ai::StructuredResponse>{reply});
    flow->setProviderSource([server, connection] { return connection(server); });
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    settle();
    QCOMPARE(server->calls(), 1);
    QVERIFY(server->lastRequest().grammar.has_value());
    QCOMPARE(server->lastRequest().grammar->format, std::string("gbnf"));
    auto rd = std::move(svc->store().read()).take();
    bool recorded = false;
    for (const auto& e : rd->events(100000).value())
        if (e.kind == orch::kLlmPlanRequestEvent) {
            const Json p = Json::parse(e.payload).value();
            recorded = p["grammarDecoding"]["constrained"].asString() == "on" &&
                       p["grammarDecoding"]["grammar_sha256"].asString() == server->lastRequest().grammar->sha256;
        }
    QVERIFY(recorded);
}

void TestAiSongFlow::planWithoutNotesIsExplained() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const std::string noTrack = "MGL 1\nCOMPOSITION \"Made up\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { Am | F | C | G }\n";
    const QString advice = QStringLiteral("the song has no notes: there is no track. Ask for a new plan, or approve this one and add a track with notes yourself.");
    // The text is in the status line, and a screen reader gets the same text.
    auto explained = [&advice](AiSongFlowPanel* panel) {
        QAccessibleInterface* spoken = QAccessible::queryAccessibleInterface(panel->statusLabel());
        return panel->statusLabel()->text().contains(advice) && spoken && spoken->text(QAccessible::Name).contains(advice);
    };
    {
        auto w = std::make_unique<MainWindow>(opts(d, "no-notes.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        auto mock = mockProvider(noTrack);
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        QVERIFY(panel);
        QVERIFY(!panel->newPlanButton()->isVisibleTo(panel));
        composer::SongBrief brief;
        brief.prompt = "A calm song.";
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
        QVERIFY(panel->triggerPrimary());
        flow->waitForIdle();
        settle();
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(mock->calls(), 1);  // the flag asks for nothing by itself
        QVERIFY2(explained(panel), qPrintable(panel->statusLabel()->text()));
        QVERIFY(panel->newPlanButton()->isVisibleTo(panel) && panel->newPlanButton()->isEnabled());
        QVERIFY(!panel->newPlanButton()->accessibleName().isEmpty());
        QVERIFY(panel->primaryButton()->isEnabled());  // the plan can still be approved
    }
    // Opened again: the stored plan is explained in the same way and nothing is sent until the person asks.
    auto w = std::make_unique<MainWindow>(opts(d, "no-notes.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    auto mock = mockProvider(exampleMgl());
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QCOMPARE(mock->calls(), 0);
    QVERIFY2(explained(panel), qPrintable(panel->statusLabel()->text()));
    panel->newPlanButton()->click();
    flow->waitForIdle();
    settle();
    QCOMPARE(mock->calls(), 1);
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QVERIFY2(!panel->statusLabel()->text().contains(advice), qPrintable(panel->statusLabel()->text()));
    QVERIFY(!panel->newPlanButton()->isVisibleTo(panel));
}

void TestAiSongFlow::damagedPlan_data() {
    QTest::addColumn<bool>("parts");
    QTest::newRow("its text was changed") << false;
    QTest::newRow("its parts were changed") << true;
}

// [planted: today's step Review -> the window reads a plan that isn't there]
void TestAiSongFlow::damagedPlan() {
    QFETCH(bool, parts);
    QTemporaryDir d;
    QString folder;
    std::string hash;
    {
        auto w = std::make_unique<MainWindow>(opts(d, "damaged.mgworkspace"));
        w->show();
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        auto mock = mockProvider(exampleMgl());
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        composer::SongBrief brief;
        brief.prompt = "A calm song.";
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
        QVERIFY(flow->askForPlan());
        flow->waitForIdle();
        settle();
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        auto plans = orch::SongSessionPlanner(*w->document()->workspaceService()).history();
        QVERIFY(plans.ok() && plans.value().size() == 1);
        const auto& made = plans.value().front().provenance;
        hash = parts ? made.draftHash : made.mglHash;
        folder = w->document()->workspaceFolder();
        QVERIFY(w->close());
    }
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4416_damage"));
        c.setDatabaseName(folder + "/workspace.sqlite");
        QVERIFY(c.open());
        QSqlQuery q(c);
        // The table checks that the size names the bytes, so a damage keeps both in step.
        q.prepare(QStringLiteral("UPDATE blobs SET data = ?, size = ? WHERE hash = ?"));
        q.addBindValue(QByteArray("MGL 1\n"));
        q.addBindValue(6);
        q.addBindValue(QString::fromStdString(hash));
        QVERIFY2(q.exec() && q.numRowsAffected() == 1, qPrintable(q.lastError().text()));
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4416_damage"));

    auto w = std::make_unique<MainWindow>(opts(d, "damaged.mgworkspace"));
    w->show();
    QVERIFY(w->document()->workspaceService());
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    auto mock = mockProvider(exampleMgl());
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);
    QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
    QVERIFY2(panel->statusLabel()->text().contains("The stored plan can't be read in this copy of the song; nothing was sent. Ask for a plan when you are ready."),
             qPrintable(panel->statusLabel()->text()));
    QCOMPARE(mock->calls(), 0);
    // The page still answers. MG-5015: the song check finds the damaged stored copy, so this window holds the song read-only;
    // asking again names that and sends nothing (the command line's repair of the same bytes, ruling 611, is core.mg4416.damaged_plan).
    composer::SongBrief brief;
    brief.prompt = "A calm song, once more.";
    qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
    QVERIFY(w->document()->workspaceReadOnly());
    QVERIFY(!panel->triggerPrimary());
    QVERIFY2(panel->statusLabel()->text().contains("this song is open read-only in this window"), qPrintable(panel->statusLabel()->text()));
    QCOMPARE(mock->calls(), 0);
}

// MG-4043: a lock that no plan from the brief can keep is told before anything is asked or paid.
void TestAiSongFlow::lockedSongIsNotAsked() {
    for (const LockCase& c : lockCases()) {
        Page p(ownSong());
        QVERIFY2(p.ask(), c.what);  // a plan that is in review already
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        const QString attempt = p.flow->attempt();
        const int calls = p.mock->calls(), connections = p.connections;
        const auto requests = events(p.svc(), orch::kLlmPlanRequestEvent);
        QVERIFY(calls == 1 && connections > 0 && requests == 1);

        QVERIFY2(p.lock(c, true), c.what);
        const std::string song = p.song();
        p.setBrief("Another evening song.");
        QVERIFY2(!p.ask(), c.what);
        const QString text = p.flow->statusText();
        QVERIFY2(text.startsWith("Not asked:") && text.contains(c.named) && text.contains("Nothing was sent. Unlock it"),
                 qPrintable(QString(c.what) + ": " + text));
        QCOMPARE(p.panel->statusLabel()->text(), text);
        QCOMPARE(p.mock->calls(), calls);
        QCOMPARE(p.connections, connections);  // not even the consent question; the budget is reserved behind the connection
        QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), requests);
        QCOMPARE(p.song(), song);
        QVERIFY(!p.flow->fallbackAnnounced() && !p.panel->offlineButton()->isVisibleTo(p.panel));
        QCOMPARE(composer::loadBriefDraft(p.svc(), "main").value()->prompt, std::string("Another evening song."));
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(p.flow->attempt(), attempt);
        QVERIFY(p.flow->proposal().has_value());

        QVERIFY2(p.lock(c, false), c.what);
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), requests + 1);
        QCOMPARE(p.mock->calls(), calls + 1);
    }
    // Without a connection the lock is named first: asking again after connecting would be refused.
    Page p(ownSong());
    p.connected = false;
    QVERIFY(p.lock(lockCases()[0], true));
    QVERIFY(!p.ask());
    QVERIFY2(p.flow->statusText().contains("SOLO"), qPrintable(p.flow->statusText()));
    QVERIFY(!p.flow->fallbackAnnounced());
    QCOMPARE(p.connections, 0);
    // Region locks that nobody can read protect the whole song.
    Composition unreadable = ownSong();
    unreadable.metadata[kRegionLocksKey] = "{";
    StudioDocument classic;
    QVERIFY(classic.loadSong(unreadable, "load").ok());
    ComposerSessionService session(&classic);
    QVERIFY(session.lockInTheWayOf(QString()).contains("cannot be read"));
    QVERIFY(session.lockInTheWayOf(QString::fromStdString(exampleMgl())).contains("cannot be read"));
}

// MG-4043: a lock that such a plan keeps does not stop the request, and the request is the same as without locks.
void TestAiSongFlow::lockThatThePlanKeepsIsAsked() {
    composer::SongBrief b;
    b.prompt = "A warm evening song.";
    b.tempo = 96;
    const std::string standIn = composer::standInPlanText(composer::planDraftFromBrief(b));
    QVERIFY(!standIn.empty());
    std::vector<std::string> digests;
    for (const bool locked : {false, true}) {
        Page p(compiled(standIn));
        if (locked) QVERIFY(p.lock(lockCases()[0], true));
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QCOMPARE(p.mock->calls(), 1);
        digests.push_back(orch::llmPlanRequestDigest(p.mock->lastRequest()));
    }
    QCOMPARE(digests[0], digests[1]);
}

// MG-4043: a lock set while the plan is under way refuses the approval before anything is stored, and the plan stays.
void TestAiSongFlow::lockSetDuringTheRequest() {
    for (const bool offline : {false, true})
        for (const LockCase& c : lockCases()) {
            Page p(ownSong());
            p.connected = !offline;
            const bool sent = p.flow->askForPlan();
            QCOMPARE(sent, !offline);
            QVERIFY2(p.lock(c, true), c.what);  // the answer has not been taken yet
            p.flow->waitForIdle();
            settle();
            if (offline) QVERIFY2(p.flow->continueOffline(), qPrintable(p.flow->statusText()));
            QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
            const QString attempt = p.flow->attempt();
            const auto roles = p.flow->chosenRoles();
            QVERIFY(roles.size() > 1);
            p.flow->setRoleChosen(roles.back(), false);
            const auto chosen = p.flow->chosenRoles();
            const std::string song = p.song();
            const int calls = p.mock->calls(), connections = p.connections;
            const auto stored = std::move(p.svc().store().read()).take()->events(100000).value().size();

            QVERIFY2(!p.flow->approvePlan(), c.what);
            const QString text = p.flow->statusText();
            QVERIFY2(text.startsWith("Not approved: the plan cannot keep") && text.contains(c.named), qPrintable(QString(c.what) + ": " + text));
            QCOMPARE(std::move(p.svc().store().read()).take()->events(100000).value().size(), stored);  // no adoption, no session
            QVERIFY(!orch::SongSessionPlanner(p.svc()).attempt(attempt.toStdString()).value()->adoptedPlan);
            QCOMPARE(p.mock->calls(), calls);
            QCOMPARE(p.connections, connections);
            QCOMPARE(p.song(), song);
            QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
            QCOMPARE(p.flow->attempt(), attempt);
            QCOMPARE(p.flow->chosenRoles(), chosen);

            QVERIFY2(p.lock(c, false), c.what);
            QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
            p.flow->waitForIdle();
            settle();
            QVERIFY(orch::SongSessionPlanner(p.svc()).attempt(attempt.toStdString()).value()->adoptedPlan);
            QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), std::size_t(offline ? 0 : 1));
        }
}

// MG-4740: the first answer is not valid. A lock that the person sets while it is under way stops the second paid request, and the first
// answer is kept. Without a lock the repair is asked for as before.
void TestAiSongFlow::lockSetBeforeTheRepair() {
    std::vector<LockCase> cases = lockCases();
    cases.push_back({"none", "", nullptr});
    for (const LockCase& c : cases) {
        Page p(ownSong());
        const std::string bad = "MGL 1\nthis is not a plan\n";
        std::vector<ai::StructuredResponse> script(2);
        script[0].text = bad;
        script[1].text = exampleMgl();
        for (auto& r : script) {
            r.stopReason = ai::StopReason::EndTurn;
            r.usage.inputTokens = 800;
            r.usage.outputTokens = 100;
            r.usage.reported = true;
        }
        p.mock = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false), script);
        QVERIFY(p.flow->askForPlan());
        if (c.set) QVERIFY2(p.lock(c, true), c.what);  // the answer has not been taken yet
        p.flow->waitForIdle();
        settle();
        QCOMPARE(p.mock->calls(), c.set ? 1 : 2);
        QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), std::size_t(c.set ? 1 : 2));
        if (!c.set) {
            QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
            continue;
        }
        const QString text = p.flow->statusText();
        qInfo("%s", qPrintable(text));
        QVERIFY2(text.startsWith("The model's plan was not valid, and it was not asked again") && text.contains(c.named) &&
                     text.contains("Unlock it and ask again") && text.contains("Show refused plan") && !text.contains("repair turn"),
                 qPrintable(QString(c.what) + ": " + text));
        const auto kept = p.flow->refusedAttempt();
        QVERIFY(p.flow->hasRefusedPlan() && kept);
        QCOMPARE(kept->refusedMgl, bad);
        QVERIFY(!p.flow->continueOffline());  // the built-in plan is no way round the lock
    }
}

// MG-4441 (built by MG-4749): the person presses Cancel when the first answer has ended and is not looked at yet. That answer is not
// valid; no repair is asked for.
void TestAiSongFlow::cancelStopsTheRepair() {
    Page p(ownSong());
    std::vector<ai::StructuredResponse> script(2);
    script[0].text = "MGL 1\nthis is not a plan\n";
    script[1].text = exampleMgl();
    for (auto& r : script) {
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.inputTokens = 800;
        r.usage.outputTokens = 100;
        r.usage.reported = true;
    }
    p.mock = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false), script);
    QVERIFY(p.flow->askForPlan());
    QThread::msleep(500);  // the answer ends; no event runs, so the window has not taken it
    p.flow->cancel();
    p.flow->waitForIdle();
    settle();
    QCOMPARE(p.mock->calls(), 1);
    const QString text = p.flow->statusText();
    QVERIFY2(text.contains("you cancelled") && text.contains("it was not asked for again"), qPrintable(text));
    QVERIFY2(text.startsWith("Cancelled. A request had already been sent, so it may still be charged. "), qPrintable(text));  // MG-4784: the first one
}

// MG-4784: the person cancels a plan request while it waits for its turn, or when it has left. Only then a possible charge is named,
// before today's words. Planted fault: the words of before.
void TestAiSongFlow::cancelNamesTheCharge() {
    class Held : public ai::ScriptedModelProvider {
    public:
        explicit Held(bool left) : ScriptedModelProvider("scripted-flow-mock", ai::localCompatibleCapabilities(false), {}), left_(left) {}
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            held = true;
            for (int i = 0; i < 2000 && !gone; ++i) QThread::msleep(5);
            return ai::failedResponse(*this, left_ ? ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled")
                                                   : ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled", "cancelled before request; nothing was sent"));
        }
        void cancel() override { gone = true; }
        std::atomic<bool> held{false}, gone{false};

    private:
        bool left_;
    };
    const QString sentence = QStringLiteral("Cancelled. A request had already been sent, so it may still be charged. ");
    const QString today = QStringLiteral("AI planning is not available: the plan request failed (");
    for (const bool left : {false, true}) {
        Page p(ownSong());
        auto held = std::make_shared<Held>(left);
        p.mock = held;
        const auto end = qScopeGuard([&] { held->gone = true; });
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(held->held.load(), 20000);
        p.flow->cancel();
        p.flow->waitForIdle();
        settle();
        const QString text = p.flow->statusText();
        QVERIFY2(text.startsWith(left ? sentence + today : today), qPrintable(text));
        QCOMPARE(text.contains("charged"), left);
        // The next question starts afresh: a failure that never left says nothing about a charge.
        auto waits = std::make_shared<Held>(false);
        p.mock = waits;
        const auto endToo = qScopeGuard([&] { waits->gone = true; });
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(waits->held.load(), 20000);
        p.flow->cancel();
        p.flow->waitForIdle();
        settle();
        QVERIFY2(p.flow->statusText().startsWith(today), qPrintable(p.flow->statusText()));
    }
}

// MG-4740: a request that waits for its turn or for a rate limit. The connection asks the last question when the wait is over; this
// stand-in does the same. Refused then: nothing more is sent, and the window says why.
void TestAiSongFlow::lockWhileARequestWaits() {
    class Waits : public ai::ScriptedModelProvider {
    public:
        Waits(int at, std::vector<ai::StructuredResponse> script)
            : ScriptedModelProvider("scripted-flow-mock", ai::localCompatibleCapabilities(false), std::move(script)), at_(at) {}
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            if (++number_ == at_) {
                waiting = true;
                for (int i = 0; i < 2000 && !go; ++i) QThread::msleep(5);
            }
            if (auto f = ai::refusedAtLast(r)) return ai::failedResponse(*this, std::move(*f));
            return ScriptedModelProvider::send(r);
        }
        std::atomic<bool> waiting{false}, go{false};

    private:
        int at_, number_ = 0;
    };
    const std::string bad = "MGL 1\nthis is not a plan\n";
    for (const int at : {1, 2}) {  // the first request, the repair
        Page p(ownSong());
        std::vector<ai::StructuredResponse> script(2);
        script[0].text = bad;
        script[1].text = exampleMgl();
        for (auto& r : script) {
            r.stopReason = ai::StopReason::EndTurn;
            r.usage.inputTokens = 800;
            r.usage.outputTokens = 100;
            r.usage.reported = true;
        }
        auto waits = std::make_shared<Waits>(at, script);
        p.mock = waits;
        const auto end = qScopeGuard([&] { waits->go = true; });
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(waits->waiting.load(), 20000);
        QVERIFY(p.lock(lockCases()[0], true));
        waits->go = true;
        p.flow->waitForIdle();
        settle();
        QCOMPARE(waits->calls(), at - 1);
        const QString text = p.flow->statusText();
        qInfo("%s", qPrintable(text));
        QVERIFY2(text.contains("SOLO") && text.contains("Unlock it and ask again"), qPrintable(text));
        QCOMPARE(text.contains("Nothing was sent"), at == 1);
        QVERIFY(!p.flow->fallbackAnnounced() && !p.flow->continueOffline());  // the built-in plan is no way round the lock
        if (at == 1) QVERIFY2(text.startsWith("Not asked:"), qPrintable(text));
        if (at == 2) {  // the answer that was paid for stays, with its reasons
            const auto kept = p.flow->refusedAttempt();
            QVERIFY(p.flow->hasRefusedPlan() && kept);
            QCOMPARE(kept->refusedMgl, bad);
            QVERIFY(std::any_of(kept->reasons.begin(), kept->reasons.end(), [](const orch::PlanReason& r) { return r.code == orch::kPlanLocked; }));
        }
        QVERIFY(p.lock(lockCases()[0], false));
        QVERIFY(p.flow->askForPlan());  // unlocked, the page asks again
        p.flow->waitForIdle();
        settle();
        QVERIFY(waits->calls() > at - 1);
    }
    // The window closes while a request waits: no deadlock, nothing sent.
    auto waits = std::make_shared<Waits>(1, std::vector<ai::StructuredResponse>(1));
    {
        Page p(ownSong());
        p.mock = waits;
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(waits->waiting.load(), 20000);
        std::thread later([waits] {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            waits->go = true;
        });
        p.w.reset();
        later.join();
    }
    QCOMPARE(waits->calls(), 0);
}

// MG-1316 (CAP-0030 AC-1): a rate-limited plan request is told in its own words with Retry this step beside Continue offline.
// Waiting or refreshing sends nothing. The press sends the same request once (not the Brief tab's later edit), records a retry
// attempt naming the failed one and saves no brief. After the song is opened again the retry is still offered and sends the
// stored brief's request. A server error offers no retry.
void TestAiSongFlow::retryRateLimitedPlanStep() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    ai::StructuredResponse limited;
    limited.failure = ai::makeFailure(ai::FailureKind::RateLimited, "provider.rate_limited", "too many requests", 429, 30000);
    ai::StructuredResponse good;
    good.text = exampleMgl();
    good.stopReason = ai::StopReason::EndTurn;
    good.usage.inputTokens = 800;
    good.usage.outputTokens = 100;
    good.usage.reported = true;
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{limited, limited, good});
    const auto otherEvents = [](ws::WorkspaceService& svc) {
        auto rd = std::move(svc.store().read()).take();
        std::vector<std::string> out;
        for (const auto& e : rd->events(100000).value())
            if (e.kind.rfind("plan.llm.", 0) != 0) out.push_back(e.kind + "|" + e.payload);
        return out;
    };
    std::string firstText;
    {
        auto w = std::make_unique<MainWindow>(opts(d, "retry.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
        composer::SongBrief brief;
        brief.prompt = "A bright pop song with a clean guitar.";
        briefTab->setBrief(brief);
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        QVERIFY(!panel->retryButton()->isVisible());
        QVERIFY(flow->askForPlan());
        flow->waitForIdle();
        settle();
        QCOMPARE(mock->calls(), 1);
        firstText = mock->lastRequest().turns.empty() ? std::string() : mock->lastRequest().turns.front().text;
        const QString said = panel->statusLabel()->text();
        QVERIFY2(said == QStringLiteral("The plan request was rate limited by scripted-flow-mock. Nothing is sent automatically. Retry this "
                                        "step sends the same request once; Continue offline uses the built-in planner."),
                 qPrintable(said));
        QVERIFY(panel->retryButton()->isVisible());
        QCOMPARE(panel->retryButton()->accessibleName(), QStringLiteral("Retry the rate-limited plan request"));
        QVERIFY(panel->offlineButton()->isVisible());
        // Waiting and refreshing send nothing.
        QTest::qWait(50);
        QVERIFY(flow->begin());
        settle();
        QCOMPARE(mock->calls(), 1);
        // The Brief tab is edited after the failure; the retry must not read it or save a brief.
        composer::SongBrief edited = brief;
        edited.prompt = "An edit made after the rate limit: zebra trombone.";
        briefTab->setBrief(edited);
        ws::WorkspaceService& svc = *w->document()->workspaceService();
        const auto before = otherEvents(svc);
        panel->retryButton()->click();
        flow->waitForIdle();
        settle();
        QCOMPARE(mock->calls(), 2);
        QCOMPARE(mock->lastRequest().turns.front().text, firstText);
        QVERIFY(mock->lastRequest().turns.front().text.find("zebra") == std::string::npos);
        QVERIFY(otherEvents(svc) == before);  // no brief saved, nothing else written
        orch::SongSessionPlanner planner(svc);
        auto h = planner.history();
        QVERIFY(h.ok() && h.value().size() == 2);
        QCOMPARE(h.value()[1].retryOf, h.value()[0].attempt);
        QCOMPARE(h.value()[1].provenance.requestDigests.front(), h.value()[0].provenance.requestDigests.front());
        QVERIFY(panel->retryButton()->isVisible());  // rate limited again: offered again, not sent
        QCOMPARE(mock->calls(), 2);
    }
    {
        // Opened again: the retry is still offered; the press sends the stored brief's request once.
        auto w = std::make_unique<MainWindow>(opts(d, "retry.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        QCOMPARE(mock->calls(), 2);
        QVERIFY(flow->retryAvailable());
        QVERIFY(panel->retryButton()->isVisible());
        panel->retryButton()->click();
        flow->waitForIdle();
        settle();
        QCOMPARE(mock->calls(), 3);
        QCOMPARE(mock->lastRequest().turns.front().text, firstText);
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QVERIFY(!panel->retryButton()->isVisible());
    }
    {
        // A server error offers no retry, and the slot refuses.
        QTemporaryDir d2;
        ai::StructuredResponse server;
        server.failure = ai::makeFailure(ai::FailureKind::ServerError, "provider.server", "server error", 500);
        auto bad = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false),
                                                               std::vector<ai::StructuredResponse>{server, good});
        auto w = std::make_unique<MainWindow>(opts(d2, "server.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([bad] { return AiSongFlow::Connection{bad, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        composer::SongBrief brief;
        brief.prompt = "A short calm piano piece.";
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(brief);
        auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
        QVERIFY(flow->askForPlan());
        flow->waitForIdle();
        settle();
        QCOMPARE(bad->calls(), 1);
        QVERIFY(!panel->retryButton()->isVisible());
        QVERIFY(panel->statusLabel()->text().contains(QStringLiteral("AI planning is not available")));
        QVERIFY(!flow->retryPlanStep());
        QCOMPARE(bad->calls(), 1);
    }
}

namespace {
// The song's whole event record, in order: requests, results, plans, briefs and revisions.
std::vector<std::string> allEvents(Page& p) {
    (void)p.doc().revisionToken();  // a finished edit is stored now
    auto rd = std::move(p.svc().store().read()).take();
    std::vector<std::string> out;
    for (const auto& e : rd->events(100000).value()) out.push_back(e.kind + "|" + e.payload);
    return out;
}
// A provider with these answers under the name of every scripted mock here (the retry goes to the same provider only).
std::shared_ptr<ai::ScriptedModelProvider> scripted(std::vector<ai::StructuredResponse> answers, bool grammar = false) {
    auto caps = ai::localCompatibleCapabilities(false);
    caps.grammarConstrained = grammar;
    if (grammar) caps.grammarFormat = std::string(ai::kGrammarFormatEbnf);
    return std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", caps, std::move(answers));
}
ai::StructuredResponse tooMany() {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(ai::FailureKind::RateLimited, "provider.rate_limited", "too many requests", 429, 30000);
    return r;
}
ai::StructuredResponse goodPlan() {
    ai::StructuredResponse r;
    r.text = exampleMgl();
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
}  // namespace

// MG-1316 with MG-4043: a lock set after the rate limit stops the retry as it stops a first request: nothing is sent, no
// connection (consent, budget) is asked for, nothing is recorded and the plans in the song stay. Unlocked, one press sends once.
void TestAiSongFlow::retryIsCheckedLikeTheFirstRequest() {
    for (const LockCase& c : lockCases()) {
        Page p(ownSong());
        p.mock = scripted({goodPlan(), tooMany(), goodPlan()});
        QVERIFY2(p.ask(), c.what);  // a stored plan
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        QVERIFY2(p.ask(), c.what);  // the next request is rate limited
        QCOMPARE(p.mock->calls(), 2);
        QVERIFY(p.panel->retryButton()->isVisibleTo(p.panel));

        QVERIFY2(p.lock(c, true), c.what);
        const auto before = allEvents(p);
        const std::string song = p.song();
        const int connections = p.connections;
        p.panel->retryButton()->click();
        p.flow->waitForIdle();
        settle();
        QVERIFY2(p.mock->calls() == 2, qPrintable(QString("%1 is locked and the retry sent a request").arg(c.what)));
        QCOMPARE(p.connections, connections);
        QVERIFY2(allEvents(p) == before, c.what);
        QCOMPARE(p.song(), song);
        const QString text = p.panel->statusLabel()->text();
        QVERIFY2(text.startsWith("Not asked:") && text.contains(c.named) && text.contains("Nothing was sent. Unlock it"), qPrintable(text));
        QVERIFY(!p.panel->offlineButton()->isVisibleTo(p.panel));  // the built-in plan is no way round the lock
        QVERIFY(p.panel->retryButton()->isVisibleTo(p.panel));

        QVERIFY2(p.lock(c, false), c.what);
        p.panel->retryButton()->click();
        p.flow->waitForIdle();
        settle();
        QCOMPARE(p.mock->calls(), 3);
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    }
}

// MG-1316 with MG-1254: a server that stopped taking the grammar gets no retry without it. No connection: the same. Both
// announce the offline way, also after the song was opened again, and record nothing.
void TestAiSongFlow::retryWithoutGrammarOrConnection() {
    for (const bool grammar : {true, false}) {
        Page p(ownSong());
        auto first = scripted({tooMany()}, grammar);
        auto later = scripted({goodPlan()});  // the same name, no grammar any more
        std::shared_ptr<ai::ModelProvider> now = first;
        const auto source = [&now, grammar] {
            AiSongFlow::Connection c{now, now ? QString() : QStringLiteral("not connected"), {}};
            c.constrainToGrammar = grammar;
            return c;
        };
        p.flow->setProviderSource(source);
        QVERIFY(p.ask());
        QCOMPARE(first->calls(), 1);
        QCOMPARE(first->lastRequest().grammar.has_value(), grammar);
        p.w.reset();  // closed and opened again
        p.w = std::make_unique<MainWindow>(opts(p.dir, "locks.mgworkspace"));
        p.w->show();
        QVERIFY(QTest::qWaitForWindowExposed(p.w.get()));
        p.flow = p.w->studioShell()->aiSongFlow();
        p.flow->setProviderSource(source);
        QVERIFY(p.w->composeWithAi());
        settle();
        p.panel = qobject_cast<AiSongFlowPanel*>(tab(*p.w, "ai_song"));
        QVERIFY(p.panel->retryButton()->isVisibleTo(p.panel));
        now = grammar ? later : nullptr;
        const auto before = allEvents(p);
        p.panel->retryButton()->click();
        p.flow->waitForIdle();
        settle();
        QCOMPARE(first->calls(), 1);
        QVERIFY2(later->calls() == 0, "the retry went out without the grammar");
        QVERIFY(allEvents(p) == before);
        const QString said = p.panel->statusLabel()->text();
        QVERIFY2(said.contains(grammar ? "Nothing was sent" : "not connected") && said.contains("continue offline"), qPrintable(said));
        QVERIFY(p.panel->retryButton()->isVisibleTo(p.panel));
        QVERIFY(p.panel->offlineButton()->isVisibleTo(p.panel));
        p.panel->offlineButton()->click();
        settle();
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(later->calls(), 0);
    }
}

// MG-4707 FR-002, route "Ask for a plan": after one refused save the song stays marked as failing although the store works
// again; nothing is recorded or sent until a save succeeds, and after that nothing is sent by itself.
void TestAiSongFlow::askForPlanWaitsWhileSavingFails() {
    Page p(ownSong());
    QVERIFY(p.doc().saveTracker());
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    const auto requests = events(p.svc(), orch::kLlmPlanRequestEvent);
    QVERIFY(!p.ask());
    QVERIFY2(p.flow->statusText().contains("saving the song is failing"), qPrintable(p.flow->statusText()));
    QCOMPARE(p.mock->calls(), 0);
    QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), requests);
    p.doc().saveTracker()->clearFailure();  // a save succeeded
    QTest::qWait(50);
    QCOMPARE(p.mock->calls(), 0);  // nothing sent by itself
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    QCOMPARE(p.mock->calls(), 1);
    QCOMPARE(events(p.svc(), orch::kLlmPlanRequestEvent), requests + 1);
}

// MG-4871 T012 (user path): an approved plan whose run never started is offered Start generation, also after the window is
// opened again; one press starts one run, the approval itself sends nothing, and a second press starts nothing more.
void TestAiSongFlow::startGenerationAfterReopen() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    const QString attempt = p.flow->attempt();
    const int asked = p.mock->calls();
    // The run's start is refused (saving fails), after the approval was stored in one step.
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());
    settle();
    QCOMPARE(p.mock->calls(), asked);  // the approval sends nothing
    QVERIFY(orch::SongSessionPlanner(p.svc()).attempt(attempt.toStdString()).value()->adoptedPlan);
    QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
    QVERIFY2(p.flow->statusText().contains("Start generation"), qPrintable(p.flow->statusText()));
    p.doc().saveTracker()->clearFailure();
    const std::size_t sessionsBefore = events(p.svc(), orch::kLlmPlanAdoptedEvent);
    QCOMPARE(sessionsBefore, std::size_t(1));

    // Reopen: a new window over the same song folder; nothing is sent on reopen and the button is offered.
    p.w.reset();
    p.w = std::make_unique<MainWindow>(opts(p.dir, "locks.mgworkspace"));
    p.w->show();
    QVERIFY(QTest::qWaitForWindowExposed(p.w.get()));
    p.flow = p.w->studioShell()->aiSongFlow();
    p.flow->setProviderSource([&p] { return AiSongFlow::Connection{p.mock, {}, {}}; });
    p.w->composeWithAi();
    settle();
    QCOMPARE(p.mock->calls(), asked);
    QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
    QVERIFY2(p.flow->startGeneration(), qPrintable(p.flow->statusText()));
    settle();
    QVERIFY(!p.flow->canStartGeneration());  // the plan has its run now
    QVERIFY(!p.flow->startGeneration());     // a second press starts nothing
    QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), sessionsBefore);  // no second approval or session
}

// MG-4871 T008: the song folder refuses the approval. The person reads that nothing was stored or sent, no plan, session or
// approval is stored, and approving again stores exactly one of each.
void TestAiSongFlow::approvalFailureStoresNothing() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    const int asked = p.mock->calls();
    const auto sessions = [&p] { return orch::SessionService(p.svc().store()).list().value().size(); };
    const auto plans = [&p] { return orch::PlanEditor(p.svc()).list().value().size(); };
    const std::size_t sessionsBefore = sessions(), plansBefore = plans();
    {
        NoApprovals full(p.dir.filePath("locks.mgworkspace"));
        QVERIFY(full.ok);
        QVERIFY(!p.flow->approvePlan());
        settle();
        const QString said = p.flow->statusText();
        QVERIFY2(said.startsWith("Not approved: ") && said.contains("Nothing was stored or sent; the plan is kept, approve it again."), qPrintable(said));
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(p.mock->calls(), asked);
        QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), std::size_t(0));
        QCOMPARE(sessions(), sessionsBefore);
        QCOMPARE(plans(), plansBefore);
    }
    QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
    settle();
    QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), std::size_t(1));
    QCOMPARE(sessions(), sessionsBefore + 1);
    QCOMPARE(plans(), plansBefore + 1);
}

// MG-4871 T012, FR-006: an approved plan without a run, opened again while another window has the song open: the reason is
// said and nothing is started, stored or sent.
void TestAiSongFlow::readOnlySongStartsNothing() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());  // approved in one step; the run's start is refused
    p.doc().saveTracker()->clearFailure();
    settle();
    const std::size_t adopted = events(p.svc(), orch::kLlmPlanAdoptedEvent);
    QCOMPARE(adopted, std::size_t(1));

    MainWindow second(opts(p.dir, "locks.mgworkspace"));
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));
    QVERIFY2(second.document()->workspaceReadOnly(), "precondition: the second window has the song open read-only");
    AiSongFlow* flow = second.studioShell()->aiSongFlow();
    flow->setProviderSource([&p] { return AiSongFlow::Connection{p.mock, {}, {}}; });
    second.composeWithAi();
    settle();
    QVERIFY(!flow->startGeneration());
    settle();
    QVERIFY2(flow->statusText().contains("the song is open read-only") && flow->statusText().contains("Nothing was sent"), qPrintable(flow->statusText()));
    QCOMPARE(p.mock->calls(), asked);
    QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), adopted);
    QCOMPARE(events(p.svc(), "toolloop.started"), std::size_t(0));
}

// MG-4871 T016: the studio closes after one answered tool turn of the generation. Opened again, the interrupted run is
// offered for Resume; Start generation is not offered, is refused when called, and sends nothing.
void TestAiSongFlow::interruptedRunIsNotStartedAgain() {
    Page p(ownSong());
    auto model = std::make_shared<PlanThenOneTurn>();
    const auto source = [model] { return AiSongFlow::Connection{model, {}, {}}; };
    p.flow->setProviderSource(source);
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    QCOMPARE(model->calls.load(), 1);
    QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->turnGiven.load() && model->blocked.load(), 60000);
    std::thread later([model] {  // the request in flight ends while the window closes
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        model->release = true;
    });
    p.w.reset();
    later.join();
    const int sent = model->calls.load();

    p.w = std::make_unique<MainWindow>(opts(p.dir, "locks.mgworkspace"));
    p.w->show();
    QVERIFY(QTest::qWaitForWindowExposed(p.w.get()));
    p.flow = p.w->studioShell()->aiSongFlow();
    p.flow->setProviderSource(source);
    p.w->composeWithAi();
    settle();
    QVERIFY(events(p.svc(), "toolloop.turn_dispatched") >= 1);  // precondition: the turn is on record
    auto* composer = p.w->findChild<ComposerSessionService*>();
    QVERIFY(composer);
    QVERIFY2(composer->resumeInfo().available, qPrintable(composer->resumeInfo().reason));
    QVERIFY2(!p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
    QVERIFY(!p.flow->startGeneration());
    settle();
    QVERIFY2(p.flow->statusText().contains("Choose Resume"), qPrintable(p.flow->statusText()));
    QCOMPARE(model->calls.load(), sent);
    QCOMPARE(events(p.svc(), orch::kLlmPlanAdoptedEvent), std::size_t(1));
}

// MG-4707 FR-003: the request journals that the window hands to its AI pages (the composer tabs and the Compare dock) refuse a
// new paid request while saving the song fails, and nothing of it is stored; when saving works again they take one.
void TestAiSongFlow::journalsRefuseWhileSavingFails() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());  // approved, not started: the session's tasks have no request yet
    settle();
    const auto sessions = orch::SessionService(p.svc().store()).list().value();
    QCOMPARE(sessions.size(), std::size_t(1));
    const auto view = orch::SessionService(p.svc().store()).load(sessions.front().id);
    QVERIFY(view.ok() && !view.value().tasks.empty());
    const auto stored = [&p] { return std::move(p.svc().store().read()).take()->attempts(std::nullopt, 100).value().size(); };
    ws::IntentInput paid;
    paid.task = view.value().tasks.front().record.id;
    paid.requestDigest = std::string(64, 'a');
    paid.reserveMicros = 1000;
    const auto journals = p.w->findChildren<ComposerServicesProvider*>();
    QVERIFY2(journals.size() >= 2, "the composer tabs and the Compare dock each have their services");
    const std::size_t before = stored();
    for (auto* j : journals) {
        QVERIFY(j->services());
        const auto refused = j->services()->journal.recordIntent(paid);
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("ws.journal.persistence"));
    }
    QCOMPARE(stored(), before);
    p.doc().saveTracker()->clearFailure();
    for (auto* j : journals) {
        const auto taken = j->services()->journal.recordIntent(paid);
        QVERIFY2(taken.ok(), taken.ok() ? "" : taken.error().message.c_str());
    }
    QCOMPARE(stored(), before + static_cast<std::size_t>(journals.size()));
}

// MG-4871 FR-009 (outside reading S3, it can cost money): the plan was paid for, and its generation ran offline to its end because no
// AI was connected. After a restart with a model connected, and with no saved composer session to tell of the run, the studio
// doesn't say "has not started", offers no Start generation and starts nothing. The way it names instead works, offline.
void TestAiSongFlow::finishedOfflineRunIsNotOffered() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    p.connected = false;
    QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
    auto* session = p.w->composerSession();
    QTRY_VERIFY_WITH_TIMEOUT(!session->service()->isRunning(), 60000);
    settle();
    QCOMPARE(p.mock->calls(), asked);  // the roles ran offline
    QVERIFY(!p.flow->canStartGeneration());
    QVERIFY(p.doc().saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QStringLiteral("not a session")).ok());
    QVERIFY(p.doc().flushAutosave());

    p.w.reset();
    p.connected = true;
    p.w = std::make_unique<MainWindow>(opts(p.dir, "locks.mgworkspace"));
    p.w->show();
    QVERIFY(QTest::qWaitForWindowExposed(p.w.get()));
    p.flow = p.w->studioShell()->aiSongFlow();
    p.flow->setProviderSource([&p] { return AiSongFlow::Connection{p.mock, {}, {}}; });
    p.w->composeWithAi();
    settle();
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*p.w, "ai_song"));
    QVERIFY(panel);
    const QString said = p.flow->statusText();
    QVERIFY2(!p.flow->canStartGeneration() && panel->primaryButton()->text() != "Start generation", qPrintable(said));
    QVERIFY2(said.contains("has already run") && !said.contains("has not started"), qPrintable(said));
    QVERIFY(!p.flow->startGeneration());
    settle();
    const QString refused = p.flow->statusText();
    QVERIFY2(refused.startsWith("Not started: ") && refused.contains("Nothing was sent") && refused.contains("Start from MGL plan"), qPrintable(refused));
    QVERIFY(!p.w->composerSession()->service()->isRunning());
    QCOMPARE(p.mock->calls(), asked);

    // The way that the words name: the plan's text from Plan card into MGL plan, then Start from MGL plan.
    auto* card = qobject_cast<PlanCardPanel*>(tab(*p.w, "plan_card"));
    QVERIFY(card && !card->advancedText().isEmpty());
    auto* editor = p.w->findChild<MglEditorPanel*>();
    QVERIFY(editor);
    editor->setPlanText(card->advancedText());
    QVERIFY2(p.w->composerSession()->startFromPlan(), qPrintable(p.w->composerSession()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    QCOMPARE(p.mock->calls(), asked);
}

// MG-4871 (outside reading S4): requests of the generation are on record, but the run can't be resumed. Start generation is refused
// and the words name what can be done, never a Resume that isn't offered.
void TestAiSongFlow::runWithoutResumeNamesTheWay() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());  // approved; the run's start is refused
    p.doc().saveTracker()->clearFailure();
    settle();
    const auto sessions = orch::SessionService(p.svc().store()).list().value();
    QCOMPARE(sessions.size(), std::size_t(1));
    const auto view = orch::SessionService(p.svc().store()).load(sessions.front().id);
    QVERIFY(view.ok() && !view.value().tasks.empty());
    {  // the record that a sent tool turn leaves
        auto tx = std::move(p.svc().store().write()).take();
        QVERIFY(tx->appendEvent(ws::EventRecord{ws::processIdGenerator().next<ws::IdKind::Event>().value(), "toolloop.turn_dispatched",
                                                view.value().tasks.front().record.id.str(), "{}", ws::utcNow()}).ok());
        QVERIFY(tx->commit().ok());
    }
    QVERIFY(!p.w->composerSession()->service()->resumeInfo().available);  // precondition
    QVERIFY(!p.flow->startGeneration());
    settle();
    const QString said = p.flow->statusText();
    QVERIFY2(said.startsWith("Not started: ") && said.contains("Start from MGL plan") && said.contains("Nothing was sent"), qPrintable(said));
    QVERIFY2(!said.contains("resume it", Qt::CaseInsensitive) && !said.contains("Choose Resume"), qPrintable(said));
    QVERIFY2(said.contains("was started, but it did not finish") && !said.contains("has already run"), qPrintable(said));  // N4
    QVERIFY(!p.flow->canStartGeneration());
    QCOMPARE(p.mock->calls(), asked);
}

// MG-4707 FR-002: the first answer is no valid plan and saving fails before the repair. The repair isn't sent and the words say so and
// name a command that exists. When that end can't be stored either, a Cancel of the next question claims no request that has left.
void TestAiSongFlow::repairWaitsWhileSavingFails() {
    class NeverLeft : public ai::ScriptedModelProvider {
    public:
        NeverLeft() : ScriptedModelProvider("scripted-flow-mock", ai::localCompatibleCapabilities(false), {}) {}
        ai::StructuredResponse send(const ai::StructuredRequest&) override {
            held = true;
            for (int i = 0; i < 2000 && !gone; ++i) QThread::msleep(5);
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled", "cancelled before request; nothing was sent"));
        }
        void cancel() override { gone = true; }
        std::atomic<bool> held{false}, gone{false};
    };
    for (const bool stored : {true, false}) {
        Page p(ownSong());
        p.mock = mockProvider("MGL 1\nthis is not a plan\n");
        QVERIFY(p.flow->askForPlan());
        QThread::msleep(500);  // the answer ends; no event runs, so the window has not taken it
        p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        {
            std::optional<NoApprovals> full;
            if (!stored) full.emplace(p.dir.filePath("locks.mgworkspace"), orch::kLlmPlanResultEvent);
            QVERIFY(stored || full->ok);
            p.flow->waitForIdle();
            settle();
        }
        p.doc().saveTracker()->clearFailure();
        QCOMPARE(p.mock->calls(), 1);
        const QString said = p.flow->statusText();
        if (stored)
            QVERIFY2(said.contains("Edit > Retry save") && said.contains("then try again. The repair request was not sent. "), qPrintable(said));
        else
            QVERIFY2(said.startsWith("The outcome of the request could not be stored in the song: "), qPrintable(said));  // MG-5292: the song has the text
        auto waits = std::make_shared<NeverLeft>();
        p.mock = waits;
        const auto end = qScopeGuard([&] { waits->gone = true; });
        QVERIFY(p.flow->askForPlan());
        QTRY_VERIFY_WITH_TIMEOUT(waits->held.load(), 20000);
        p.flow->cancel();
        p.flow->waitForIdle();
        settle();
        QVERIFY2(p.flow->statusText().startsWith("AI planning is not available: the plan request failed ("), qPrintable(p.flow->statusText()));
    }
}

// MG-4871 (second reading N1, it can cost money): a song of an earlier version. Its plan was generated, and only the composer's record
// of that run tells it; there is no mark of its own. The studio offers no second run and sends nothing.
void TestAiSongFlow::olderRunIsNotOfferedAgain() {
    Page p(ownSong());
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    const auto sessions = orch::SessionService(p.svc().store()).list().value();
    QCOMPARE(sessions.size(), std::size_t(1));
    const QString record = QStringLiteral("{\"schema\":\"mg.composer.resume/1\",\"run\":\"mg4871-older-run\",\"session\":\"%1\",\"plan\":\"x\",\"origin\":\"plan\","
                                          "\"state\":\"done\",\"params\":{}}").arg(QString::fromStdString(sessions.front().id.str()));
    QVERIFY(p.doc().saveDraft(QString::fromUtf8(composer::kRunRecordDraftKey), record).ok());
    QVERIFY(p.doc().flushAutosave());
    QCOMPARE(events(p.svc(), orch::kLlmPlanRunEvent), std::size_t(0));
    p.reopen();
    const QString said = p.flow->statusText();
    QVERIFY2(!p.flow->canStartGeneration() && p.panel->primaryButton()->text() != "Start generation", qPrintable(said));
    QVERIFY2(said.contains("has already run") && !said.contains("has not started"), qPrintable(said));
    QVERIFY(!p.flow->startGeneration());
    settle();
    QVERIFY2(p.flow->statusText().startsWith("Not started: ") && p.flow->statusText().contains("Nothing was sent"), qPrintable(p.flow->statusText()));
    QVERIFY(!p.w->composerSession()->service()->isRunning());
    QCOMPARE(p.mock->calls(), asked);
}

// MG-4871 (second reading N1): a paid run that the song could not store as starting never ran. The composer keeps its record, which
// names the session, but the plan's Start generation is still offered, also after a restart.
void TestAiSongFlow::refusedStartOfAPaidRunIsOffered() {
    class Paid final : public ai::ScriptedModelProvider {
    public:
        explicit Paid(std::vector<ai::StructuredResponse> plan) : ScriptedModelProvider("scripted-flow-mock", ai::claudeCapabilities(), std::move(plan)) {}
        bool isMock() const override { return false; }  // as a model that costs money; nothing leaves this computer
    };
    Page p(ownSong());
    ai::StructuredResponse plan;
    plan.text = exampleMgl();
    plan.stopReason = ai::StopReason::EndTurn;
    p.mock = std::make_shared<Paid>(std::vector<ai::StructuredResponse>{plan});
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&p.svc().store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before && s.sql.find("INSERT INTO checkpoints") != std::string::npos) return Error{"ws.store.io", "database or disk is full"};
        return std::nullopt;
    });
    QVERIFY(!p.flow->startGeneration());
    settle();
    sql->setStatementHookForTest({});
    QVERIFY2(p.flow->statusText().contains("could not store that this run starts"), qPrintable(p.flow->statusText()));
    QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
    p.doc().retrySave();
    QVERIFY(p.doc().checkpointStage().ok());  // what the periodic checkpoint does after 10 s
    p.reopen();
    QVERIFY(p.doc().draft(QString::fromUtf8(composer::kRunRecordDraftKey)));  // precondition: the record is in the song
    QVERIFY2(p.flow->canStartGeneration() && p.flow->statusText().contains("has not started"), qPrintable(p.flow->statusText()));
    QCOMPARE(p.mock->calls(), asked);
}

// MG-4871 (second reading N1): neither a record nor a mark, but the song holds changes that a composer session stored after the approval,
// as a song of an earlier version whose plan was generated offline does. The page says what is known; a run with a model is asked about once
// more, and a run without a model is not.
void TestAiSongFlow::unclearRunIsAskedOnce() {
    Page p(ownSong());
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    const int asked = p.mock->calls();
    auto* card = qobject_cast<PlanCardPanel*>(tab(*p.w, "plan_card"));
    auto* editor = p.w->findChild<MglEditorPanel*>();
    QVERIFY(card && editor);
    editor->setPlanText(card->advancedText());
    QVERIFY2(p.w->composerSession()->startFromPlan(), qPrintable(p.w->composerSession()->statusText()));  // offline
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    settle();
    QVERIFY(p.doc().flushAutosave());
    QCOMPARE(p.mock->calls(), asked);
    p.reopen();
    // The composer session is still listed: the page is at its changes, claims nothing about the run and offers no start.
    QVERIFY2(p.flow->step() == composer::AiFlowStep::Approve && !p.flow->statusText().contains("has not started"), qPrintable(p.flow->statusText()));
    QCOMPARE(p.panel->primaryButton()->text(), QStringLiteral("Show the changes"));
    QVERIFY(p.doc().saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QStringLiteral("not a session")).ok());
    p.reopen();
    QStringList questions;
    bool yes = false;
    const QString unclear = p.flow->statusText();
    QVERIFY2(p.flow->canStartGeneration() && unclear.contains("does not say whether") && !unclear.contains("has not started"), qPrintable(unclear));
    p.w->composerSession()->service()->setReplacePrompter([](int) { return true; });
    // The program's own box: Enter, Escape and its close button start nothing.
    for (const int way : {0, 1, 2}) {
        int boxes = 0;
        QTimer look;
        connect(&look, &QTimer::timeout, this, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || boxes) return;
            ++boxes;
            if (box->text().contains("may already have run")) questions << box->text();
            if (way == 2) box->close();
            else QTest::keyClick(box->focusWidget() ? box->focusWidget() : box, way ? Qt::Key_Escape : Qt::Key_Return);
        });
        look.start(20);
        QVERIFY(!p.flow->startGeneration());
        QCOMPARE(boxes, 1);
        QCOMPARE(questions.size(), way + 1);
        QCOMPARE(p.mock->calls(), asked);
    }
    questions.clear();
    p.flow->setStartAgainPrompter([&](const QString& q) { return questions << q, yes; });
    QVERIFY(p.flow->canStartGeneration());
    QVERIFY(!p.flow->startGeneration());  // No
    settle();
    QCOMPARE(questions.size(), 1);
    QVERIFY2(questions.front().contains("may already have run"), qPrintable(questions.front()));
    QVERIFY2(p.flow->statusText().startsWith("Not started: ") && p.flow->statusText().contains("Nothing was sent"), qPrintable(p.flow->statusText()));
    QVERIFY(p.flow->canStartGeneration() && !p.w->composerSession()->service()->isRunning());
    QCOMPARE(p.mock->calls(), asked);
    p.flow->setStartAgainPrompter({});  // nobody to ask: not started
    QVERIFY(!p.flow->startGeneration());
    QCOMPARE(p.mock->calls(), asked);
    p.flow->setStartAgainPrompter([&](const QString& q) { return questions << q, yes; });
    p.connected = false;  // no model: nothing can cost, no question
    QVERIFY2(p.flow->startGeneration(), qPrintable(p.flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    settle();
    QCOMPARE(questions.size(), 1);
    QCOMPARE(p.mock->calls(), asked);
    QCOMPARE(events(p.svc(), orch::kLlmPlanRunEvent), std::size_t(1));  // now it is known
}

// MG-4871 (ruling 502): a plan that an earlier version approved, in a song that holds no change, no record and no note. An offline run could
// have ended without a change, so the page does not say that the generation has not started, and a run with a model is asked about once.
void TestAiSongFlow::olderPlanWithoutATraceIsAskedAbout() {
    Page p(ownSong());
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    QVERIFY(orch::SongSessionPlanner(p.svc()).history().value().back().runsNoted);
    p.reopen();
    QVERIFY2(p.flow->canStartGeneration() && p.flow->statusText().contains("has not started"), qPrintable(p.flow->statusText()));  // a plan of now
    {  // the approval as an earlier version wrote it: without the word on noted runs
        std::optional<ws::EventRecord> approval;
        {
            auto rd = std::move(p.svc().store().read()).take();
            for (const auto& e : rd->events(100000).value())
                if (e.kind == orch::kLlmPlanAdoptedEvent) approval = e;
        }
        QVERIFY(approval);
        const auto now = Json::parse(approval->payload).value();
        Json before = Json::object();
        for (const auto& [key, value] : now.asObject())
            if (key != "runs_noted") before[key] = value;
        approval->id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
        approval->payload = before.dump();
        auto tx = std::move(p.svc().store().write()).take();
        QVERIFY(tx->appendEvent(*approval).ok() && tx->commit().ok());
    }
    const int asked = p.mock->calls();
    p.reopen();
    int questions = 0;
    p.flow->setStartAgainPrompter([&](const QString&) { return ++questions, false; });
    const QString said = p.flow->statusText();
    QVERIFY2(p.flow->canStartGeneration() && said.contains("does not say whether") && !said.contains("has not started"), qPrintable(said));
    QVERIFY2(!said.contains("holds changes"), qPrintable(said));  // it holds none
    QVERIFY(!p.flow->startGeneration());
    settle();
    QCOMPARE(questions, 1);
    QVERIFY(!p.w->composerSession()->service()->isRunning());
    QCOMPARE(p.mock->calls(), asked);
}

// MG-4871 (second reading N2): the song takes no note of the run, neither at its start nor at its end. The window says so and what
// follows; the note is stored as soon as the song takes it.
void TestAiSongFlow::runThatCouldNotBeNotedIsTold() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    p.connected = false;
    {
        NoApprovals full(p.dir.filePath("locks.mgworkspace"), orch::kLlmPlanRunEvent);
        QVERIFY(full.ok);
        QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning() && !p.w->composerSession()->service()->endNotToldYet(), 60000);
        settle();
        QVERIFY2(p.flow->statusText().contains("could not note that this plan's generation has run"), qPrintable(p.flow->statusText()));
        QVERIFY(!p.flow->canStartGeneration());
        QCOMPARE(events(p.svc(), orch::kLlmPlanRunEvent), std::size_t(0));
    }
    p.w->composeWithAi();
    settle();
    QCOMPARE(events(p.svc(), orch::kLlmPlanRunEvent), std::size_t(1));
    QVERIFY2(!p.flow->canStartGeneration() && !p.flow->statusText().contains("could not note"), qPrintable(p.flow->statusText()));
}

// MG-3985 FR-013: the roles that the person approved with the plan are shown beside Start generation and used by it, also after a restart.
void TestAiSongFlow::approvedRolesAreUsedAfterReopen() {
    Page p(ownSong());
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    p.flow->setRoleChosen("percussion_specialist", true);
    p.flow->setRoleChosen("melody_specialist", false);
    p.flow->setRoleChosen("lead_composer", true);
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());
    p.doc().saveTracker()->clearFailure();
    settle();
    const int asked = p.mock->calls();
    for (const bool reopened : {false, true}) {
        if (reopened) p.reopen();
        QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
        QVERIFY(p.panel->findChild<QWidget*>("aiSongRoleChoices")->isVisibleTo(p.panel));
        const auto box = [&](const char* role) { return p.panel->findChild<QCheckBox*>(QStringLiteral("roleChoice_") + role); };
        QVERIFY(box("percussion_specialist")->isChecked() && !box("melody_specialist")->isChecked() && box("lead_composer")->isChecked());
        QVERIFY(!box("percussion_specialist")->isEnabled() && !box("melody_specialist")->isEnabled());  // approved: nothing to choose
        p.flow->setRoleChosen("melody_specialist", true);
        QVERIFY(!box("melody_specialist")->isChecked());
    }
    // Another length in the brief than at the approval: the lead composer is told the approved one.
    composer::SongBrief later;
    later.prompt = "A warm evening song.";
    later.durationSeconds = 300;
    qobject_cast<BriefPanel*>(tab(*p.w, "brief"))->setBrief(later);
    int questions = 0;
    p.flow->setStartAgainPrompter([&](const QString&) { return ++questions, false; });
    p.connected = false;  // the roles run offline
    QVERIFY2(p.flow->startGeneration(), qPrintable(p.flow->statusText()));
    QCOMPARE(questions, 0);
    const auto& started = p.flow->startedRoles();
    const auto runs = [&](const char* role) { return std::find(started.begin(), started.end(), role) != started.end(); };
    QVERIFY(runs("percussion_specialist") && runs("lead_composer") && !runs("melody_specialist"));
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    settle();
    const orch::Coordinator* run = p.w->composerSession()->service()->coordinator();
    QVERIFY(run && run->config().brief);
    QCOMPARE(run->config().brief->durationSeconds.value_or(0), 60.0);
    QCOMPARE(p.mock->calls(), asked);
}

// MG-3985 FR-013, with an AI connected (a stand-in): after a reopen only the approved roles ask it, and the lead composer is told the
// approved genre, not the one that the Brief tab holds by then.
void TestAiSongFlow::onlyApprovedRolesAskTheAi() {
    Page p(ownSong());
    auto model = std::make_shared<PlanThenRoles>();
    const auto source = [model] { return AiSongFlow::Connection{model, {}, {}}; };
    p.flow->setProviderSource(source);
    composer::SongBrief b;
    b.prompt = "A warm evening song.";
    b.tempo = 96;
    b.genre = "jazz";
    auto* brief = qobject_cast<BriefPanel*>(tab(*p.w, "brief"));
    brief->setBrief(b);
    QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
    p.flow->setRoleChosen("lead_composer", true);
    p.flow->setRoleChosen("melody_specialist", false);  // on by default
    p.doc().saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!p.flow->approvePlan());
    p.doc().saveTracker()->clearFailure();
    settle();
    QVERIFY(model->asked().empty());

    p.reopen();
    p.flow->setProviderSource(source);
    b.genre = "ambient";
    qobject_cast<BriefPanel*>(tab(*p.w, "brief"))->setBrief(b);
    QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
    QVERIFY(model->asked().empty());  // opening the song asks nobody
    QVERIFY2(p.flow->startGeneration(), qPrintable(p.flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    settle();
    const auto asked = model->asked();
    const auto& started = p.flow->startedRoles();
    QVERIFY(std::find(started.begin(), started.end(), "melody_specialist") == started.end());
    QVERIFY(asked.count("lead_composer") == 1 && asked.count("melody_specialist") == 0);
    for (const auto& [role, text] : asked)
        QVERIFY2(std::find(started.begin(), started.end(), role) != started.end(), role.c_str());
    QVERIFY2(asked.at("lead_composer").find("jazz") != std::string::npos && asked.at("lead_composer").find("ambient") == std::string::npos,
             asked.at("lead_composer").c_str());
}

// MG-3985 FR-014: an approval of an earlier version doesn't name the roles. The page shows them and asks; it never takes the usual ones unasked.
void TestAiSongFlow::approvalWithoutRolesIsAskedAbout() {
    Page p(ownSong());
    QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
    {
        std::optional<ws::EventRecord> approval;
        {
            auto rd = std::move(p.svc().store().read()).take();
            for (const auto& e : rd->events(100000).value())
                if (e.kind == orch::kLlmPlanAdoptedEvent) approval = e;
        }
        QVERIFY(approval);
        const auto now = Json::parse(approval->payload).value();
        Json before = Json::object();
        for (const auto& [key, value] : now.asObject())
            if (key != "run") before[key] = value;
        approval->id = ws::processIdGenerator().next<ws::IdKind::Event>().value();
        approval->payload = before.dump();
        auto tx = std::move(p.svc().store().write()).take();
        QVERIFY(tx->appendEvent(*approval).ok() && tx->commit().ok());
    }
    const int asked = p.mock->calls();
    p.reopen();
    p.connected = false;
    QVERIFY(p.flow->canStartGeneration());
    QVERIFY2(p.flow->statusText().contains("does not say which roles"), qPrintable(p.flow->statusText()));
    auto* melody = p.panel->findChild<QCheckBox*>("roleChoice_melody_specialist");
    QVERIFY(melody && melody->isVisibleTo(p.panel) && melody->isEnabled() && melody->isChecked());
    melody->setChecked(false);
    QStringList questions;
    bool yes = false;
    p.flow->setStartAgainPrompter({});  // nobody to ask: not started
    QVERIFY(!p.flow->startGeneration());
    p.flow->setStartAgainPrompter([&](const QString& q) { return questions << q, yes; });
    QVERIFY(!p.flow->startGeneration());  // No
    settle();
    QCOMPARE(questions.size(), 1);
    QVERIFY2(questions.front().contains("does not say which roles") && questions.front().contains(p.panel->findChild<QCheckBox*>("roleChoice_bass_specialist")->text()) &&
                 !questions.front().contains(melody->text()),
             qPrintable(questions.front()));
    QVERIFY2(!questions.front().contains("Brief tab"), qPrintable(questions.front()));  // the lead composer isn't ticked
    QVERIFY2(p.flow->statusText().startsWith("Not started: check the roles"), qPrintable(p.flow->statusText()));
    QVERIFY(p.flow->canStartGeneration() && !melody->isChecked() && !p.w->composerSession()->service()->isRunning());
    // With the lead composer ticked the question says where its genre and length come from, and what they are.
    auto* lead = p.panel->findChild<QCheckBox*>("roleChoice_lead_composer");
    QVERIFY(lead && !lead->isChecked());
    lead->setChecked(true);
    composer::SongBrief later;
    later.prompt = "A warm evening song.";
    QVERIFY(!later.durationSeconds);
    for (const bool filled : {false, true}) {
        if (filled) later.genre = "jazz", later.durationSeconds = 90;
        qobject_cast<BriefPanel*>(tab(*p.w, "brief"))->setBrief(later);
        QVERIFY(!p.flow->startGeneration());  // No
        settle();
        QVERIFY2(questions.back().contains(filled ? "from the Brief tab as it is now (genre: jazz, length: 90 seconds)"
                                                  : "from the Brief tab as it is now (genre: not set, length: 60 seconds)"),
                 qPrintable(questions.back()));
    }
    QCOMPARE(questions.size(), 3);
    lead->setChecked(false);
    yes = true;
    QVERIFY2(p.flow->startGeneration(), qPrintable(p.flow->statusText()));
    const auto& started = p.flow->startedRoles();
    QVERIFY(std::find(started.begin(), started.end(), "melody_specialist") == started.end());
    QVERIFY(std::find(started.begin(), started.end(), "bass_specialist") != started.end());
    QTRY_VERIFY_WITH_TIMEOUT(!p.w->composerSession()->service()->isRunning(), 60000);
    settle();
    QCOMPARE(questions.size(), 4);
    QCOMPARE(p.mock->calls(), asked);
}

// MG-3986 (SC-004): two rows of one name, a row without a name and a name that can't be used stop the approval in the window; nothing is
// stored, started or sent, and the next approval with good names works.
void TestAiSongFlow::refusedSectionNameStoresNothing() {
    Page p(compiled(exampleMgl()));
    QVERIFY(p.ask());
    QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
    auto* host = qobject_cast<WorkspacePanelHost*>(tab(*p.w, "plan_editor"));
    auto* editor = host ? qobject_cast<PlanEditorPanel*>(host->ensurePanel()) : nullptr;
    QVERIFY(editor);
    auto* rows = editor->findChild<QTableWidget*>("planEditorSections");
    QVERIFY(rows && rows->rowCount() == 2);
    const std::pair<const char*, const char*> cases[] = {
        {"A", "Not approved: sections 1 and 2 have the same name \"A\"; give one of them another name"},
        {"", "Not approved: section 2 has no name"},
        {"2nd part", "Not approved: section 2: \"2nd part\" can't be a section name"}};
    const auto before = allEvents(p);
    for (const auto& [name, reason] : cases) {
        rows->item(1, 0)->setText(name);
        p.panel->primaryButton()->click();
        p.flow->waitForIdle();
        settle();
        QVERIFY2(p.flow->statusText().contains(QLatin1String(reason)), qPrintable(p.flow->statusText()));
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        QVERIFY2(allEvents(p) == before, name);
        QCOMPARE(p.mock->calls(), 1);
    }
    rows->item(1, 0)->setText("Refrain");
    p.panel->primaryButton()->click();
    p.flow->waitForIdle();
    settle();
    QVERIFY2(p.flow->step() != composer::AiFlowStep::Review, qPrintable(p.flow->statusText()));
}

// MG-4351: an imported song goes through "Compose with AI", from the plan to the roles. What it says about rights is in no request, and the
// question whether it may be sent comes as often, and in the same words, as for the same song without these entries.
void TestAiSongFlow::rightsAreNotSent() {
    const std::map<std::string, std::string> rights{
        {"reference_licences", R"([{"date":"2026-12-18","declared_by":"QXDECLARER","licence":"QXTERMS","reference":"QXREFERENCE","url":"https://example.org/qxaddress"}])"},
        {"licence", "QXCOPYRIGHT"},
        {"ai_provenance", "MidiGenesis AI provenance: QXMARK"}};
    std::vector<QStringList> questions;
    std::vector<std::size_t> requests;
    for (const bool with : {false, true}) {
        Composition song = ownSong();
        song.metadata["source"] = "smf-import";
        if (with)
            for (const auto& [name, text] : rights) song.metadata[name] = text;
        Page p(song);
        ai::StructuredResponse answer;
        answer.text = exampleMgl();
        answer.stopReason = ai::StopReason::EndTurn;
        answer.usage.inputTokens = 800;
        answer.usage.outputTokens = 100;
        answer.usage.reported = true;
        const auto ai = std::make_shared<ListeningProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{answer});
        p.mock = ai;
        QStringList asked;
        p.w->composerSession()->service()->setRightsPrompter([&](const QString& question) {
            asked << question;
            return true;
        }, p.dir.path());
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.flow->approvePlan(), qPrintable(p.flow->statusText()));
        p.flow->waitForIdle();
        settle();
        const auto heard = ai->heard();
        QVERIFY(heard.size() > 1);  // the plan and at least one role
        for (const std::string& text : heard) {
            QVERIFY2(text.find("QX") == std::string::npos && text.find("qxaddress") == std::string::npos, text.substr(0, 400).c_str());
            for (const auto& [name, unused] : rights)
                if (name != "licence") QVERIFY2(text.find(name) == std::string::npos, name.c_str());  // "licence" is a word a prompt may use
        }
        QCOMPARE(asked.size(), 1);
        questions.push_back(asked);
        requests.push_back(heard.size());
        const auto& kept = p.doc().comp().metadata;
        for (const auto& [name, text] : rights) QCOMPARE(kept.count(name), std::size_t(with ? 1 : 0));
    }
    QCOMPARE(questions[0], questions[1]);
    QCOMPARE(requests[0], requests[1]);
}

MG_QTEST_MAIN(test_ai_song_flow, TestAiSongFlow)
#include "test_ai_song_flow.moc"
