// MG-4353 (specs/4353-mg-4353-revoke-means-all): the person takes consents back in the window. "Revoke all" and "Revoke consent"
// of the Provider studio and "Withdraw consent" of the Claude Code settings are pressed; what each says, and what each way does
// at its next send. One named test per slot, backlog.mg_4353.* in tests/qt/CMakeLists.txt.
// Every AI here is a scripted MOCK behind the real chain, a stand-in server on 127.0.0.1 or the planted stand-in of Claude Code;
// the key is invented and built at run time. No provider is contacted and the real Claude Code never starts.
#include "mg_test_main.h"

#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <thread>
#include <vector>

#include "../support/held_file.h"
#include "../support/mock_http_server.h"
#include "../support/make_song_folder.h"
#include "../support/old_consents.h"
#include "accessible_naming.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/workspace/batch_store.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/consent_withdrawals.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "panels.h"
#include "provider_studio.h"
#include "withdrawal_message.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::test::cli;
using mgtest::MockHttpServer;
namespace ar = mg::ai::apiroute;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
using qt::ConsentScope;

namespace {

const QString kModel = QStringLiteral("claude-test-model");
const QString kOtherModel = QStringLiteral("claude-test-model-2");
const QString kAllTaken =
    QStringLiteral("All consents were taken back: AI providers, AI verbs, Claude Code and approved song batches. The next request asks again.");
const QString kNoneThere = QStringLiteral("There was no consent to take back.");
const QString kStopped = QStringLiteral("A running request in this window was stopped. It may be charged, and it is not sent again. A request already on "
                                        "its way in another MidiGenesis program is not stopped; it is the last one that program sends without a new yes.");
const QString kClaudeCodeTaken = QStringLiteral("Claude Code consent withdrawn for every project. The next send asks again.");
QString oneTaken(const QString& provider, const QString& model) {
    return QStringLiteral("The consent for %1 (model '%2') was taken back, also for the AI verbs with this model. The next request asks again.")
        .arg(provider, model);
}
QString inventedKey() { return QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5); }  // built at run time, never real

class MemoryStore : public qt::CredentialStore {  // never the machine's credential store
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& v) override { return items[t] = v, true; }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

// The scripted MOCK of Claude: it counts what reaches it; `hold`: the answer waits until the request is stopped.
class ScriptedClaude : public ai::ModelProvider {
public:
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++calls;
        for (int i = 0; i < 2000 && hold && !stopped; ++i) QThread::msleep(10);
        ai::StructuredResponse out;
        out.isMock = true;
        if (stopped) {
            out.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled");
            return out;
        }
        out.ok = true;
        out.model = r.model;
        out.text = "CHART (mock)";
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.reported = true;
        out.usage.inputTokens = 100;
        out.usage.outputTokens = 100;
        return out;
    }
    void cancel() override {
        ++cancels;
        stopped = true;
    }
    void resetCancel() override { stopped = false; }
    std::atomic<int> calls{0}, cancels{0};
    std::atomic<bool> hold{false}, stopped{false};
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ScriptedClaude> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }
    void resetCancel() override { p_->resetCancel(); }

private:
    std::shared_ptr<ScriptedClaude> p_;
};

ai::StructuredRequest smallRequest() {
    ai::StructuredRequest r;
    r.model = kModel.toStdString();
    r.content = ai::SongContent::noSong();
    r.system = "a test";
    r.turns = {{"user", "a funk song at 100 BPM", {}, {}}};
    r.maxTokens = 200;
    return r;
}
orch::ContextProviderCall partCall() {
    orch::ContextProviderCall c;
    c.content = ai::SongContent::noSong();
    c.action = "revise";
    c.role = "melody";
    c.payload = R"({"schema":"test"})";
    return c;
}
int linesIn(const QString& path) { return static_cast<int>(readAll(path).count('\n')); }

// A song batch over a planted Claude Code route, approved in the window's consent place.
const std::string kProgramSum(64, 'e');
struct SongBatch {
    fs::path run, store;
    fac::Arm arm;
    std::vector<fac::Cell> cells;
    std::string plan, code, message;
    int sent = 0;
    std::int64_t clock = 1800000000;
    std::function<void()> afterSend;

    SongBatch(const QString& consentStore, const QString& folder) : run(folder.toStdWString()), store(consentStore.toStdWString()) {
        arm = fac::parseArm(Json::parse(R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,)J"
                                        R"J("pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J").value(), run.parent_path()).value();
        for (int i = 1; i <= 3; ++i) cells.push_back(fac::Cell{i, "Song " + std::to_string(i), "a funk song", i});
        if (const auto planned = go(true); planned.ok()) plan = planned.value().planSha256;
    }
    Status approve() { return plan.empty() ? Status::fail("test", "no plan") : fac::writeConsent(run, plan, clock, kProgramSum, store); }
    bool approvalStands() const {
        return fac::consentTakenBack(readJson(QString::fromStdWString((run / "consent.json").wstring())), run, store).empty();
    }
    struct Planted : fac::Route {
        SongBatch& b;
        explicit Planted(SongBatch& batch) : b(batch) {}
        std::string name() const override { return "cli"; }
        bool isMock() const override { return true; }
        bool usesSubscriptionGuard() const override { return true; }
        Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
        std::unique_ptr<fac::RouteSender> makeSender() override {
            struct Sender : fac::RouteSender {
                SongBatch& b;
                explicit Sender(SongBatch& batch) : b(batch) {}
                fac::SendOutcome send(const ai::StructuredRequest&, const fs::path&) override {
                    ++b.sent;
                    if (b.afterSend) b.afterSend();
                    fac::SendOutcome o;
                    o.response.ok = true;
                    o.response.text = "x";
                    return o;
                }
            };
            return std::make_unique<Sender>(b);
        }
    };
    Result<fac::RunResult> go(bool dry = false) {
        fac::RunOptions o;
        o.dryRun = dry;
        o.runDir = run;
        o.programSha256 = kProgramSum;
        o.consentStore = store;
        o.jobs = 1;
        o.clock = [this] { return clock += 5; };
        o.usage = [this]() -> std::optional<ai::UsageReading> { return ai::UsageReading{10, 10, clock, "reader"}; };
        return fac::runFactory(arm, cells, "pool-sha",
                               [this](const fac::Arm&, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
                                   return std::unique_ptr<fac::Route>(new Planted(*this));
                               },
                               o);
    }
    void start() {
        const auto r = go();
        code = r.ok() ? r.value().code : r.error().code;
        message = r.ok() ? r.value().message : r.error().message;
    }
};

// The studio with Claude connected, and a person who answers the questions as `yes` and `songYes` say.
struct Studio {
    QTemporaryDir d;
    std::shared_ptr<ScriptedClaude> claude = std::make_shared<ScriptedClaude>();
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;
    ws::MemoryWorkspaceStore songs;
    std::optional<ws::WorkspaceService> svc;
    std::unique_ptr<AiVerbPanel> panel;
    std::shared_ptr<qt::CliStudioRoute> claudeCode;
    ConsentScope yes = ConsentScope::Persistent;
    bool songYes = true;
    int asked = 0, songAsked = 0;

    ~Studio() { closeWindow(); }
    QString file(const char* name) const { return d.filePath(QString::fromLatin1(name)); }
    QString consentFile() const { return file("consent-store.json"); }

    bool open(int maxRequests = 0) {
        {
            QSettings s(file("settings.ini"), QSettings::IniFormat);
            qt::ProviderSettings p;
            p.provider = qt::ProviderChoice::Claude;
            p.claudeModel = kModel;
            p.limits.maxOutputTokens = 1000;
            qt::saveProviderSettings(s, p);
            qt::NetworkSettings n;
            n.mode = qt::NetworkMode::ApprovedRemote;
            n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
            qt::saveNetworkSettings(s, n);
            qt::StudioProviderPrefs prices;
            prices.priceModel = kModel;
            prices.inputPerMTok = 10.0;
            prices.outputPerMTok = 50.0;
            prices.cacheWritePerMTok = 12.5;
            prices.cacheReadPerMTok = 1.0;
            prices.budgetMaxCost = 5.0;
            prices.budgetMaxRequests = maxRequests;
            qt::saveStudioProviderPrefs(s, prices);
            s.sync();
        }
        auto keys = std::make_shared<MemoryStore>();
        keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = inventedKey();
        MainWindow::Options o;
        o.settingsFile = file("settings.ini");
        o.journalPath = file("recovery.mgj");
        o.libraryPath = file("library.sqlite");
        o.extensionDir = file("extensions");
        o.workspaceDir = file("revoke.mgworkspace");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = keys;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        conn = findStudioAiConnection(w.get());
        if (!conn || !w->providerStudio() || !w->models()) return false;
        w->providerFactory().setAdapterBuilder(
            [c = claude](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(c); });
        const auto person = [this](const qt::ConsentRequest&) {
            ++asked;
            return yes;
        };
        w->setConsentPrompter(person);
        w->providerStudio()->setConsentPrompter(person);
        conn->setVerbApiConsentRunner([this](const ar::Preview&, const QString&) {
            ++songAsked;
            return songYes;
        });
        if (!svc) svc.emplace(ws::WorkspaceService::create(songs, "revoke").take());
        return true;
    }
    void closeWindow() {
        panel.reset();
        claudeCode.reset();
        conn = nullptr;
        if (w) w->close();
        w.reset();
    }
    // The program is closed and started again: only what is stored is left.
    bool restart() {
        closeWindow();
        ws::ConsentWithdrawals::forgetAllForTest();
        return open();
    }

    // Claude Code chosen in the AI settings, with the stand-in.
    bool connectClaudeCode(const char* mode = "replay", const char* fixtureName = "success.jsonl") {
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        claudeCode = wiring ? wiring->cliRoute() : nullptr;
        if (!claudeCode || !claudeCode->choose(true).ok()) return false;
        auto s = claudeCode->state().settings;
        s.model = "claude-opus-5-5";
        if (!claudeCode->setSettings(s).ok()) return false;
        qt::CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", file("rec.json").toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", mode},                             {"FAKE_CLAUDE_COUNT", file("starts.txt").toStdString()},
                      {"FAKE_CLAUDE_REPLAYED", file("replayed.txt").toStdString()}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 60000;
        claudeCode->setProgram(p);
        return true;
    }
    Result<qt::CliSendPreview> claudeCodePreview() {
        return claudeCode->prepare("proj-1", file("project"), "ask", std::string(), "make the chorus brighter", ai::SongContent::noSong());
    }
    ai::UsageReading usage() const { return {40, 30, QDateTime::currentSecsSinceEpoch(), "entered"}; }
    bool claudeCodeAsksAgain() {  // the send is refused before any program starts
        const int before = linesIn(file("starts.txt"));
        const auto p = claudeCodePreview();
        if (!p.ok() || claudeCode->hasConsent("proj-1")) return false;
        const auto out = claudeCode->send(p.value(), usage());
        return out.decision.code == "consent.required" && !out.started && linesIn(file("starts.txt")) == before;
    }

    // ---- the three ways over the Claude API that keep a connection ----
    bool prepareVerb() {
        if (!conn->buildVerbApiRoute().isEmpty()) return false;
        const auto t = currentVerbTransport();
        if (!t || !t->label().startsWith(QStringLiteral("Claude API"))) return false;
        panel = std::make_unique<AiVerbPanel>(*svc, "main");
        panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
        panel->setTransport(t);
        panel->setVerb(ai::verbs::Verb::Create);
        panel->setSentence("a funk song at 100 BPM");
        return panel->prepare();
    }
    void pressSend(AiVerbPanel& p) {
        (void)p.confirmSend();
        (void)QTest::qWaitFor([&p] { return !p.busy(); }, 20000);
    }
    // One request as the person makes it. True: it reached Claude.
    bool send(const QString& way) {
        const int before = claude->calls;
        if (way == "verbs") {
            if (prepareVerb()) pressSend(*panel);
        } else if (way == "compose") {
            if (const auto c = conn->songConnection(); c.provider) (void)c.provider->send(smallRequest());
        } else {
            orch::ContextProviderCall call = partCall();  // MG-4844: for the model that the window names, as its action window does
            const auto named = conn->peek(qt::ProviderEntryPoint::StudioComposeClaude);
            call.providerProfile = named.profileId.toStdString();
            call.model = named.model.toStdString();
            (void)conn->contextReply(call);
        }
        return claude->calls == before + 1;
    }
    // The provider's consent, the song's for the AI verbs, Claude Code's: each with a yes that is stored.
    bool allowAll() { return send("verbs") && connectClaudeCode() && claudeCode->recordConsent("proj-1").ok() && claudeCode->hasConsent("proj-1"); }

    ConsentScope consentFor(const QString& model) const {
        auto s = conn->providerSettings();
        s.claudeModel = model;
        return w->consentStore().grantFor(qt::consentRequestFor(s));
    }
    QPushButton* button(const char* name) const { return w->providerStudio()->findChild<QPushButton*>(QString::fromLatin1(name)); }
    QLabel* line() const { return w->providerStudio()->findChild<QLabel*>(QStringLiteral("studioRevoked")); }
    // Presses one of the three buttons; gives what the window says.
    QString press(const QString& which) {
        if (which == "claude code") {
            CliRouteSettingsPanel settings(claudeCode);
            settings.findChild<QPushButton*>(QStringLiteral("cliRouteWithdraw"))->click();
            return settings.findChild<QLabel*>(QStringLiteral("cliRouteStatus"))->text();
        }
        button(which == "all" ? "studioRevokeAll" : "studioRevoke")->click();
        return line()->text();
    }
    void says(ConsentScope provider, bool song) {
        yes = provider;
        songYes = song;
        asked = songAsked = 0;
    }
};

bool writeFile(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}

// The batch part of the Provider studio against a stand-in server on 127.0.0.1, with one batch that is still open there.
struct OpenBatch {
    QTemporaryDir d;
    MockHttpServer server;
    std::unique_ptr<MainWindow> w;
    ProviderStudio* studio = nullptr;
    ConsentScope yes = ConsentScope::Session;
    int asked = 0;

    explicit OpenBatch(bool folder = true) {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg4353-memory";
        w = std::make_unique<MainWindow>(o);
        const QString song = d.filePath("song.mgworkspace");
        if (folder && !(mgtest::newSongFolder(song, QStringLiteral("Song")) && w->openSongWorkspace(song, QStringLiteral("Song")).ok())) qFatal("no song folder");  // MG-4707, ruling 369
        studio = w->providerStudio();
        studio->setConsentPrompter([this](const qt::ConsentRequest&) {
            ++asked;
            return yes;
        });
        studio->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
    }
    QString address() const { return QString("http://127.0.0.1:%1").arg(server.port()); }
    QPushButton* button(const char* name) { return studio->findChild<QPushButton*>(name); }
    QString press(const char* name) {
        button(name)->click();
        return studio->findChild<QLabel*>("studioBatchNote")->text();
    }
    static QByteArray reply() {
        return R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":1000,"output_tokens":100}})";
    }
    void ready() {
        auto* m = w->models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(address());
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("test-key-not-real-0000-revoke"));
        QVERIFY(studio->setPrices("test-model", "3", "15", "USD"));
    }
    void send() {
        ready();
        auto* m = w->models();
        server.body = reply();
        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Done);
        m->setBatchOptIn(true);
        studio->refresh();
        server.body = R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"in_progress","results_url":null})";
        (void)press("studioBatchOffer");
        const QString sent = press("studioBatchSend");
        QVERIFY2(sent.contains("Sent once"), qPrintable(sent));
        QVERIFY(button("studioBatchCollect")->isEnabled() && button("studioBatchStop")->isEnabled());
        asked = 0;
    }
    // A batch that an earlier program sent, while the open song has no folder: a guard, no way of a person, who opens the batch's own song.
    // MG-4707, rulings 369 and 513: the folder rule holds a new request, never Collect or Stop. Asked once here (it isn't finished yet), which gives the consent that is revoked.
    void sentBefore() {
        ready();
        ai::BatchRecord r;
        r.key = std::string(32, 'd');
        r.created = "2026-12-21T10:00:00Z";
        r.state = ai::BatchState::Submitted;
        r.batchId = "msgbatch_W1";
        r.destination = address().toStdString();
        r.model = "test-model";
        ai::BatchRequestRecord q;
        q.name = "status-check";
        q.fingerprint = std::string(64, 'a');
        q.inputTokens = 200;
        q.outputTokens = 8;
        q.cost = q.uncached = {true, 0.00072, "USD", {}};
        r.requests = {q};
        const QString other = d.filePath("other.mgworkspace");
        QVERIFY(ws::BatchStore(std::filesystem::path(other.toStdU16String()), true).add(r).ok());
        studio->setSongFolder(other, false);
        studio->setSongFolder({}, false);
        QVERIFY(w->document()->workspaceFolder().isEmpty());
        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Failed);
        QCOMPARE(int(server.connections), 0);
        server.body = R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"in_progress","results_url":null})";
        const QString said = press("studioBatchCollect");
        QVERIFY2(said.contains("is still open"), qPrintable(said));
        QCOMPARE(asked, 1);
        asked = 0;
    }
    void answersAreThere() {
        const MockHttpServer::Reply ended{200, "OK",
                                          R"({"id":"msgbatch_W1","type":"message_batch","processing_status":"ended","results_url":")" + address().toUtf8() +
                                              R"(/v1/messages/batches/msgbatch_W1/results"})",
                                          {}};
        const MockHttpServer::Reply result{200, "OK", R"({"custom_id":"status-check","result":{"type":"succeeded","message":)" + reply() + "}}\n", {}};
        server.script = {ended, result};
    }
};

}  // namespace

class TestMg4353Revoke : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init() { ws::ConsentWithdrawals::forgetAllForTest(); }
    void revokeAllMeansAll();
    void revokeOneTakesWhatBuildsOnIt();
    void revokeLocalServerNamesNoVerbs();
    void runningRequestsStop_data();
    void runningRequestsStop();
    void planningJobStops();
    void songBatchStops();
    void notStoredIsSaid_data();
    void notStoredIsSaid();
    void oldEntryStaysIsSaid();
    void manyOldEntries_data();
    void manyOldEntries();
    void heldFileDelaysNothing_data();
    void heldFileDelaysNothing();
    void newYesWorks_data();
    void newYesWorks();
    void countsGoOn_data();
    void countsGoOn();
    void openBatchStaysReachable_data();
    void openBatchStaysReachable();
};

// US1, FR-001, FR-003, SC-001: one consent of each kind; one press while the network is Offline; every way asks or refuses, in the
// window and after a restart, and nothing is sent.
void TestMg4353Revoke::revokeAllMeansAll() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.allowAll());
    SongBatch batch(st.consentFile(), st.file("batch"));
    QVERIFY(batch.approve().ok());
    QVERIFY(st.consentFor(kModel) == ConsentScope::Persistent && st.conn->verbsHaveConsent({}) && batch.approvalStands());

    st.w->models()->setNetworkMode(qt::NetworkMode::Offline);
    QVERIFY(st.button("studioRevokeAll")->isEnabled());
    QCOMPARE(st.press("all"), kAllTaken);
    QVERIFY(!st.line()->isHidden());
    QCOMPARE(spokenName(st.line()), kAllTaken);  // a screen reader reads the text, and only once
    QVERIFY(st.line()->accessibleDescription() != kAllTaken);

    const int before = st.claude->calls;
    for (const bool restarted : {false, true}) {
        if (restarted) QVERIFY(st.restart() && st.connectClaudeCode());
        st.w->models()->setNetworkMode(qt::NetworkMode::ApprovedRemote);
        QVERIFY(st.consentFor(kModel) == ConsentScope::None);
        QVERIFY(!st.conn->verbsHaveConsent({}));
        QVERIFY(st.claudeCodeAsksAgain());
        QVERIFY(!batch.approvalStands());
        batch.start();
        QCOMPARE(QString::fromStdString(batch.code), QString("consent.stale"));
        QVERIFY2(batch.message.find("the approval was taken back") != std::string::npos, batch.message.c_str());
        QVERIFY(st.claudeCode->choose(false).ok());  // the AI verbs go over the Claude API again
        for (const char* way : {"compose", "part", "verbs"}) {
            st.says(ConsentScope::None, false);
            QVERIFY2(!st.send(way), way);
            QCOMPARE(st.asked, 1);
        }
        QCOMPARE(st.press("all"), kNoneThere);
        // A yes for the provider is not yet one for the song.
        st.says(ConsentScope::Session, false);
        QVERIFY(!st.send("verbs"));
        QCOMPARE(st.asked, 1);
        QCOMPARE(st.songAsked, 1);
        QCOMPARE(st.press("all"), kAllTaken);  // that yes, for this session only
    }
    QCOMPARE(int(st.claude->calls), before);
    QCOMPARE(batch.sent, 0);
    QCOMPARE(linesIn(st.file("starts.txt")), 0);
}

// US1, FR-002: a button takes back what stands on it, and what builds on that; nothing else.
void TestMg4353Revoke::revokeOneTakesWhatBuildsOnIt() {
    Studio st;
    QVERIFY(st.open());
    for (const QString& model : {kOtherModel, kModel}) {  // the last one stays chosen
        QVERIFY(st.w->models()->setProviderModel(model));
        const QString problem = st.conn->buildVerbApiRoute();
        QVERIFY2(problem.isEmpty(), qPrintable(problem));
        QVERIFY(st.conn->verbApiRoute()->grantConsent("song of " + model.toStdString()).ok());
    }
    QVERIFY(st.connectClaudeCode() && st.claudeCode->recordConsent("proj-1").ok());
    SongBatch batch(st.consentFile(), st.file("batch"));
    QVERIFY(batch.approve().ok());
    const auto apiBatchStands = [&](const QString& model) {
        const Json consent(JsonObject{{"route", Json("api")}, {"model", Json(model.toStdString())}});
        return fac::consentTakenBack(consent, fs::path(st.file("api batch").toStdWString()), fs::path(st.consentFile().toStdWString())).empty();
    };
    QVERIFY(apiBatchStands(kModel) && apiBatchStands(kOtherModel));

    st.w->providerStudio()->refresh();
    const QString provider = qt::consentRequestFor(st.conn->providerSettings()).providerName;
    QCOMPARE(st.press("one"), oneTaken(provider, kModel));
    QVERIFY(st.consentFor(kModel) == ConsentScope::None && !st.conn->verbsHaveConsent(kModel) && !apiBatchStands(kModel));
    QVERIFY(st.consentFor(kOtherModel) == ConsentScope::Persistent && st.conn->verbsHaveConsent(kOtherModel) && apiBatchStands(kOtherModel));
    QVERIFY(st.claudeCode->hasConsent("proj-1") && batch.approvalStands());
    QCOMPARE(st.press("one"), kNoneThere);

    QCOMPARE(st.press("claude code"), kClaudeCodeTaken);
    QVERIFY(st.claudeCodeAsksAgain() && !batch.approvalStands());
    QVERIFY(st.consentFor(kOtherModel) == ConsentScope::Persistent && st.conn->verbsHaveConsent(kOtherModel) && apiBatchStands(kOtherModel));
    QCOMPARE(int(st.claude->calls), 0);
}

// A local server: the AI verbs have no consent there, so the line names none, and the consent of the Claude model stays.
void TestMg4353Revoke::revokeLocalServerNamesNoVerbs() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.conn->buildVerbApiRoute().isEmpty() && st.conn->verbApiRoute()->grantConsent("song").ok());
    auto* m = st.w->models();
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel("local-test-model"));
    m->setProviderEndpoint("http://127.0.0.1:1/v1");  // never contacted
    const auto local = qt::consentRequestFor(m->providerSettings());
    st.w->consentStore().grant(local, ConsentScope::Session);
    st.w->providerStudio()->refresh();
    QCOMPARE(st.press("one"), QString("The consent for %1 (model '%2') was taken back. The next request asks again.").arg(local.providerName, local.model));
    QVERIFY(st.w->consentStore().grantFor(local) == ConsentScope::None && st.conn->verbsHaveConsent(kModel));
    QCOMPARE(int(st.claude->calls), 0);
}

// US1, FR-007: what runs is stopped, said, and not started again. A whole answer of Claude Code that had arrived is kept.
void TestMg4353Revoke::runningRequestsStop_data() {
    QTest::addColumn<QString>("which");
    QTest::addColumn<bool>("claudeCode");
    QTest::addColumn<bool>("wholeAnswer");
    QTest::newRow("AI verb, Revoke all") << "all" << false << false;
    QTest::newRow("AI verb, Revoke consent") << "one" << false << false;
    QTest::newRow("Claude Code, Revoke all") << "all" << true << false;
    QTest::newRow("Claude Code, whole answer, Revoke all") << "all" << true << true;
    QTest::newRow("Claude Code, Withdraw consent") << "claude code" << true << false;
}
void TestMg4353Revoke::runningRequestsStop() {
    QFETCH(QString, which);
    QFETCH(bool, claudeCode);
    QFETCH(bool, wholeAnswer);
    Studio st;
    QVERIFY(st.open());
    if (!claudeCode) {
        QVERIFY(st.prepareVerb());
        st.claude->hold = true;
        QVERIFY2(st.panel->confirmSend(), qPrintable(st.panel->statusText()));
        QTRY_COMPARE_WITH_TIMEOUT(int(st.claude->calls), 1, 10000);
        const QString said = st.press(which);
        QVERIFY2(said.contains(kStopped), qPrintable(said));
        QTRY_VERIFY_WITH_TIMEOUT(!st.panel->busy(), 10000);
        QVERIFY(st.claude->cancels > 0);
        const QString status = st.panel->statusText();
        QVERIFY2(status.contains("consent") && !status.startsWith("Cancelled."), qPrintable(status));
        QTest::qWait(200);
        QCOMPARE(int(st.claude->calls), 1);
        return;
    }
    QVERIFY(st.connectClaudeCode("hang", wholeAnswer ? "success.jsonl" : "truncated.jsonl") && st.claudeCode->recordConsent("proj-1").ok());
    const auto p = st.claudeCodePreview();
    QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
    qt::CliSendOutcome out;
    std::atomic<bool> done{false};
    std::thread sender([&] {
        out = st.claudeCode->send(p.value(), st.usage());
        done = true;
    });
    const bool written = QTest::qWaitFor([&] { return QFileInfo::exists(st.file("replayed.txt")); }, 20000);
    const QString said = st.press(which);
    const bool ended = QTest::qWaitFor([&] { return done.load(); }, 10000);
    if (!ended) st.claudeCode->cancel();  // never leave the stand-in running
    sender.join();
    QVERIFY2(written, "the stand-in did not write its stream in time");
    QVERIFY2(ended, "the withdrawal did not end the running program");
    QVERIFY2(said.contains(kStopped), qPrintable(said));
    QCOMPARE(out.response.ok, wholeAnswer);
    if (!wholeAnswer) {
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("consent.revoked"));
        QVERIFY2(out.response.failure.message.find("may be charged") != std::string::npos, out.response.failure.message.c_str());
    } else {
        QVERIFY(!out.response.text.empty());
    }
    QCOMPARE(linesIn(st.file("starts.txt")), 1);
    QVERIFY(st.claudeCodeAsksAgain());
}

// US1, FR-007: Generate > Compose has asked Claude for a plan when the consent goes.
void TestMg4353Revoke::planningJobStops() {
    Studio st;
    QVERIFY(st.open());
    st.claude->hold = true;
    const int job = st.w->composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
    QVERIFY(job > 0);
    QTRY_COMPARE_WITH_TIMEOUT(int(st.claude->calls), 1, 20000);
    const QString said = st.press("all");
    QVERIFY2(said.contains(kStopped), qPrintable(said));
    QVERIFY(st.claude->cancels > 0);
    QVERIFY(st.w->jobs()->waitFor(job, 30000));
    QTest::qWait(200);
    QCOMPARE(int(st.claude->calls), 1);
}

// US1, FR-007: a song batch ends before its next song. The sentence for a batch that this program itself runs is said.
void TestMg4353Revoke::songBatchStops() {
    Studio st;
    QVERIFY(st.open());
    SongBatch batch(st.consentFile(), st.file("batch"));
    QVERIFY(batch.approve().ok());
    // The batch works in threads of its own, as in the studio; the button is pressed in the window's thread.
    batch.afterSend = [&st] { QMetaObject::invokeMethod(st.w.get(), [&st] { (void)st.press("all"); }, Qt::BlockingQueuedConnection); };
    std::atomic<bool> ended{false};
    std::thread runner([&] {
        batch.start();
        ended = true;
    });
    while (!ended) QTest::qWait(5);  // no early way out: the thread needs this event loop
    runner.join();
    QCOMPARE(batch.sent, 1);
    QCOMPARE(QString::fromStdString(batch.code), QString("consent.stale"));
    WithdrawalSaid s;
    s.taken = kAllTaken;
    s.hadConsent = s.songBatchRuns = true;
    QCOMPARE(withdrawalText(s), kAllTaken + QStringLiteral(" The song batch ends before its next song."));
}

// US2, FR-004 to FR-006, SC-002: a plain file stands where the withdrawals are kept.
void TestMg4353Revoke::notStoredIsSaid_data() {
    QTest::addColumn<QString>("which");
    QTest::addColumn<QString>("taken");
    QTest::newRow("Revoke all") << "all" << kAllTaken;
    QTest::newRow("Revoke consent") << "one" << QString();
    QTest::newRow("Withdraw consent") << "claude code" << kClaudeCodeTaken;
}
void TestMg4353Revoke::notStoredIsSaid() {
    QFETCH(QString, which);
    QFETCH(QString, taken);
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.allowAll());
    if (taken.isEmpty()) taken = oneTaken(qt::consentRequestFor(st.conn->providerSettings()).providerName, kModel);
    SongBatch batch(st.consentFile(), st.file("batch"));  // approved for Claude Code
    QVERIFY(batch.approve().ok() && batch.approvalStands());
    const QString place = st.file("consent-withdrawals");
    QVERIFY(writeFile(place, "in the way\n"));
    const int before = st.claude->calls;

    const QString said = st.press(which);
    QVERIFY2(said.startsWith("The withdrawal could not be recorded: ") && said.contains("consent-withdrawals"), qPrintable(said));
    QVERIFY2(said.endsWith("The consents were removed from the files of this studio, and in this window nothing is sent without a new yes. An approved song "
                           "batch, or another MidiGenesis program that is open, may still use the old consent, also after a restart. When the cause is gone, press the button "
                           "again."),
             qPrintable(said));
    WithdrawalSaid neither;
    neither.notStored = "consent-withdrawals: no space";
    neither.leftovers << "consent-store.json";
    QCOMPARE(withdrawalText(neither), QString("The consent could not be taken back for good: consent-withdrawals: no space. In this window nothing is sent without a "
                                              "new yes. After a restart, or in another MidiGenesis program, the old consent may still count. When the cause is "
                                              "gone, press the button again."));
    QVERIFY2(!said.contains(taken) && !said.contains(st.d.path()) && !said.contains(QDir::toNativeSeparators(st.d.path())) && !said.contains(inventedKey()) &&
                 !said.contains('@'),
             qPrintable(said));

    // The next send asks, and a no sends nothing.
    const bool claude = which != "claude code", code = which != "one";
    QCOMPARE(st.claudeCode->hasConsent("proj-1"), !code);
    if (code) QVERIFY(st.claudeCodeAsksAgain());
    QCOMPARE(batch.approvalStands(), !code);  // in this program the song batch ends as well
    if (code) {
        batch.start();
        QCOMPARE(QString::fromStdString(batch.code), QString("consent.stale"));
        QCOMPARE(batch.sent, 0);
    }
    QVERIFY(st.claudeCode->choose(false).ok());
    if (claude) {
        st.says(ConsentScope::None, false);
        QVERIFY(!st.send("compose"));
        QCOMPARE(st.asked, 1);
        QVERIFY(!st.send("verbs"));
        // The button's work isn't done, and that stays in view, also after the page's next question.
        ProviderStudio* page = st.w->providerStudio();
        page->setConsentPrompter([](const qt::ConsentRequest&) { return ConsentScope::None; });
        QCOMPARE(int(page->checkStatus()), int(ProviderStudio::Outcome::ConsentDeclined));
        QCOMPARE(st.line()->text(), said);
        // A yes counts for its own way only: not for the songs' AI verbs, and not for Claude Code.
        st.says(ConsentScope::Session, false);
        QVERIFY(st.send("compose"));
        QCOMPARE(st.asked, 1);
        QVERIFY(!st.send("verbs"));
        QCOMPARE(st.songAsked, 1);
        QCOMPARE(int(st.claude->calls), before + 1);
    } else {
        QVERIFY(st.consentFor(kModel) == ConsentScope::Persistent);
    }
    QCOMPARE(st.claudeCode->hasConsent("proj-1"), !code);

    // The cause is gone: the button stores it, and it holds after a restart.
    QVERIFY(QFile::remove(place));
    QCOMPARE(st.press(which), taken);
    QVERIFY(QFileInfo::exists(place + "/000001.json"));
    QVERIFY(st.restart() && st.connectClaudeCode());
    QCOMPARE(st.claudeCode->hasConsent("proj-1"), !code);
    QVERIFY(st.consentFor(kModel) == (claude ? ConsentScope::None : ConsentScope::Persistent));
    QCOMPARE(st.conn->verbsHaveConsent(kModel), !claude);
}

// US2: another program holds the file of the consents. The withdrawal counts; only the old entry stays, and that is said.
void TestMg4353Revoke::oldEntryStaysIsSaid() {
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.allowAll());
    const QByteArray entry = readAll(st.consentFile());
    QVERIFY(entry.contains(kModel.toUtf8()));
    const QString lock = st.consentFile() + ".lock";
    QVERIFY(writeFile(lock, "another program\n"));
    QCOMPARE(st.press("all"), kAllTaken + QStringLiteral(" An old entry could not be removed from consent-store.json. This version no longer uses it; an older "
                                                         "version of MidiGenesis might."));
    QVERIFY(st.consentFor(kModel) == ConsentScope::None);
    QCOMPARE(readAll(st.consentFile()), entry);
    QVERIFY(QFile::remove(lock));
    QVERIFY(st.restart() && st.connectClaudeCode());
    QCOMPARE(readAll(st.consentFile()), entry);
    QVERIFY(st.consentFor(kModel) == ConsentScope::None && !st.conn->verbsHaveConsent({}) && !st.claudeCode->hasConsent("proj-1"));
}

// US1: a store that grew for weeks. One press takes everything back, at once, and the window says it in one sentence.
void TestMg4353Revoke::manyOldEntries_data() {
    QTest::addColumn<QString>("store");
    for (const char* store : {"provider too", "mock and replay only", "damaged"}) QTest::newRow(store) << QString(store);
}
void TestMg4353Revoke::manyOldEntries() {
    QFETCH(QString, store);
    const auto old = testsupport::oldConsents(store != "mock and replay only");
    const QByteArray whole = QByteArray::fromStdString(old.text);
    Studio st;
    QVERIFY(writeFile(st.consentFile(), store == "damaged" ? whole.left(whole.size() / 2) : whole));
    QVERIFY(st.open());
    const auto standing = [&] {
        const auto s = ws::ConsentStoreFile(st.consentFile().toStdWString()).load();
        return s.ok() ? static_cast<int>(s.value().grants.size()) : -1;
    };
    QCOMPARE(standing(), store == "damaged" ? -1 : old.songs + (store == "provider too" ? 1 : 0));
    QElapsedTimer t;
    t.start();
    const QString said = st.press("all");
    const qint64 ms = t.elapsed();
    qInfo("pressed and said in %lld ms", static_cast<long long>(ms));
    QVERIFY(ms < 2000);
    QCOMPARE(said, store == "damaged" ? kAllTaken + QStringLiteral(" An old entry could not be removed from consent-store.json. This version no longer uses it; "
                                                                   "an older version of MidiGenesis might.")
                                      : kAllTaken);
    QVERIFY(writeFile(st.consentFile(), whole));  // an older copy of the file comes back, or the damaged one is repaired
    QCOMPARE(standing(), 0);
    QVERIFY(st.restart());
    QCOMPARE(standing(), 0);
    QCOMPARE(st.press("all"), kNoneThere);
}

// US1, US2: another program has the file with the consents open and lets nobody read it. The withdrawal is in force and the
// running request is stopped at once; only the old entries wait for the file.
void TestMg4353Revoke::heldFileDelaysNothing_data() {
    QTest::addColumn<QString>("which");
    QTest::addColumn<QString>("running");
    QTest::addColumn<bool>("freedInTime");
    QTest::newRow("Revoke all, a plan is asked for") << "all" << "plan" << true;
    QTest::newRow("Revoke all, an AI verb") << "all" << "verb" << false;
    QTest::newRow("Revoke consent, an AI verb") << "one" << "verb" << true;
}
void TestMg4353Revoke::heldFileDelaysNothing() {
    QFETCH(QString, which);
    QFETCH(QString, running);
    QFETCH(bool, freedInTime);
    Studio st;
    QVERIFY(st.open());
    st.claude->hold = true;
    if (running == "plan") {
        QVERIFY(st.w->composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3) > 0);
    } else {
        QVERIFY(st.prepareVerb());
        QVERIFY2(st.panel->confirmSend(), qPrintable(st.panel->statusText()));
    }
    QTRY_COMPARE_WITH_TIMEOUT(int(st.claude->calls), 1, 20000);
    const QString entry = st.file("consent-withdrawals/000001.json");
    mg::test::HeldFile held(fs::path(st.consentFile().toStdWString()), mg::test::Shares::Nothing, std::chrono::milliseconds(freedInTime ? 3500 : 120000));
    QVERIFY(held.held());
    QElapsedTimer t;
    t.start();
    std::atomic<qint64> stored{-1}, stopped{-1};
    std::atomic<bool> answered{false};
    std::thread watch([&] {
        for (bool last = false; !last && (stored < 0 || stopped < 0);) {
            last = answered;  // one more look after the answer: where nothing waits for the file, all is done within a few ms
            if (stored < 0 && QFileInfo::exists(entry)) stored = t.elapsed();
            if (stopped < 0 && st.claude->cancels > 0) stopped = t.elapsed();
            if (!last) QThread::msleep(5);
        }
    });
    const QString said = st.press(which);
    answered = true;
    watch.join();
    held.release();
    qInfo("in force after %lld ms, stopped after %lld ms, said after %lld ms", static_cast<long long>(stored), static_cast<long long>(stopped),
          static_cast<long long>(t.elapsed()));
    QVERIFY(stored >= 0 && stored < 2000);
    QVERIFY(stopped >= 0 && stopped < 2000);
    const QString taken = which == "all" ? kAllTaken : oneTaken(qt::consentRequestFor(st.conn->providerSettings()).providerName, kModel);
    const bool stays = mg::test::kHoldsBlock && !freedInTime;
    QCOMPARE(said, taken + (stays ? QStringLiteral(" An old entry could not be removed from consent-store.json. This version no longer uses it; an older version of "
                                                   "MidiGenesis might.")
                                  : QString()) +
                       QLatin1Char(' ') + kStopped);
    QCOMPARE(readAll(st.consentFile()).contains(kModel.toUtf8()), stays);
    QVERIFY(st.consentFor(kModel) == ConsentScope::None && !st.conn->verbsHaveConsent(kModel));
    if (running == "verb") {  // the request ended long before the button's work: it still names the consent as its reason
        QTRY_VERIFY_WITH_TIMEOUT(!st.panel->busy(), 10000);
        const QString status = st.panel->statusText();
        QVERIFY2(status.contains("consent") && !status.startsWith("Cancelled."), qPrintable(status));
    }
    QTest::qWait(200);
    QCOMPARE(int(st.claude->calls), 1);
}

// US3, FR-008, FR-009, SC-003: send, revoke, yes, send: the second answer comes, on each way that keeps a connection.
void TestMg4353Revoke::newYesWorks_data() {
    QTest::addColumn<QString>("way");
    QTest::addColumn<QString>("which");
    for (const char* way : {"verbs", "compose", "part"})
        for (const char* which : {"all", "one"}) QTest::addRow("%s, Revoke %s", way, which) << QString(way) << QString(which);
}
void TestMg4353Revoke::newYesWorks() {
    QFETCH(QString, way);
    QFETCH(QString, which);
    Studio st;
    QVERIFY(st.open());
    QVERIFY(st.send(way));
    const auto old = st.conn->songConnection().provider;  // a connection from before
    QVERIFY(st.prepareVerb());                            // a preview from before
    const auto preview = std::move(st.panel);
    const int before = st.claude->calls;
    (void)st.press(which);

    st.says(ConsentScope::None, false);
    QVERIFY(!st.send(way));
    QCOMPARE(st.asked, 1);
    st.says(ConsentScope::Persistent, true);
    QVERIFY(st.send(way));
    QCOMPARE(st.asked, 1);
    QCOMPARE(int(st.claude->calls), before + 1);
    QVERIFY(st.send(way));  // without a second question
    QCOMPARE(st.asked, 1);
    QVERIFY(st.songAsked <= 1);

    // What was there before sends nothing, also after the new yes, and nothing refused starts by itself.
    st.pressSend(*preview);
    QVERIFY(old && !old->send(smallRequest()).ok);
    QTest::qWait(100);
    QCOMPARE(int(st.claude->calls), before + 2);
}

// US3, FR-010, SC-004: the session's limit of two requests, with a withdrawal between them.
void TestMg4353Revoke::countsGoOn_data() {
    QTest::addColumn<QString>("way");
    QTest::newRow("compose") << "compose";
    QTest::newRow("part") << "part";
    QTest::newRow("verbs") << "verbs";
}
void TestMg4353Revoke::countsGoOn() {
    QFETCH(QString, way);
    Studio st;
    QVERIFY(st.open(2));
    QVERIFY(st.send(way));
    (void)st.press("all");
    QVERIFY(st.send(way));
    QVERIFY(!st.send(way));
    QCOMPARE(int(st.claude->calls), 2);
    if (way == "verbs") {
        QVERIFY2(st.panel->statusText().contains("budget."), qPrintable(st.panel->statusText()));
        return;
    }
    const auto provider = st.conn->songConnection().provider;
    QVERIFY(provider);
    const auto third = provider->send(smallRequest());
    QCOMPARE(QString::fromStdString(third.failure.code), QString("budget.requests"));
    QCOMPARE(st.w->spendCount(ai::ProviderKind::Claude)->totals().requestsSent, 2);  // the window's count (MG-4735)
    QCOMPARE(int(st.claude->calls), 2);
}

// US3, FR-014, SC-005: a paid batch is open at the provider when the consent goes.
void TestMg4353Revoke::openBatchStaysReachable_data() {
    QTest::addColumn<QString>("which");
    QTest::addColumn<QString>("button");
    QTest::addColumn<bool>("folder");
    for (const char* which : {"studioRevokeAll", "studioRevoke"})
        for (const char* button : {"studioBatchCollect", "studioBatchStop"})
            for (const bool folder : {false, true})
                QTest::addRow("%s, %s, %s", which, button, folder ? "in its song" : "the open song has no folder") << QString(which) << QString(button) << folder;
}
void TestMg4353Revoke::openBatchStaysReachable() {
    QFETCH(QString, which);
    QFETCH(QString, button);
    QFETCH(bool, folder);
    OpenBatch b(folder);
    folder ? b.send() : b.sentBefore();
    if (QTest::currentTestFailed()) return;
    b.studio->findChild<QPushButton*>(which)->click();
    const QString said = b.studio->revokedText();
    QVERIFY2(said.endsWith("A batch is still with the provider. You can still ask for its answers; the window asks for your consent first."), qPrintable(said));

    const QByteArray name = button.toLatin1();
    const int connections = b.server.connections;
    b.yes = ConsentScope::None;
    const QString refused = b.press(name.constData());
    QCOMPARE(b.asked, 1);
    QCOMPARE(refused, button == "studioBatchCollect"
                          ? QString("Nothing was contacted: you did not allow it. The batch stays open.")
                          : QString("Nothing was contacted: you did not allow it. The batch stays open: Claude may still be working on it, and that costs."));
    QCOMPARE(int(b.server.connections), connections);
    QVERIFY(b.button("studioBatchCollect")->isEnabled() && b.button("studioBatchStop")->isEnabled());
    QVERIFY(b.studio->costText().contains("An open batch"));

    b.yes = ConsentScope::Session;
    b.answersAreThere();
    if (button == "studioBatchStop") b.server.script.insert(b.server.script.begin(), b.server.script.front());  // the stop, then the state
    const QString done = b.press(name.constData());
    QCOMPARE(b.asked, 2);
    QVERIFY(b.server.connections > connections);
    QVERIFY2(done.contains("\"OK\"") && (button == "studioBatchCollect" || done.contains("had ended before the stop")), qPrintable(done));  // MG-4316: the state says ended
    QVERIFY(!b.studio->costText().contains("An open batch"));
}

MG_QTEST_MAIN(test_mg4353_revoke, TestMg4353Revoke)
#include "test_mg4353_revoke.moc"
