// MG-5313, stories 2 and 4 in the windows and commands that make a song: asking for a plan, trying it again, approving and starting it, a
// song from one sentence, and `studio song`. While the song's list of earlier requests can be read only up to a point, nothing is asked of
// a model, and work without a model goes on. Made-up songs in temporary folders. Scripted models only: no network, no key.
#include "mg_test_main.h"
#include <QDir>
#include <QDockWidget>
#include <QLabel>
#include <QMessageBox>
#include <QScopeGuard>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/studio_accounts.h"
#include "ai_song_flow.h"
#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "mg5313_records.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/durability.h"
#include "session_controls_bar.h"
#include "studio_core.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg5313;

namespace {

const QString kPartRead = QStringLiteral("part of the song's records could not be read (");

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
QTabWidget* composerTabs(MainWindow& w) { return w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs"); }
QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = composerTabs(w);
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
std::string planText() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}
ai::StructuredResponse answer(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage = {800, 100, 0, 0, true};
    return r;
}
std::shared_ptr<ai::ScriptedModelProvider> scripted(std::vector<ai::StructuredResponse> replies) {
    return std::make_shared<ai::ScriptedModelProvider>("scripted-mock", ai::localCompatibleCapabilities(false), std::move(replies));
}
MainWindow::Options options(const QString& folder, const QString& song) {
    const QDir d(folder);
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.credentialStore = std::make_shared<mgtest::AccountStore>();
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = song;
    return o;
}

// Closes every question of the studio with Escape and keeps what was asked.
struct Watch {
    QStringList asked;
    QTimer timer;
    Watch() {
        QObject::connect(&timer, &QTimer::timeout, &timer, [this] {
            auto* box = QApplication::activeModalWidget();
            if (!box) return;
            auto* message = qobject_cast<QMessageBox*>(box);
            asked << (message ? message->text() : QString::fromLatin1(box->metaObject()->className()));
            box->close();
        });
        timer.start(20);
    }
};

// A window over a song folder with the AI song page. `connections` counts how often the model was asked for.
struct Page {
    QTemporaryDir dir;
    QString song = dir.filePath("song.mgworkspace");
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<ai::ScriptedModelProvider> mock;
    AiSongFlow* flow = nullptr;
    int connections = 0;
    bool connected = true;

    explicit Page(std::vector<ai::StructuredResponse> replies = std::vector<ai::StructuredResponse>(60, answer(planText()))) : mock(scripted(std::move(replies))) {
        open();
        // An edit is stored half a second or more after it was made; stored here, so that its version isn't added in the middle of a test.
        if (!w->document()->setComposition(mgtest::modeSong(), "seed") || !w->document()->flushAutosave()) qFatal("the song was not stored");
        composer::SongBrief b;
        b.prompt = "A warm evening song.";
        b.tempo = 96;
        qobject_cast<BriefPanel*>(tab(*w, "brief"))->setBrief(b);
    }
    void open() {
        w = std::make_unique<MainWindow>(options(dir.path(), song));
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qFatal("the window did not open");
        flow = w->studioShell()->aiSongFlow();
        flow->setProviderSource([this] {
            ++connections;
            return connected ? AiSongFlow::Connection{mock, {}, {}} : AiSongFlow::Connection{nullptr, QStringLiteral("not connected"), {}};
        });
        w->composerSession()->service()->setReplacePrompter([](int) { return true; });
        w->composeWithAi();
        settle();
    }
    void close() { w.reset(); }
    ws::WorkspaceService& svc() { return *w->document()->workspaceService(); }
    std::string songId() { return svc().info().id.str(); }
    int entries(const char* kind) { return sql(song, QStringLiteral("SELECT count(*) FROM events WHERE kind = '%1'").arg(QLatin1String(kind))).toInt(); }
    bool ask() {
        const bool sent = flow->askForPlan();
        flow->waitForIdle();
        settle();
        return sent;
    }
    // Approved, and the start of its generation refused, so that nothing in the song tells of a run.
    bool approveWithoutARun() {
        w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        const bool started = flow->approvePlan();
        w->document()->saveTracker()->clearFailure();
        settle();
        return !started && flow->canStartGeneration();
    }
    template <class Planner>
    static auto adopt(Planner& planner, const std::string& id, const orch::PlanDraft& draft, const orch::DurableSessionConfig& cfg, orch::SessionService& sessions) {
        if constexpr (requires { planner.adoptAndStart(id, draft, cfg, sessions, orch::TaskActor::user(), false); })
            return planner.adoptAndStart(id, draft, cfg, sessions, orch::TaskActor::user(), false);
        else  // the code before MG-5313, for the run that shows which tests were red
            return planner.adoptAndStart(id, draft, cfg, sessions, orch::TaskActor::user());
    }
    // The approval alone, as after a program that ended right behind it; also for a plan that was made offline.
    bool adoptOnly() {
        orch::SongSessionPlanner planner(svc());
        orch::SessionService sessions(svc().store());
        const std::string id = flow->attempt().toStdString();
        const auto view = planner.attempt(id);
        if (!view.ok() || !view.value() || !view.value()->draft) return false;
        orch::DurableSessionConfig cfg;
        cfg.mode = ws::SessionMode::Guided;
        cfg.branch = "main";
        return adopt(planner, id, *view.value()->draft, cfg, sessions).ok();
    }
    bool noteRun() { return orch::SongSessionPlanner(svc()).noteRunStarted(flow->attempt().toStdString()).ok(); }
    void ended() {
        QTRY_VERIFY_WITH_TIMEOUT(!w->composerSession()->service()->isRunning(), 120000);
        settle();
    }
};

// Entries behind everything that is there about `subject`, and the id of one of them: a list that breaks off there still shows the rest.
void later(const QString& song, const std::string& subject, QString* id) {
    addNotes(song, subject, 60);
    *id = sql(song, QStringLiteral("SELECT id FROM events WHERE subject = '%1' ORDER BY seq DESC LIMIT 1 OFFSET 20").arg(QString::fromStdString(subject))).toString();
    QVERIFY(!id->isEmpty());
}

// The sentence of a refusal: its beginning, the message once, and its ending once.
bool saysWhole(const QString& said, const QString& before, const QString& after) {
    if (!said.startsWith(before + kPartRead) || !said.endsWith(after)) return false;
    const QString message = said.mid(before.size()).chopped(after.size());
    return message.count(kPartRead) == 1 && !message.contains(QStringLiteral("othing"));
}
#define SAYS_WHOLE(said, before, after) QVERIFY2(saysWhole(said, QStringLiteral(before), QStringLiteral(after)), qPrintable(said))

std::string fixture(const char* name) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/" + name, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// A song from one sentence, in the studio window.
struct Sentence {
    QTemporaryDir dir;
    QString song = dir.filePath("song.mgworkspace");
    std::unique_ptr<MainWindow> w;
    ProofEPanel* panel = nullptr;
    AiVerbPanel* verbs = nullptr;
    Sentence() {
        w = std::make_unique<MainWindow>(options(dir.path(), song));
        if (!w->document()->setComposition(mgtest::modeSong(), "seed")) return;
        QWidget* t = tab(*w, "ai_verbs");
        auto* host = qobject_cast<WorkspacePanelHost*>(t);
        if (!host && t) host = t->findChild<WorkspacePanelHost*>();
        if (host) (void)host->ensurePanel();
        verbs = t ? t->findChild<AiVerbPanel*>() : nullptr;
        if (verbs) panel = verbs->proofE();
    }
    ws::WorkspaceService& svc() { return *w->document()->workspaceService(); }
};

// Ends each request as "cancelled after it had left".
class Cancelled final : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Cancelled mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        VerbSendResult r;
        r.cancelled = r.requestLeft = true;
        return r;
    }
    void cancel() override {}
};
// Runs `after` when an answer has arrived, before the studio sees it.
class AfterEach final : public VerbTransport {
public:
    AfterEach(std::shared_ptr<VerbTransport> inner, std::function<void()> after) : inner_(std::move(inner)), after_(std::move(after)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest& r) override {
        auto out = inner_->send(r);
        after_();
        return out;
    }
    void cancel() override { inner_->cancel(); }

private:
    std::shared_ptr<VerbTransport> inner_;
    std::function<void()> after_;
};
std::shared_ptr<VerbTransport> through(std::shared_ptr<ai::ScriptedModelProvider> model) {
    return std::make_shared<ModelProviderVerbTransport>(std::move(model), QStringLiteral("Captured replies"), 1024);
}

// Answers every role, and holds the first request until `released`.
class HoldsTheFirst final : public ai::ModelProvider {
public:
    std::atomic<int> requests{0};
    std::atomic<bool> held{false}, released{false};
    std::string name() const override { return "mock-held"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (++requests == 1) {
            held = true;
            for (int i = 0; i < 12000 && !released; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        auto r = answer(R"({"commentary":"Checked the song."})");
        r.isMock = true;
        r.providerName = name();
        return r;
    }
};

// The command line over a song file, in this process.
struct Command {
    QTemporaryDir dir;
    QString song = dir.filePath("song.mgworkspace");
    Json said;
    bool ok = false;
    Command() {
        QDir().mkpath(song);
        auto store = ws::SqliteWorkspaceStore::open(database(song).toStdString());
        if (!store.ok() || !ws::WorkspaceService::create(*store.value(), "Command").ok()) return;
        store.value().reset();
        ok = run({"consent", "record", "--project", "p", "--scope", "mock", "--i-agree"}) == 0 &&
             run({"budget", "set", "--project", "p", "--session", "studio", "--max-requests", "10"}) == 0;
    }
    int run(std::vector<std::string> args) {
        studio::Host h;
        h.program = "test_mg5313_plans";
        h.openProject = [this](const std::string&, bool, bool) -> Result<studio::ProjectAccess> {
            auto store = ws::SqliteWorkspaceStore::open(database(song).toStdString());
            if (!store.ok()) return store.error();
            studio::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::move(store).take());
            return a;
        };
        args.insert(args.begin(), "studio");
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        const int code = studio::run(args, h, out, err, in);
        auto j = Json::parse(out.str());
        said = j.ok() ? j.value() : Json();
        return code;
    }
    std::string file(const char* name, const Json& j) const {
        const QString path = dir.filePath(QLatin1String(name));
        std::ofstream f(path.toStdString(), std::ios::binary);
        f << j.dump();
        return path.toStdString();
    }
    // `studio song create` up to the plan, for a brief of its own. `model`: the scripted one, or none.
    int create(int tempo, bool model) {
        Json brief = Json::object();
        brief["schema"] = "mg.composer.brief/1";
        brief["prompt"] = "A calm piece for piano and bass in A minor.";
        brief["tempo"] = tempo;
        Json plan = Json::object(), reply = Json::object(), replies = Json::object(), script = Json::object();
        plan["mgl"] = planText();
        reply["text"] = plan.dump();
        replies["format"] = "mg.authored_replies";
        replies["version"] = 1;
        replies["replies"] = Json::array();
        replies["replies"].push(reply);
        script["format"] = "mg.mock_script";
        script["version"] = 1;
        script["name"] = "plan";
        script["replies"] = replies;
        return run({"song", "create", "--project", "p", "--brief", file("brief.json", brief), "--provider", model ? "mock:" + file("plan.mock.json", script) : "offline",
                    "--until", "plan", "--seed", "5"});
    }
    QString booked() const { return kept(song).at(1) + "; " + kept(song).at(5); }  // plan requests and booked requests
};

}  // namespace

class TestMg5313Plans : public QObject {
    Q_OBJECT
private slots:
    // Ask for a plan: an earlier request may stand behind the point where the list breaks off (FR-002, FR-005).
    void planSendsNothing() {
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QCOMPARE(p.mock->calls(), 1);
        QString lost;
        setApart(p.song, QString::fromUtf8(orch::kLlmPlanRequestEvent), &lost);
        if (QTest::currentTestFailed()) return;
        const int before = p.entries(orch::kLlmPlanRequestEvent);
        Broken list(p.song, lost);
        QVERIFY(list.works());
        const bool sent = p.ask();
        QCOMPARE(p.mock->calls(), 1);
        QVERIFY(!sent);
        QCOMPARE(p.entries(orch::kLlmPlanRequestEvent), before);
        QCOMPARE(p.flow->statusText(), QStringLiteral("Nothing was sent: part of the song's records can't be read (%1).").arg(kCode));
        QVERIFY(list.putBack());
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));  // the person asks again
        QCOMPARE(p.mock->calls(), 2);
    }

    // Try a plan again: the retry that was already made stands behind that point (FR-002, FR-005).
    void retryPlanSendsNothing() {
        ai::StructuredResponse limited;
        limited.failure = ai::makeFailure(ai::FailureKind::RateLimited, "provider.rate_limited", "too many requests", 429, 0);
        Page p({limited, answer(planText()), answer(planText())});
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.flow->retryPlanStep(), qPrintable(p.flow->statusText()));
        p.flow->waitForIdle();
        settle();
        QCOMPARE(p.mock->calls(), 2);
        QString lost;
        setApart(p.song, QString::fromUtf8(orch::kLlmPlanRequestEvent), &lost);
        if (QTest::currentTestFailed()) return;
        Broken list(p.song, lost);
        QVERIFY(list.works());
        QVERIFY(p.flow->retryAvailable());  // the first request looks like the newest one
        const bool sent = p.flow->retryPlanStep();
        p.flow->waitForIdle();
        settle();
        QCOMPARE(p.mock->calls(), 2);
        QVERIFY(!sent);
        SAYS_WHOLE(p.flow->statusText(), "Nothing was sent: ", ")");
    }

    // The approval stands behind that point, so the plan looks open: it isn't approved a second time and nothing is started (FR-002).
    void approvedPlanIsNotApprovedAgain() {
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        QString lost;
        setApart(p.song, QString::fromUtf8(orch::kLlmPlanAdoptedEvent), &lost);
        if (QTest::currentTestFailed()) return;
        const QStringList before = kept(p.song);
        const int asked = p.mock->calls();
        p.close();
        p.open();
        Broken list(p.song, lost);  // after the opening, because a song that is damaged then is opened read-only
        QVERIFY(list.works());
        QVERIFY(p.flow->begin());
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        const bool approved = p.flow->approvePlan();
        p.ended();
        QCOMPARE(p.mock->calls(), asked);
        QVERIFY(!approved);
        QCOMPARE(kept(p.song), before);
        SAYS_WHOLE(p.flow->statusText(), "Not approved: ", ") (ws.store.part_read). Nothing was stored or sent; the plan is kept, approve it again.");
        QVERIFY(list.putBack());
        QCOMPARE(p.entries(orch::kLlmPlanAdoptedEvent), 1);
    }

    // The entry that the plan's generation has run stands behind that point, and the list breaks off just before Start is pressed (FR-002).
    void startedPlanIsNotStartedAgain() {
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        QVERIFY(p.noteRun());
        QString lost;
        setApart(p.song, QString::fromUtf8(orch::kLlmPlanRunEvent), &lost);
        if (QTest::currentTestFailed()) return;
        const QStringList before = kept(p.song);
        const int asked = p.mock->calls();
        Broken list(p.song, lost);
        QVERIFY(list.works());
        const bool started = p.flow->startGeneration();
        p.ended();
        QCOMPARE(p.mock->calls(), asked);
        QVERIFY(!started);
        QCOMPARE(kept(p.song), before);
        SAYS_WHOLE(p.flow->statusText(), "Not started: ", "). Nothing was sent.");
    }

    // The same song, opened while the list breaks off: the button isn't offered, and both places say why (FR-005).
    void startButtonNamesTheReason() {
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        QVERIFY(p.noteRun());
        QString lost;
        setApart(p.song, QString::fromUtf8(orch::kLlmPlanRunEvent), &lost);
        if (QTest::currentTestFailed()) return;
        p.close();
        Broken list(p.song, lost);
        QVERIFY(list.works());
        p.open();
        QVERIFY2(!p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
        const QString why = QStringLiteral("Start generation isn't offered: part of the song's records can't be read (%1), so nobody can tell whether this plan's generation "
                                           "has already run. Nothing was sent. Choose File > Compose with AI to look again.").arg(kCode);
        QVERIFY2(p.flow->statusText().contains(why), qPrintable(p.flow->statusText()));
        QCOMPARE(p.flow->planSectionsNote(), why);
    }

    // Looking asks the person nothing and doesn't use the connection, whatever can be read (FR-005).
    void looksBeforeItAsks_data() {
        QTest::addColumn<QString>("what");
        for (const char* row : {"the window looks again", "Approve of an approved plan", "Start of a plan that has run"}) QTest::newRow(row) << QString::fromLatin1(row);
    }
    void looksBeforeItAsks() {
        QFETCH(QString, what);
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        if (what.startsWith("Start")) QVERIFY(p.noteRun());
        QString lost;
        later(p.song, p.songId(), &lost);
        if (QTest::currentTestFailed()) return;
        const int connections = p.connections, asked = p.mock->calls();
        Broken list(p.song, lost);
        QVERIFY(list.works());
        Watch questions;
        if (what.startsWith("Approve")) QVERIFY(!p.flow->approvePlan());
        else if (what.startsWith("Start")) QVERIFY(!p.flow->startGeneration());
        else
            for (int i = 0; i < 5; ++i) QVERIFY(p.flow->begin());
        QTest::qWait(100);
        QCOMPARE(questions.asked, QStringList());
        QCOMPARE(p.connections, connections);
        QCOMPARE(p.mock->calls(), asked);
        if (what.startsWith("Approve")) QVERIFY2(p.flow->statusText().startsWith("This plan is already approved."), qPrintable(p.flow->statusText()));
        if (what.startsWith("Start")) QVERIFY2(p.flow->statusText().contains("has already run"), qPrintable(p.flow->statusText()));
    }

    // The same look with the studio's own connection to Claude, for which the consent was taken back (FR-005).
    void ownConnectionIsNotAsked() {
        mgtest::StudioWindow s;
        s.requests.answer = planText();
        mgtest::Start how;
        how.paidAddress = true;  // never reached, the MOCK answers
        s.open(how);
        if (QTest::currentTestFailed()) return;
        const QString song = QFileInfo(s.database()).absolutePath();
        AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
        s.w->composeWithAi();
        settle();
        composer::SongBrief b;
        b.prompt = "A warm evening song.";
        qobject_cast<BriefPanel*>(tab(*s.w, "brief"))->setBrief(b);
        QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
        flow->waitForIdle();
        settle();
        QCOMPARE(s.requests.count(), 1);
        s.w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
        QVERIFY(!flow->approvePlan());
        s.w->document()->saveTracker()->clearFailure();
        settle();
        QString lost;
        later(song, s.w->document()->workspaceService()->info().id.str(), &lost);
        if (QTest::currentTestFailed()) return;
        int prompts = 0;
        s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
            ++prompts;
            return qt::ConsentScope::None;
        });
        (void)s.w->consentStore().revokeAll();
        Broken list(song, lost);
        QVERIFY(list.works());
        Watch questions;
        for (int i = 0; i < 5; ++i) QVERIFY(flow->begin());
        QTest::qWait(100);
        QCOMPARE(questions.asked, QStringList());
        QCOMPARE(prompts, 0);
        QCOMPARE(s.requests.count(), 1);
        QCOMPARE(s.songRecord().size(), std::size_t(1));
    }

    // A song from one sentence: an earlier request of the song or of this run stands behind that point (FR-002, FR-005).
    void sentenceSongSendsNothing_data() {
        QTest::addColumn<bool>("nextStep");
        QTest::newRow("a new run") << false;
        QTest::newRow("the next step") << true;
    }
    void sentenceSongSendsNothing() {
        QFETCH(bool, nextStep);
        Sentence s;
        QVERIFY(s.panel);
        auto model = scripted({answer(fixture("brief_funk.json")), answer(fixture("write_funk_clean.txt"))});
        const auto transport = through(model);
        s.panel->setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
        if (nextStep) s.verbs->setTransport(transport);
        else s.verbs->setTransport(std::make_shared<Cancelled>());
        QVERIFY2(s.panel->prepareAiBrief(), qPrintable(s.panel->statusText()));
        QCOMPARE(s.panel->confirmSend(), nextStep);
        if (!nextStep) {
            QCOMPARE(orch::sentence::openSongSends(s.svc()).value().size(), std::size_t(1));  // the person hasn't closed it
            s.verbs->setTransport(transport);
        }
        QString lost;
        setApart(s.song, QString::fromUtf8(orch::chartpatch::kRepairSentEvent), &lost);
        if (QTest::currentTestFailed()) return;
        const int asked = model->calls();
        Broken list(s.song, lost);
        QVERIFY(list.works());
        const bool sent = (nextStep ? s.panel->write() : s.panel->prepareAiBrief()) && s.panel->confirmSend();
        QCOMPARE(model->calls(), asked);
        QVERIFY(!sent);
        if (nextStep) SAYS_WHOLE(s.panel->statusText(), "Write refused (ws.store.part_read): ", "). Nothing more was sent");
        else SAYS_WHOLE(s.panel->statusText(), "Could not start the run (ws.store.part_read): ", "). Nothing was sent");
    }

    // The written song has errors, and the list breaks off before the request that would correct it (FR-002, FR-005, FR-013).
    void repairLineNamesTheReason() {
        Sentence s;
        QVERIFY(s.panel);
        auto model = scripted({answer(fixture("write_industrial_error.txt")), answer(fixture("repair_industrial.txt"))});
        std::unique_ptr<Broken> list;
        s.verbs->setTransport(std::make_shared<AfterEach>(through(model), [&] {
            if (list) return;
            QString lost;
            setApart(s.song, QString::fromUtf8(orch::chartpatch::kRepairSentEvent), &lost);
            if (!QTest::currentTestFailed()) list = std::make_unique<Broken>(s.song, lost);
        }));
        s.panel->setRepairConfirm([](const QString&) { return true; });
        s.panel->setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
        QVERIFY2(s.panel->localBrief() && s.panel->write(), qPrintable(s.panel->statusText()));
        (void)s.panel->confirmSend();
        QVERIFY(list && list->works());
        QCOMPARE(model->calls(), 1);
        const QString said = s.panel->resultText();
        QVERIFY2(said.contains(QStringLiteral("Repair: refused, because ") + kPartRead), qPrintable(said + s.panel->statusText()));
        QVERIFY2(said.contains(QStringLiteral("). The repair request was not sent.")), qPrintable(said));
        QVERIFY(s.panel->run() && s.panel->run()->songOnDraft);  // the paid answer is kept
    }

    // The person can still close a request without an answer (FR-014).
    void aSendCanBeClosed() {
        Sentence s;
        QVERIFY(s.panel);
        s.verbs->setTransport(std::make_shared<Cancelled>());
        s.panel->setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
        QVERIFY2(s.panel->prepareAiBrief(), qPrintable(s.panel->statusText()));
        QVERIFY(!s.panel->confirmSend());
        const QString branch = sql(s.song, QStringLiteral("SELECT subject FROM events WHERE kind = '%1'").arg(QLatin1String(orch::chartpatch::kRepairSentEvent))).toString();
        QString lost;
        later(s.song, branch.toStdString(), &lost);
        if (QTest::currentTestFailed()) return;
        Broken list(s.song, lost);
        QVERIFY(list.works());
        QVERIFY2(s.panel->closeOpenSends(), qPrintable(s.panel->statusText()));
        QVERIFY(list.putBack());
        QVERIFY(orch::sentence::openSongSends(s.svc()).value().empty());
    }

    // `studio song create` for a second brief: the reason, once, with the ending of the command (FR-002, FR-005).
    void cliNamesTheReason() {
        Command c;
        QVERIFY2(c.ok, c.said.dump().c_str());
        QVERIFY2(c.create(84, true) == 0, c.said.dump().c_str());
        QString lost;
        setApart(c.song, QString::fromUtf8(orch::kLlmPlanRequestEvent), &lost);
        if (QTest::currentTestFailed()) return;
        const QString before = c.booked();
        Broken list(c.song, lost);
        QVERIFY(list.works());
        const int exit = c.create(96, true);
        QCOMPARE(c.booked(), before);
        QCOMPARE(exit, 3);
        QCOMPARE(QString::fromStdString(c.said["error"]["code"].asString()), kCode);
        SAYS_WHOLE(QString::fromStdString(c.said["error"]["message"].asString()), "", "); nothing was sent");
    }

    // Resume of a run that is paused in this window: it stays paused, and Resume works when the list can be read again (FR-002, FR-005).
    void pausedRunStaysPaused() {
        Page p;
        orch::SessionService sessions(p.svc().store());
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main", mgtest::modePlan());
        QVERIFY(sid.ok());
        QVERIFY(orch::GuidedMode(p.svc(), sessions).decidePlan(sid.value(), orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
        auto held = std::make_shared<HoldsTheFirst>();
        const auto release = qScopeGuard([&] { held->released = true; });
        ComposerSessionService* run = p.w->composerSession()->service();
        ComposerSessionService::StartParams params;
        params.useProvider = true;
        params.useTools = false;
        params.providerCalls = 32;
        params.roles = orch::aiSongSessionRoles();
        run->setDurableLoopSession(sid.value());
        QVERIFY2(run->startFromPlanText(QStringLiteral("MGL 1\nCOMPOSITION \"Pause fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
                                                       "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
                                                       "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"),
                                        params, held),
                 qPrintable(run->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(held->held.load(), 60000);
        auto* tabs = composerTabs(*p.w);
        p.w->findChild<QDockWidget*>("dockComposer")->show();
        tabs->setCurrentWidget(tab(*p.w, "run_controls"));
        QTRY_VERIFY(p.w->findChild<SessionControlsBar*>());
        auto* bar = p.w->findChild<SessionControlsBar*>();
        QVERIFY2(bar->pause(), qPrintable(bar->statusText()));
        held->released = true;
        QTRY_VERIFY2_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), qPrintable(bar->statusText()), 30000);
        QCOMPARE(held->requests.load(), 1);
        QString lost;
        later(p.song, sid.value().str(), &lost);
        if (QTest::currentTestFailed()) return;
        Broken list(p.song, lost);
        QVERIFY(list.works());
        const bool resumed = bar->resume();
        QTest::qWait(1500);  // longer than the run waits between two looks at the song file
        QCOMPARE(held->requests.load(), 1);
        QVERIFY(!resumed);
        QVERIFY(run->isRunning());
        SAYS_WHOLE(bar->statusText(), "Not done: ", "). The run stays paused. Nothing more was sent.");
        QVERIFY(list.putBack());
        QVERIFY2(bar->resume(), qPrintable(bar->statusText()));
        p.ended();
        QVERIFY(held->requests.load() > 1);
    }

    // Work without a model goes on while the list breaks off (FR-009).
    void offlineWorkGoesOn_data() {
        QTest::addColumn<QString>("what");
        for (const char* row : {"an offline plan", "an offline plan while a model is connected", "its button and Start", "a model's plan without a connection", "studio song create"})
            QTest::newRow(row) << QString::fromLatin1(row);
    }
    void offlineWorkGoesOn() {
        QFETCH(QString, what);
        if (what.startsWith("studio")) {
            Command c;
            QVERIFY2(c.ok, c.said.dump().c_str());
            QVERIFY2(c.create(84, false) == 0, c.said.dump().c_str());
            QString lost;
            later(c.song, sql(c.song, QStringLiteral("SELECT subject FROM events WHERE kind LIKE 'plan.llm.%' LIMIT 1")).toString().toStdString(), &lost);
            if (QTest::currentTestFailed()) return;
            Broken list(c.song, lost);
            QVERIFY(list.works());
            // As before MG-5313: the new plan is stored behind the point where the list breaks off, so the command doesn't find it again.
            QVERIFY(c.create(96, false) != 0);
            QCOMPARE(QString::fromStdString(c.said["error"]["code"].asString()), QStringLiteral("studio.song.record"));
            QVERIFY(list.putBack());
            QVERIFY2(c.create(72, false) == 0, c.said.dump().c_str());
            return;
        }
        const bool offlinePlan = !what.startsWith("a model's");
        Page p;
        p.connected = !offlinePlan;
        QCOMPARE(p.ask(), !offlinePlan);
        if (offlinePlan) {
            p.flow->noteFallbackShown();
            QVERIFY2(p.flow->continueOffline(), qPrintable(p.flow->statusText()));
        }
        QCOMPARE(p.flow->step(), composer::AiFlowStep::Review);
        const bool start = what.startsWith("its button");
        if (start) QVERIFY(p.adoptOnly());
        QString lost;
        later(p.song, p.songId(), &lost);
        if (QTest::currentTestFailed()) return;
        const int asked = p.mock->calls();
        std::unique_ptr<Broken> list;
        if (start) {
            p.close();
            p.connected = true;
            p.open();
            list = std::make_unique<Broken>(p.song, lost);
            QVERIFY(p.flow->begin());
            QVERIFY2(p.flow->canStartGeneration(), qPrintable(p.flow->statusText()));
            p.flow->setStartAgainPrompter([](const QString& q) { return q.contains("does not say which roles"); });  // MG-3985: this approval names none
        } else {
            list = std::make_unique<Broken>(p.song, lost);
            p.connected = what.contains("is connected");
        }
        QVERIFY(list->works());
        if (!start) {
            // As before MG-5313: an approval reads back the plan that it has just stored at the end of the list, so it fails there and stores
            // nothing. It isn't refused for the reason of this feature, and it works when the list can be read again.
            const QStringList before = kept(p.song);
            QVERIFY(!p.flow->approvePlan());
            QVERIFY2(!p.flow->statusText().contains(kCode), qPrintable(p.flow->statusText()));
            QVERIFY2(p.flow->statusText().contains(QStringLiteral("Nothing was stored or sent; the plan is kept")), qPrintable(p.flow->statusText()));
            QCOMPARE(kept(p.song), before);
            QVERIFY(list->putBack());
        }
        QVERIFY2(start ? p.flow->startGeneration() : p.flow->approvePlan(), qPrintable(p.flow->statusText()));
        p.ended();
        QCOMPARE(p.mock->calls(), asked);
        QCOMPARE(p.w->composerSession()->service()->coordinator()->status(), orch::SessionStatus::Completed);
    }

    // Ruling 635 (MG-4303 FR-017): the song's own events break off and the person hasn't opened it. A person's new branch is made and holds a mark
    // that closes the song, also when the list can be read again; an assistant gets no branch, and nothing of the refused one is left.
    void newBranchOfAClosedSong() {
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        QDir().mkpath(song);
        const auto inSong = [&](const std::function<void(ws::WorkspaceService&, ws::WorkspaceStore&)>& then, bool create = false) {
            auto store = ws::SqliteWorkspaceStore::open(database(song).toStdString());
            QVERIFY(store.ok());
            auto made = create ? ws::WorkspaceService::create(*store.value(), "Closed") : ws::WorkspaceService::open(*store.value());
            QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
            then(made.value(), *store.value());
        };
        const auto closed = [](ws::WorkspaceService& svc, ws::WorkspaceStore& store) {
            auto rd = store.read();
            return rd.ok() && ws::presentPrivateMarks(*rd.value(), svc.info().id).marks.state == PrivateState::Unreadable;
        };
        std::string id;
        inSong([&](ws::WorkspaceService& svc, ws::WorkspaceStore&) { id = svc.info().id.str(); }, true);
        if (QTest::currentTestFailed()) return;
        addNotes(song, id, 60, "album.opinion");
        if (QTest::currentTestFailed()) return;
        inSong([&](ws::WorkspaceService& svc, ws::WorkspaceStore& store) { QVERIFY(!closed(svc, store)); });
        if (QTest::currentTestFailed()) return;
        Broken list(song, sql(song, QStringLiteral("SELECT id FROM events WHERE subject = '%1' ORDER BY seq DESC LIMIT 1 OFFSET 20").arg(QString::fromStdString(id))).toString());
        QVERIFY(list.works());
        inSong([&](ws::WorkspaceService& svc, ws::WorkspaceStore&) {
            QVERIFY(!svc.createBranch("helper", ws::BranchKind::Draft, "main", ws::Actor::agent("writer")).ok());
            const auto mine = svc.createBranch("mine", ws::BranchKind::Draft, "main", ws::Actor::user());
            QVERIFY2(mine.ok(), mine.ok() ? "" : mine.error().message.c_str());
        });
        if (QTest::currentTestFailed()) return;
        QVERIFY(list.putBack());
        inSong([&](ws::WorkspaceService& svc, ws::WorkspaceStore& store) {
            QCOMPARE(svc.branches().value().size(), std::size_t(2));
            QCOMPARE(privateMarksOf(svc.snapshot("mine").value().envelope.score).state, PrivateState::Unreadable);
            QVERIFY(closed(svc, store));
        });
    }

    // Opening, editing, saving and Undo work while the list breaks off (FR-008).
    void songStaysUsable() {
        Page p;
        QVERIFY2(p.ask(), qPrintable(p.flow->statusText()));
        QVERIFY2(p.approveWithoutARun(), qPrintable(p.flow->statusText()));
        QString lost;
        later(p.song, p.songId(), &lost);
        if (QTest::currentTestFailed()) return;
        Broken list(p.song, lost);
        QVERIFY(list.works());
        StudioDocument* doc = p.w->document();
        QVERIFY(!doc->workspaceReadOnly());
        QVERIFY(!doc->comp().tracks.empty() && !doc->comp().tracks[0].notes.empty());
        const int pitch = doc->comp().tracks[0].notes[0].pitch;
        QVERIFY(doc->apply(QStringLiteral("edit"), [](Composition& c) {
            c.tracks[0].notes[0].pitch += 1;
            return okStatus();
        }));
        QString why;
        QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
        QCOMPARE(p.svc().snapshot("main").value().envelope.score.tracks[0].notes[0].pitch, pitch + 1);
        QVERIFY(doc->canUndo());
        doc->undo();
        QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
        QCOMPARE(p.svc().snapshot("main").value().envelope.score.tracks[0].notes[0].pitch, pitch);
        const Status exported = p.w->exportBundleTo(p.dir.path(), QStringLiteral("bundle"));
        QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
        p.close();
        p.open();
        QCOMPARE(p.w->document()->comp().tracks[0].notes[0].pitch, pitch);
    }
};

MG_QTEST_MAIN(test_mg5313_plans, TestMg5313Plans)
#include "test_mg5313_plans.moc"
