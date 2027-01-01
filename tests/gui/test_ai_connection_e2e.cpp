// Round 4 integration (follow-up of MG-586, MG-590, MG-592): the real wiring end to end in an offscreen Studio 2.0 window
// over a real song workspace folder. Every provider here is a MOCK, labelled as such, and never a real model:
//   - the Claude model list is a scripted MOCK models port; the Claude adapter is replaced by a scripted MOCK provider at
//     the MG-482 factory seam (the chain layers around it are the real ones: validation, audit, privacy, budget, consent);
//   - "LM Studio" is a MOCK loopback HTTP server on a random port (never 1234: the owner's LM Studio is not contacted).
// Journeys:
//   1. Claude: start screen -> Compose with AI -> (local probe of a MOCK port that has no model) -> Connect Claude dialog
//      -> paste a fake key -> MOCK models list -> Connected (newest MOCK Opus; key in the test credential store, consent
//      recorded, MG-588 parameters) -> the AI song flow asks for the plan through the connection chain -> plan shown ->
//      approve -> generation; the MG-594 contextual route uses the same chain; MG-590 Retry and MG-591 Test key run
//      the MG-587 key check.
//   2. Fallback: the MOCK models list fails -> announced on the start screen -> Continue offline.
//   3. Local: the MOCK loopback LM Studio reports a loaded model with context 66048 -> "Use local model" -> MG-588
//      derived parameters -> the plan request goes to that loopback server only.
//   4. Nothing is contacted before acceptance (no probe, no model list, no chain).
#include "mg_test_main.h"
#include <QDockWidget>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPointer>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <atomic>
#include <QDirIterator>
#include <QFile>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <tuple>

#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "connect_claude_dialog.h"
#include "connection_status_indicator.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/paid_work_gate.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-integration-key-0000000000");

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    bool refuses = false;  // MG-1302: takes no key
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        if (refuses) return Result<bool>::fail("cred.write_failed", "the test store takes nothing");
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d, const QString& folder, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    o.credentialStore = std::move(store);
    return o;
}

// ---- MOCK Claude model list ----
QByteArray page(const QList<QByteArray>& models) {
    QByteArray s = "{\"data\":[";
    for (int i = 0; i < models.size(); ++i) s += (i ? "," : "") + models[i];
    return s + "],\"has_more\":false,\"last_id\":null}";
}
QByteArray model(const char* id, const char* name, const char* created, const char* line) {
    return QByteArray("{\"id\":\"") + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created + "\",\"line\":\"" + line +
           "\",\"lifecycle\":\"active\",\"max_input_tokens\":200000,\"max_tokens\":64000}";
}
struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK: never a real connection
    std::mutex m;
    std::deque<ai::ModelsPageResponse> script;
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        std::lock_guard<std::mutex> lock(m);
        if (script.empty()) return {ai::makeFailure(ai::FailureKind::Network, "mock.empty", "no scripted reply (mock)"), {}};
        auto r = script.front();
        script.pop_front();
        return r;
    }
    bool isMock() const override { return true; }
};
ai::ModelsPageResponse okPage(const QByteArray& b) { return {ai::ProviderFailure{}, b.toStdString()}; }
QByteArray claudeList() {
    return page({model("claude-sonnet-mock-9", "Claude Sonnet Mock 9", "2026-11-01T00:00:00Z", "sonnet"),
                 model("claude-opus-mock-8", "Claude Opus Mock 8", "2026-11-20T00:00:00Z", "opus"),
                 model("claude-opus-mock-7", "Claude Opus Mock 7", "2026-06-01T00:00:00Z", "opus")});
}

// ---- MOCK Claude adapter behind the real factory chain ----
class Forwarder : public ai::ModelProvider {  // forwards to the shared scripted MOCK so the test can count calls
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
};
class RecordingMock : public ai::ModelProvider {  // scripted MOCK: the plan, then a refusal for anything else
public:
    explicit RecordingMock(std::string firstText) : first_(std::move(firstText)) {}
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        std::lock_guard<std::mutex> lock(m_);
        ++calls_;
        requests_.push_back(r);
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        if (calls_ == 1) {
            out.ok = true;
            out.text = first_;
            out.stopReason = ai::StopReason::EndTurn;
            out.usage.inputTokens = 700;
            out.usage.outputTokens = 120;
            out.usage.reported = true;
        } else {
            // The provider's own refusal (HTTP 400): the request left this computer, so it counts (MG-4048).
            out.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "mock.unscripted", "no scripted reply (mock)", 400);
        }
        return out;
    }
    int calls() const {
        std::lock_guard<std::mutex> lock(m_);
        return calls_;
    }
    std::vector<ai::StructuredRequest> requests() const {
        std::lock_guard<std::mutex> lock(m_);
        return requests_;
    }

private:
    mutable std::mutex m_;
    std::string first_;
    int calls_ = 0;
    std::vector<ai::StructuredRequest> requests_;
};

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// ---- MOCK loopback LM Studio ----
const QByteArray kLoadedV1 = R"({"models":[
 {"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
  "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}
]})";
QByteArray chatCompletion(const std::string& text) {
    QJsonObject msg{{"role", "assistant"}, {"content", QString::fromStdString(text)}};
    QJsonObject choice{{"index", 0}, {"message", msg}, {"finish_reason", "stop"}};
    QJsonObject usage{{"prompt_tokens", 600}, {"completion_tokens", 100}, {"total_tokens", 700}};
    QJsonObject o{{"id", "chatcmpl-mock"}, {"object", "chat.completion"}, {"model", "test/mock-local-27b"}, {"choices", QJsonArray{choice}},
                  {"usage", usage}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
MockHttpServer::Reply reply(int status, const QByteArray& body) {
    MockHttpServer::Reply r;
    r.status = status;
    r.reason = status == 200 ? "OK" : "Not Found";
    r.body = body;
    return r;
}
int port(const MockHttpServer& s) { return static_cast<int>(s.server.serverPort()); }
QByteArray requestLine(const QByteArray& raw) { return raw.left(raw.indexOf("\r\n")); }

QTabWidget* composerTabs(MainWindow& w) { return w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs"); }
QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = composerTabs(w);
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
template <class T>
T* visibleNow(QObject* root) {  // a visible one, without waiting
    for (auto* c : root->findChildren<T*>())
        if (c->isVisible()) return c;
    return nullptr;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
qt::ProviderSettings storedSettings(QTemporaryDir& d) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    return qt::loadProviderSettings(s);
}
qt::NetworkSettings storedNetwork(QTemporaryDir& d) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    return qt::loadNetworkSettings(s);
}
template <class T>
T* waitForChild(QObject* root) {
    T* found = nullptr;
    for (int i = 0; i < 300 && !found; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) found = c;
        if (!found) QTest::qWait(20);
    }
    return found;
}

}  // namespace

class TestAiConnectionE2e : public QObject {
    Q_OBJECT
private slots:
    void installedInStudioShell();
    void nothingContactedBeforeAcceptance();
    void claudeJourney();
    void claudeFailureFallsBackOffline();
    void keyWithoutModelsKeepsTheWindow();  // MG-1303 AC-1
    void sessionOnlyKeyUntilTheWindowCloses();  // MG-1302
    void withdrawnClaudeForgetsTheSessionKey();
    void localJourney();
    void freeTextLocalFirst();  // MG-1359
    void anotherRecipientIsShownFirst();
    void localFailureOffersClaudeOnce();
    void sharedRouteWaitsWhileSavingFails();  // MG-4707 FR-002
    void grammarOptionReachesTheSongFlow();   // MG-1254 FR-010
    void earlierUnknownPriceIsNamed();        // MG-4316 FR-013
    void changedLimitKeepsTheCountOnCreate();  // MG-4316 FR-014, with the count of MG-4354
    void actionGoesOnlyToItsModel();
};

void TestAiConnectionE2e::installedInStudioShell() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, "install.mgworkspace", store));
    StudioShell* shell = w.studioShell();
    QVERIFY(shell);
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY2(conn, "the Round 4 connection is installed in the Studio 2.0 shell");
    QCOMPARE(shell->connectionFlow()->name(), QString("studio"));
    QCOMPARE(conn->policy(), &shell->onlineOffer());
    QCOMPARE(conn->credentialStore().get(), static_cast<qt::CredentialStore*>(store.get()));
    // Menu / palette access: QActions with catalogue ids.
    auto* compose = w.findChild<QAction*>("actionComposeWithAi");
    auto* connect = w.findChild<QAction*>("actionConnectAi");
    QVERIFY(compose && connect);
    QVERIFY(!compose->text().isEmpty() && !connect->text().isEmpty());
    QVERIFY(!compose->statusTip().isEmpty() && !connect->statusTip().isEmpty());
    QVERIFY(w.findChild<ContextAiActions*>("contextAiActions"));
}

void TestAiConnectionE2e::nothingContactedBeforeAcceptance() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer lm;  // MOCK loopback server: must see no connection before acceptance
    lm.body = kLoadedV1;
    auto models = std::make_shared<MockModels>();
    int chains = 0;
    MainWindow w(opts(d, "probe.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({port(lm)});
    conn->setModelsPortFactory([models] { return models; });
    w.providerFactory().setObserver([&chains](const qt::ChainRecord&) { ++chains; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->openStartScreen();
    QVERIFY(s);
    settle();
    QTest::qWait(200);
    // The policy refuses, a plain-launch probe is refused, and the AI flow's route refuses nothing silently: nothing ran.
    QCOMPARE(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Offered);
    QVERIFY(!qt::probeAllowed(conn->detectOptions(qt::ProbeTrigger::PlainLaunch).trigger, conn->detectOptions(qt::ProbeTrigger::AiAccepted).accepted));
    QVERIFY(!conn->detectOptions(qt::ProbeTrigger::AiAccepted).accepted());
    QVERIFY(!conn->contactAllowedForClaude());
    auto peek = conn->peek(qt::ProviderEntryPoint::StudioComposeClaude);
    QVERIFY(!peek.provider);  // nothing configured yet
    QCOMPARE(lm.connections, 0);
    QCOMPARE(models->calls.load(), 0);
    QCOMPARE(chains, 0);
    // The MG-587 key check refuses before acceptance (Retry and Test key are only reachable afterwards anyway).
    auto check = conn->claudeChecker()();
    QVERIFY(!check.ok);
    QCOMPARE(models->calls.load(), 0);
    qInfo("before acceptance: 0 loopback connections, 0 model-list requests, 0 chains built");
}

void TestAiConnectionE2e::claudeJourney() {
    // MG-5320: a made-up user name in place of the computer's, put back at the end of the journey.
    struct UserName {
        QByteArray old = qgetenv("USERNAME");
        UserName() { qputenv("USERNAME", "Greta"); }
        ~UserName() { old.isNull() ? qunsetenv("USERNAME") : qputenv("USERNAME", old); }
    } userName;
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;  // MOCK loopback port without any model server behind it (404 everywhere)
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    models->script = {okPage(claudeList()), okPage(claudeList()), okPage(claudeList())};  // connect, Retry, Test key
    const std::string mgl = exampleMgl();
    QVERIFY(!mgl.empty());
    auto adapter = std::make_shared<RecordingMock>(mgl);

    // Declared before the window: the factory observers below write into them until the window is gone.
    std::vector<qt::ChainRecord> records;
    std::vector<qt::AdapterSpec> specs;
    std::mutex recMutex;
    auto w = std::make_unique<MainWindow>(opts(d, "claude.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(w.get());
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({port(noLocal)});
    conn->setModelsPortFactory([models] { return models; });
    w->providerFactory().setObserver([&](const qt::ChainRecord& r) {
        std::lock_guard<std::mutex> lock(recMutex);
        records.push_back(r);
    });
    w->providerFactory().setAdapterBuilder([&, adapter](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
        {
            std::lock_guard<std::mutex> lock(recMutex);
            specs.push_back(s);
        }
        return std::make_unique<Forwarder>(adapter);
    });
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    ws::WorkspaceService* svc = w->document()->workspaceService();
    QVERIFY(svc);

    // Start screen -> Compose with AI: the policy accepts first; the loopback probe of the MOCK port finds no model, so
    // the Connect Claude dialog opens. Nothing goes to Claude before Connect.
    StartScreenDialog* s = w->studioShell()->openStartScreen();
    QVERIFY(s);
    s->composeAiButton()->click();
    auto* dlg = waitForChild<ConnectClaudeDialog>(w.get());
    QVERIFY2(dlg, "Connect Claude opens after the local probe found nothing");
    QVERIFY(noLocal.connections >= 1);  // probed only after acceptance
    for (const auto& raw : noLocal.requests) QVERIFY(requestLine(raw).startsWith("GET "));
    QCOMPARE(models->calls.load(), 0);
    QCOMPARE(w->studioShell()->onlineOffer().target()->kind, ai::ProviderKind::Claude);
    QVERIFY(conn->contactAllowedForClaude());

    // Paste the fake key and Connect: MOCK models list -> newest MOCK Opus.
    dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    dlg->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    QCOMPARE(models->calls.load(), 1);
    QCOMPARE(w->studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);
    auto ps = storedSettings(d);
    QCOMPARE(int(ps.provider), int(qt::ProviderChoice::Claude));
    QCOMPARE(ps.claudeModel, QString("claude-opus-mock-8"));
    QVERIFY(store->items.size() == 1 && store->items.begin()->second == kFakeKey);  // the test store, never settings
    {
        QFile f(d.filePath("settings.ini"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(!f.readAll().contains("fake-integration-key"));
    }
    QVERIFY(w->consentStore().grantFor(qt::consentRequestFor(ps)) != qt::ConsentScope::None);
    QVERIFY(qt::ProviderParameterStore(d.filePath("settings.ini")).current(ai::ProviderKind::Claude).has_value());  // MG-588
    QCOMPARE(ps.limits.maxOutputTokens, ai::kClaudeDefaultRequestOutputTokens);
    // The connected state is shown and the AI composer is open (MG-592 entry point).
    auto* status = w->findChild<ConnectionStatusIndicator*>();
    QVERIFY(status);
    QTRY_VERIFY(status->text().contains("claude-opus-mock-8"));
    QVERIFY(w->findChild<QDockWidget*>("dockComposer")->isVisible());
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    QVERIFY(flow);

    // The AI song flow asks for the plan through the connection chain.
    auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
    QVERIFY(briefTab);
    composer::SongBrief brief;
    brief.prompt = "A bright pop song with a clear chorus.";
    brief.tempo = 110;
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);
    QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    settle();
    QCOMPARE(adapter->calls(), 1);
    QCOMPARE(QString::fromStdString(adapter->requests().front().model), QString("claude-opus-mock-8"));
    QCOMPARE(adapter->requests().front().maxTokens, ai::kClaudeDefaultRequestOutputTokens);  // the derived Claude limit
    {
        std::lock_guard<std::mutex> lock(recMutex);
        QVERIFY(!records.empty());
        const auto& r = records.back();
        QCOMPARE(int(r.entry), int(qt::ProviderEntryPoint::StudioComposeClaude));
        QCOMPARE(int(r.kind), int(ai::ProviderKind::Claude));
        QVERIFY(r.mockAdapter);
        const auto has = [&r](const char* l) { return std::find(r.layers.begin(), r.layers.end(), l) != r.layers.end(); };
        QVERIFY2(has("consent_gate") && has("budget") && has("audit") && has("privacy"),
                 qPrintable(QString::fromStdString([&] { std::string t; for (auto& x : r.layers) t += x + " "; return t; }())));
        QCOMPARE(QString::fromStdString(r.consentSource), QString("gate"));
        QVERIFY(!specs.empty() && specs.back().kind == ai::ProviderKind::Claude && specs.back().claude);
    }
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QVERIFY(flow->proposal().has_value());
    QCOMPARE(QString::fromStdString(flow->proposal()->provenance.source), QString::fromStdString(orch::kPlanSourceModel));
    QVERIFY(flow->proposal()->provenance.mock);  // the MOCK is said, never reported as a real model

    // Approve -> generation through the roles (the roles use the same chain; the MOCK refuses further requests).
    const std::string mainBefore = svc->snapshot("main").value().token.str();
    QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
    QCOMPARE(flow->step(), composer::AiFlowStep::Generate);
    flow->waitForIdle();
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Approve);
    QCOMPARE(svc->snapshot("main").value().token.str(), mainBefore);  // nothing applied without the person

    // MG-594: the contextual AI actions route through the same connection (bound, labelled mock).
    auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());
    const int before = adapter->calls();
    orch::ContextProviderCall call;
    call.content = mg::ai::SongContent::noSong();
    call.action = "revise";
    call.role = "melody";
    call.payload = R"({"schema":"test"})";
    call.count = 1;
    {  // the route holds the window's provider chain: it must not outlive the window (it ended the test with an access violation)
        const auto connected = conn->peek(qt::ProviderEntryPoint::StudioComposeClaude);
        call.providerProfile = connected.profileId.toStdString();
        call.model = connected.model.toStdString();
    }
    auto rep = conn->contextReply(call);
    QCOMPARE(adapter->calls(), before + 1);  // one request through the chain (the MOCK refuses it)
    // MG-4048: the reply carries the failure and the real request count instead of an error; nothing was stored or resent.
    QVERIFY(rep.ok() && rep.value().failure.has_value());
    QCOMPARE(rep.value().requests, std::int64_t(1));
    QVERIFY(rep.value().roleResults.empty());

    // MG-5320 (SC-004): two lines of the person, the user name at the start of the second; it is nowhere in what was sent.
    call.payload = R"({"schema":"test","text":"softer\nGreta likes it so"})";
    (void)conn->contextReply(call);
    QCOMPARE(adapter->calls(), before + 2);
    const std::string sentText = adapter->requests().back().turns.back().text;
    QVERIFY2(sentText.find("softer\\n[personal] likes it so") != std::string::npos, sentText.c_str());
    QVERIFY2(!QString::fromStdString(sentText).contains("greta", Qt::CaseInsensitive), sentText.c_str());

    // MG-590 Retry and MG-591 Test key run the MG-587 key check (MOCK models list), never a resend.
    auto checked = conn->claudeChecker()();
    QVERIFY2(checked.ok, checked.failure.message.c_str());
    QCOMPARE(QString::fromStdString(checked.model), QString("claude-opus-mock-8"));
    const auto tested = conn->keyTester()(kFakeKey);
    QVERIFY2(tested.ok, qPrintable(tested.message));
    QCOMPARE(tested.code, QString("key.valid"));
    QCOMPARE(models->calls.load(), 3);
    QCOMPARE(adapter->calls(), before + 2);
    qInfo("claude journey (MOCK models list, MOCK adapter behind the real chain): connected newest mock Opus, plan through %s, approved, "
          "generated; network requests to Claude: 0",
          qt::entryPointName(qt::ProviderEntryPoint::StudioComposeClaude).c_str());
    // Reopen: nothing is contacted automatically.
    w.reset();
    auto w2 = std::make_unique<MainWindow>(opts(d, "claude.mgworkspace", store));
    StudioAiConnection* conn2 = findStudioAiConnection(w2.get());
    QVERIFY(conn2);
    QVERIFY(!conn2->contactAllowedForClaude());
    QCOMPARE(w2->studioShell()->onlineOffer().mode(), ai::OfferMode::Offered);
    QCOMPARE(models->calls.load(), 3);
}

void TestAiConnectionE2e::claudeFailureFallsBackOffline() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    models->script = {{ai::makeFailure(ai::FailureKind::Network, "provider.network", "connection refused (mock)"), {}}};
    MainWindow w(opts(d, "fallback.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({port(noLocal)});
    conn->setModelsPortFactory([models] { return models; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->openStartScreen();
    s->composeAiButton()->click();
    QPointer<ConnectClaudeDialog> dlg = waitForChild<ConnectClaudeDialog>(&w);
    QVERIFY(dlg);
    dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    dlg->startConnect();
    // Announced on the start screen (one fallback announcement), the dialog closes, Compose offline is focused.
    QTRY_VERIFY_WITH_TIMEOUT(s->announcementLabel()->isVisible(), 10000);
    QVERIFY(s->isVisible());
    QTRY_VERIFY(!dlg || !dlg->isVisible());  // closed (deleted on close)
    QCOMPARE(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Fallback);
    const auto& a = w.studioShell()->onlineOffer().announcements();
    QCOMPARE(a.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(a.back().reasonId), QString("connection_failed"));
    QVERIFY2(s->announcementLabel()->text().contains("offline", Qt::CaseInsensitive), qPrintable(s->announcementLabel()->text()));
    QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(s->composeOfflineButton()));
    QVERIFY(store->items.empty());  // nothing stored after a failed check
    QCOMPARE(int(storedSettings(d).provider), int(qt::ProviderChoice::Offline));
    // Continue offline.
    s->composeOfflineButton()->click();
    QTRY_VERIFY(!s->isVisible());
    QCOMPARE(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Offline);
    QCOMPARE(models->calls.load(), 1);  // never resent
}

// MG-1303 (CAP-0017 AC-1): a key that can use no model, or that may not list them, is a problem of the key: the window stays open and
// says so, another key can be tried in it, and nothing says that Claude could not be reached. Planted fault: "no models" counts as unreachable.
void TestAiConnectionE2e::keyWithoutModelsKeepsTheWindow() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    models->script = {okPage(page({})), {ai::makeFailure(ai::FailureKind::Permission, "http.403", "not allowed (mock)", 403), {}}, okPage(claudeList())};
    MainWindow w(opts(d, "nomodels.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });
    conn->setDetectPorts({port(noLocal)});
    conn->setModelsPortFactory([models] { return models; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->openStartScreen();
    s->composeAiButton()->click();
    QPointer<ConnectClaudeDialog> dlg = waitForChild<ConnectClaudeDialog>(&w);
    QVERIFY(dlg);
    const auto tryKey = [&](int calls, ai::ConnectErrorKind kind, const char* words) {
        dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
        dlg->startConnect();
        QTRY_COMPARE_WITH_TIMEOUT(models->calls.load(), calls, 10000);
        QTRY_VERIFY(!dlg || dlg->lastResult().error.kind == kind);
        QCoreApplication::processEvents();
        QVERIFY(dlg && dlg->isVisible());
        QVERIFY2(QString::fromStdString(dlg->lastResult().statusText).contains(words), dlg->lastResult().statusText.c_str());
        QVERIFY(w.studioShell()->onlineOffer().announcements().empty());
        QVERIFY(store->items.empty());
    };
    tryKey(1, ai::ConnectErrorKind::NoModels, "This key can use no Claude models");
    if (QTest::currentTestFailed()) return;
    tryKey(2, ai::ConnectErrorKind::NoAccess, "no permission to list Claude models");
    if (QTest::currentTestFailed()) return;
    // The next key works in the same window.
    dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    dlg->startConnect();
    QTRY_COMPARE_WITH_TIMEOUT(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Connected, 10000);
    QVERIFY(w.studioShell()->onlineOffer().announcements().empty());
    QCOMPARE(models->calls.load(), 3);
}

// MG-1302: the key store refuses; the person keeps the key for this session. The studio uses it in this window, it is in no file,
// and after a restart a stored key is used only after the person's yes.
void TestAiConnectionE2e::sessionOnlyKeyUntilTheWindowCloses() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    store->refuses = true;
    const QString target = QString::fromLatin1(qt::kClaudeCredentialTarget);
    MockHttpServer noLocal;
    noLocal.status = 404;
    noLocal.reason = "Not Found";
    noLocal.body = "{}";
    auto models = std::make_shared<MockModels>();
    models->script = {okPage(claudeList())};
    const auto said = [](MainWindow& w) {
        auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        AiSettingsPage* page = wiring ? wiring->openAiSettings() : nullptr;
        return page ? page->findChild<QLabel*>("aiKeyState")->text() : QString();
    };
    {
        MainWindow w(opts(d, "session.mgworkspace", store));
        StudioAiConnection* conn = findStudioAiConnection(&w);
        QVERIFY(conn);
        conn->setLocalLookAsk([] { return true; });
        conn->setDetectPorts({port(noLocal)});
        conn->setModelsPortFactory([models] { return models; });
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.studioShell()->openStartScreen()->composeAiButton()->click();
        QPointer<ConnectClaudeDialog> dlg = waitForChild<ConnectClaudeDialog>(&w);
        QVERIFY(dlg);
        dlg->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
        dlg->startConnect();
        QTRY_VERIFY_WITH_TIMEOUT(dlg && dlg->lastResult().offersSession, 10000);
        QVERIFY(dlg->isVisible());
        QCOMPARE(qt::readClaudeKey(*store, target).error().code, std::string("cred.none"));
        dlg->findChild<QPushButton*>("connectClaudeSessionOnly")->click();
        QTRY_COMPARE_WITH_TIMEOUT(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Connected, 10000);
        QCOMPARE(models->calls.load(), 1);
        QVERIFY(store->items.empty());
        const auto key = qt::readClaudeKey(*store, target);  // what every Claude request of this window asks
        QVERIFY(key.ok());
        QCOMPARE(key.value(), kFakeKey);
        QCOMPARE(said(w), QString("This Claude key is kept until the studio closes. Other windows and the command line can't use it."));
        QVERIFY(w.models()->usesSessionKey());
    }
    QDirIterator it(d.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    int files = 0;
    while (it.hasNext()) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray all = f.readAll();
        QVERIFY2(!all.contains(kFakeKey.toUtf8()) && !all.contains(QByteArray(reinterpret_cast<const char*>(kFakeKey.utf16()), kFakeKey.size() * 2)),
                 qPrintable(f.fileName()));
        ++files;
    }
    QVERIFY(files > 0);
    // Restart. The key store has a key now (put there by an earlier version or another program).
    store->refuses = false;
    store->items[target] = QStringLiteral("sk-ant-api03-fake-older-stored-key-0000000000");
    MainWindow w(opts(d, "session.mgworkspace", store));
    QCOMPARE(qt::readClaudeKey(*store, target).error().code, std::string(qt::kKeyNotConfirmedCode));
    QVERIFY2(said(w).contains("Nothing is sent with it until you confirm it"), qPrintable(said(w)));
    auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    AiSettingsPage* settings = wiring->openAiSettings();
    auto* use = settings->findChild<QPushButton*>("aiKeyUseStored");
    QVERIFY(use && !use->isHidden());
    use->click();
    QVERIFY(use->isHidden());
    QVERIFY(qt::readClaudeKey(*store, target).ok());
    QCOMPARE(models->calls.load(), 1);
}

void TestAiConnectionE2e::localJourney() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    const std::string mgl = exampleMgl();
    MockHttpServer lm;  // MOCK loopback "LM Studio" on a random port
    lm.script = {reply(200, kLoadedV1), reply(200, chatCompletion(mgl))};
    lm.body = chatCompletion("not a plan (mock)");  // anything after the plan
    MockHttpServer other;  // a second MOCK loopback server that must never be contacted
    auto models = std::make_shared<MockModels>();
    std::vector<qt::ChainRecord> records;  // before the window (see claudeJourney)
    std::mutex recMutex;
    MainWindow w(opts(d, "local.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({port(lm)});
    conn->setModelsPortFactory([models] { return models; });
    w.providerFactory().setObserver([&](const qt::ChainRecord& r) {
        std::lock_guard<std::mutex> lock(recMutex);
        records.push_back(r);
    });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->openStartScreen();
    s->composeAiButton()->click();
    auto* offer = waitForChild<LocalModelOfferDialog>(&w);
    QVERIFY2(offer, "the detected loopback model is offered");
    QVERIFY(offer->useButton()->text().contains("Mock Local 27B"));
    QCOMPARE(lm.requests.size(), 1);
    QVERIFY(requestLine(lm.requests.value(0)).startsWith("GET /api/v1/models "));
    offer->useButton()->click();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    QCOMPARE(w.studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);
    QCOMPARE(w.studioShell()->onlineOffer().target()->kind, ai::ProviderKind::LocalCompatible);
    QVERIFY(!w.studioShell()->onlineOffer().target()->remote);
    // MG-588 derived parameters from the loaded context.
    const auto ps = storedSettings(d);
    QCOMPARE(int(ps.provider), int(qt::ProviderChoice::LocalCompatible));
    QCOMPARE(ps.localModel, QString("test/mock-local-27b"));
    QCOMPARE(ps.localEndpoint, QString("http://127.0.0.1:%1/v1").arg(port(lm)));
    QCOMPARE(ps.local.contextTokens, 66048);
    QCOMPARE(ps.limits.maxOutputTokens, 16512);  // owner follow-up 2026-12-02: min(max(context/4, 8192), 32768)
    QCOMPARE(ps.local.timeoutSeconds, 472);
    QVERIFY(ps.local.supportsTools);
    const auto params = qt::ProviderParameterStore(d.filePath("settings.ini")).current(ai::ProviderKind::LocalCompatible);
    QVERIFY(params.has_value());
    QCOMPARE(params->contextTokens.value, std::int64_t(66048));
    QCOMPARE(int(params->contextTokens.source), int(ai::ParameterSource::LocalServer));
    QVERIFY(storedNetwork(d).mode != qt::NetworkMode::Offline);
    QVERIFY(store->items.empty());

    // The plan request goes to the loopback server only.
    auto* briefTab = qobject_cast<BriefPanel*>(tab(w, "brief"));
    composer::SongBrief brief;
    brief.prompt = "A slow ambient piece with soft pads.";
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(w, "ai_song"));
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!flow->isBusy(), 20000);
    settle();
    QVERIFY2(flow->step() == composer::AiFlowStep::Review, qPrintable(flow->statusText()));
    QCOMPARE(lm.requests.size(), 2);
    const QByteArray chat = lm.requests.value(1);
    QVERIFY2(requestLine(chat).startsWith("POST /v1/chat/completions "), chat.left(200).constData());
    QVERIFY2(mgtest::hostHeader(chat) == "127.0.0.1:" + QByteArray::number(port(lm)), chat.left(300).constData());
    QVERIFY(chat.contains("test/mock-local-27b"));
    QVERIFY(!chat.contains("Authorization"));  // no token configured, nothing else sent
    QVERIFY2(chat.contains("\"max_tokens\":16512"), chat.right(300).constData());  // the plan request uses the derived limit
    QCOMPARE(other.connections, 0);
    QCOMPARE(models->calls.load(), 0);  // Claude never contacted
    {
        std::lock_guard<std::mutex> lock(recMutex);
        QVERIFY(!records.empty());
        QCOMPARE(int(records.back().entry), int(qt::ProviderEntryPoint::StudioComposeLocal));
        QCOMPARE(int(records.back().kind), int(ai::ProviderKind::LocalCompatible));
        QVERIFY(!records.back().mockAdapter);  // the real OpenAI-compatible adapter, talking to the MOCK server
    }
    qInfo("local journey (MOCK loopback LM Studio on port %d): offered, used, context 66048 -> output 16512, plan request to 127.0.0.1 only", port(lm));
}

// MG-1359: with a model on this computer and Claude both at hand, the song description sent from the song page goes to the model on
// this computer unless the person chooses Claude. Enter in the question chooses nothing (MG-4864), and never Claude. After a failure
// of the local server nothing goes to Claude and no offline song is made before the person asks for it.
void TestAiConnectionE2e::freeTextLocalFirst() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer lm;  // MOCK loopback "LM Studio" on a random port
    auto claude = std::make_shared<RecordingMock>(exampleMgl());
    auto models = std::make_shared<MockModels>();
    const auto plans = [&lm] {
        int n = 0;
        for (const QByteArray& r : lm.requests) n += requestLine(r).startsWith("POST /v1/chat/completions ") ? 1 : 0;
        return n;
    };
    QCOMPARE(int(storedSettings(d).provider), int(qt::ProviderChoice::Offline));  // FR-003: a new settings file
    MainWindow w(opts(d, "first.mgworkspace", store));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({port(lm)});
    conn->setModelsPortFactory([models] { return models; });
    // Claude is at hand: a key and a recorded consent. Only the person's choice is missing.
    store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = kFakeKey;
    qt::ProviderSettings cloud;
    cloud.provider = qt::ProviderChoice::Claude;
    cloud.claudeModel = "claude-opus-mock-8";
    w.consentStore().grant(qt::consentRequestFor(cloud), qt::ConsentScope::Persistent);
    w.providerFactory().setAdapterBuilder([claude](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
        if (s.kind == ai::ProviderKind::LocalCompatible && s.local) return std::make_unique<qt::OpenAiCompatibleProvider>(*s.local);
        return std::make_unique<Forwarder>(claude);
    });
    const auto cloudUntouched = [&] { return claude->calls() == 0 && models->calls.load() == 0; };
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->openStartScreen();

    // The local model is offered first, and neither Enter nor Esc is an answer.
    for (const Qt::Key key : {Qt::Key_Return, Qt::Key_Escape}) {
        lm.script = {reply(200, kLoadedV1)};
        s->composeAiButton()->click();
        QPointer<LocalModelOfferDialog> offer = waitForChild<LocalModelOfferDialog>(&w);
        QVERIFY2(offer, "the model on this computer is offered first");
        QVERIFY(!visibleNow<ConnectClaudeDialog>(&w));
        QVERIFY(offer->useButton()->text().contains("Mock Local 27B"));
        QVERIFY2(!offer->claudeButton()->isDefault() && !offer->claudeButton()->autoDefault(), "Enter would choose Claude");
        QTest::keyClick(offer.data(), key);
        QTRY_VERIFY(!offer || !offer->isVisible());
        settle();
        QVERIFY(!visibleNow<ConnectClaudeDialog>(&w));
        QCOMPARE(int(storedSettings(d).provider), int(qt::ProviderChoice::Offline));
        QCOMPARE(plans(), 0);
        QVERIFY(cloudUntouched());
    }

    // The person takes the model on this computer; the song description goes there and nowhere else.
    lm.script = {reply(200, kLoadedV1), reply(200, chatCompletion(exampleMgl()))};
    lm.status = 500;
    lm.reason = "Internal Server Error";
    lm.body = R"({"error":{"message":"planted failure, mock"}})";  // everything after the first plan
    s->composeAiButton()->click();
    auto* offer = waitForChild<LocalModelOfferDialog>(&w);
    QVERIFY(offer);
    offer->useButton()->click();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    QCOMPARE(w.studioShell()->onlineOffer().target()->kind, ai::ProviderKind::LocalCompatible);
    QVERIFY(!w.studioShell()->onlineOffer().target()->remote);
    auto* briefTab = qobject_cast<BriefPanel*>(tab(w, "brief"));
    composer::SongBrief brief;
    brief.prompt = "A slow ambient piece with soft pads.";
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(w, "ai_song"));
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!flow->isBusy(), 20000);
    settle();
    QVERIFY2(flow->step() == composer::AiFlowStep::Review, qPrintable(flow->statusText()));
    QCOMPARE(plans(), 1);
    QVERIFY(lm.requests.last().contains("soft pads"));
    QVERIFY(cloudUntouched());
    const std::string firstPlan = flow->proposal()->attempt;

    // The local server answers HTTP 500 to the second plan request: said, not sent again, not sent elsewhere, nothing made offline.
    brief.prompt = "A quiet ending for two pianos.";
    briefTab->setBrief(brief);
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!flow->isBusy(), 20000);
    settle();
    QVERIFY2(flow->fallbackAnnounced(), qPrintable(flow->statusText()));
    QVERIFY2(!flow->proposal() || flow->proposal()->attempt == firstPlan, "a plan was made from another source");  // none, or still the first one
    QVERIFY(flow->step() != composer::AiFlowStep::Review && flow->step() != composer::AiFlowStep::Generate);
    QCOMPARE(plans(), 2);
    QVERIFY(lm.requests.last().contains("two pianos"));
    QVERIFY(cloudUntouched());
    QCOMPARE(int(storedSettings(d).provider), int(qt::ProviderChoice::LocalCompatible));

    // FR-005: a Claude that the person chose earlier stays the stored choice, unchanged, and opening the window contacts nobody.
    QTemporaryDir earlier;
    const auto stored = [&earlier] {
        QSettings f(earlier.filePath("settings.ini"), QSettings::IniFormat);
        const auto ps = qt::loadProviderSettings(f);
        return std::make_tuple(int(ps.provider), ps.claudeModel, ps.localEndpoint, ps.localModel, ps.loopbackConsent, ps.limits.maxOutputTokens);
    };
    {
        QSettings f(earlier.filePath("settings.ini"), QSettings::IniFormat);
        cloud.localEndpoint = "http://127.0.0.1:1/v1";
        cloud.localModel = "test/mock-local-27b";
        qt::saveProviderSettings(f, cloud);
    }
    const auto before = stored();
    QCOMPARE(std::get<0>(before), int(qt::ProviderChoice::Claude));
    {
        MainWindow second(opts(earlier, "earlier.mgworkspace", store));
        StudioAiConnection* c2 = findStudioAiConnection(&second);
        QVERIFY(c2);
        c2->setModelsPortFactory([models] { return models; });
        second.providerFactory().setAdapterBuilder([claude](const qt::AdapterSpec&) { return std::make_unique<Forwarder>(claude); });
        second.show();
        QVERIFY(QTest::qWaitForWindowExposed(&second));
        settle();
        QVERIFY(cloudUntouched());
    }
    QVERIFY2(stored() == before, "a stored choice of Claude changed");
}

// ---- MG-1291 ----
namespace {
// A studio window with a model on this computer in use, a Claude connection set up with recorded consent, and scripted
// MOCK adapters that count what each of them gets.
struct TwoRecipients {
    QTemporaryDir d;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<RecordingMock> claude = std::make_shared<RecordingMock>("ok");
    std::shared_ptr<RecordingMock> local = std::make_shared<RecordingMock>("ok");
    std::atomic<bool> localDown{false};
    std::vector<QString> prompts;
    qt::ConsentScope answer = qt::ConsentScope::Session;
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;

    struct Local : Forwarder {
        TwoRecipients* t;
        explicit Local(TwoRecipients* owner) : Forwarder(owner->local), t(owner) {}
        ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            if (t->localDown) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Network, "mock.down", "not reachable (mock)"));
            return Forwarder::send(r);
        }
    };

    qt::ProviderSettings settings(qt::ProviderChoice choice, const QString& claudeModel = "claude-opus-mock-8") {
        qt::ProviderSettings ps;
        ps.provider = choice;
        ps.claudeModel = claudeModel;
        ps.localEndpoint = "http://127.0.0.1:1/v1";
        ps.localModel = "test/mock-local-27b";
        return ps;
    }
    void use(const qt::ProviderSettings& ps) {
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            qt::saveProviderSettings(s, ps);
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::ApprovedRemote;
            qt::saveNetworkSettings(s, net);
        }
        if (conn) conn->configurationChanged();
    }
    void open(qt::ProviderChoice first) {
        use(settings(first));
        store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = kFakeKey;
        w = std::make_unique<MainWindow>(opts(d, "two.mgworkspace", store));
        conn = findStudioAiConnection(w.get());
        w->setConsentPrompter([this](const qt::ConsentRequest& r) {
            prompts.push_back(qt::describeConsentRequest(r));
            return answer;
        });
        w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            if (s.kind == ai::ProviderKind::LocalCompatible) return std::make_unique<Local>(this);
            return std::make_unique<Forwarder>(claude);
        });
    }
    // One request the way the studio's AI actions make it.
    ai::StructuredResponse ask(QString* why = nullptr) {
        auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, "planning a song");
        if (why) *why = r.unavailable;
        if (!r.provider) return {};
        ai::StructuredRequest req;
        req.content = mg::ai::SongContent::noSong();  // MG-4338
        req.model = r.model.toStdString();
        req.maxTokens = 100;
        req.turns.push_back(ai::ChatTurn{"user", "a plan please", {}, {}});
        const auto resp = r.provider->send(req);
        last = r.provider;
        settle();
        return resp;
    }
    std::shared_ptr<ai::ModelProvider> last;

    // What the person enters in the Provider studio (Cost and budget).
    void enter(const std::function<void(qt::StudioProviderPrefs&)>& change) {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        auto p = qt::loadStudioProviderPrefs(s);
        change(p);
        qt::saveStudioProviderPrefs(s, p);
        s.sync();
    }
};
}  // namespace

// MG-1302: taking back the permission for Claude forgets the session's key, also while the local model is the chosen one. Taking back
// another permission doesn't.
void TestAiConnectionE2e::withdrawnClaudeForgetsTheSessionKey() {
    for (const auto chosen : {qt::ProviderChoice::Claude, qt::ProviderChoice::LocalCompatible}) {
        TwoRecipients t;
        t.open(chosen);
        QVERIFY(t.conn);
        qt::ConsentStore& consent = t.w->consentStore();
        const auto claude = qt::consentRequestFor(t.settings(qt::ProviderChoice::Claude)), local = qt::consentRequestFor(t.settings(qt::ProviderChoice::LocalCompatible));
        consent.grant(claude, qt::ConsentScope::Session);
        consent.grant(local, qt::ConsentScope::Session);
        QVERIFY(t.store->sessionKey() && t.store->sessionKey()->keep(kFakeKey).ok());
        (void)consent.revoke(local);
        QVERIFY(t.store->sessionKey()->held());
        (void)consent.revoke(claude);
        QVERIFY2(!t.store->sessionKey()->held(), chosen == qt::ProviderChoice::Claude ? "Claude chosen" : "local model chosen");
    }
}

void TestAiConnectionE2e::anotherRecipientIsShownFirst() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::Claude);
    QVERIFY(t.conn);
    // Consent for both models is on record from before: a persistent grant alone must not hide the new recipient.
    for (const char* m : {"claude-opus-mock-8", "claude-opus-mock-7"})
        t.w->consentStore().grant(qt::consentRequestFor(t.settings(qt::ProviderChoice::Claude, m)), qt::ConsentScope::Persistent);
    QString why;
    QVERIFY2(t.ask(&why).ok, qPrintable(why));
    QCOMPARE(t.claude->calls(), 1);
    QCOMPARE(t.prompts.size(), std::size_t{0});
    // Another model: shown first; not confirmed, nothing is sent and the consent on record stays.
    const auto other = t.settings(qt::ProviderChoice::Claude, "claude-opus-mock-7");
    t.use(other);
    t.answer = qt::ConsentScope::None;
    QVERIFY(!t.ask(&why).ok);
    QCOMPARE(t.claude->calls(), 1);
    QCOMPARE(t.prompts.size(), std::size_t{1});
    QVERIFY(why.contains("nothing was sent"));
    const QString shown = t.prompts.back();
    QVERIFY2(shown.contains("another AI, destination or model") && shown.contains("claude-opus-mock-7") && !shown.contains("claude-opus-mock-8") &&
                 shown.contains("https://api.anthropic.com") && shown.contains("Used for: planning a song") &&
                 shown.contains("not confirmed for claude-opus-mock-7"),
             qPrintable(shown));
    QCOMPARE(int(t.w->consentStore().grantFor(qt::consentRequestFor(other))), int(qt::ConsentScope::Persistent));
    // Confirmed: the request goes there; the same recipient is not asked about again.
    t.answer = qt::ConsentScope::Session;
    (void)t.ask(&why);
    QCOMPARE(t.claude->calls(), 2);
    QCOMPARE(QString::fromStdString(t.claude->requests().back().model), QString("claude-opus-mock-7"));
    (void)t.ask(&why);
    QCOMPARE(t.claude->calls(), 3);
    QCOMPARE(t.prompts.size(), std::size_t{2});
    // Back to the first model: shown again.
    t.use(t.settings(qt::ProviderChoice::Claude));
    t.answer = qt::ConsentScope::None;
    QVERIFY(!t.ask(&why).ok);
    QCOMPARE(t.prompts.size(), std::size_t{3});
    QCOMPARE(t.claude->calls(), 3);
}

void TestAiConnectionE2e::localFailureOffersClaudeOnce() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::LocalCompatible);
    QVERIFY(t.conn);
    t.w->consentStore().grant(qt::consentRequestFor(t.settings(qt::ProviderChoice::Claude)), qt::ConsentScope::Persistent);
    std::vector<ai::CloudOffer> offers;
    bool yes = false;
    t.conn->setCloudOfferAsk([&](const ai::CloudOffer& o) {
        offers.push_back(o);
        return yes;
    });
    QString why;
    QVERIFY2(t.ask(&why).ok, qPrintable(why));
    QCOMPARE(t.local->calls(), 1);
    // The server goes away: the request fails, and nothing goes anywhere else.
    t.localDown = true;
    QVERIFY(!t.ask(&why).ok);
    QCOMPARE(t.claude->calls(), 0);
    QCOMPARE(offers.size(), std::size_t{0});
    // The next request offers Claude. No: nothing goes there, the person's own AI is tried again.
    QVERIFY(!t.ask(&why).ok);
    QCOMPARE(offers.size(), std::size_t{1});
    QCOMPARE(QString::fromStdString(offers.back().disclosure.model), QString("claude-opus-mock-8"));
    QCOMPARE(QString::fromStdString(offers.back().disclosure.feature), QString("planning a song"));
    QVERIFY(!offers.back().disclosure.uncertainty.empty() && offers.back().maxOutputTokens > 0);
    QCOMPARE(t.claude->calls(), 0);
    // Yes: exactly one request, to the shown model; a second one through the same provider is refused.
    yes = true;
    QVERIFY2(t.ask(&why).ok, qPrintable(why));
    QCOMPARE(offers.size(), std::size_t{2});
    QCOMPARE(t.claude->calls(), 1);
    QCOMPARE(QString::fromStdString(t.claude->requests().back().model), QString("claude-opus-mock-8"));
    ai::StructuredRequest again = t.claude->requests().back();
    // MG-5429: only the account that the offer named may pay: the adapter asks with the key that it is about to send.
    QVERIFY(again.keyCheck);
    QCOMPARE(QString::fromStdString(again.keyCheck("another-key").error().code), QString("ai.account_changed"));
    QCOMPARE(QString::fromStdString(t.last->send(again).failure.code), QString("offer.decision_needed"));
    QCOMPARE(t.claude->calls(), 1);
    // The AI settings still name the model on this computer, and the next request goes there.
    QCOMPARE(int(storedSettings(t.d).provider), int(qt::ProviderChoice::LocalCompatible));
    t.localDown = false;
    (void)t.ask(&why);
    QCOMPARE(t.claude->calls(), 1);
    QCOMPARE(t.local->calls(), 2);
}

// MG-4707 FR-002, route "contextual actions" (the shared AI connection): after one refused save the song stays marked as
// failing although the store works again; the request is refused right before the send and nothing leaves until a save
// succeeds; after that nothing is sent by itself.
void TestAiConnectionE2e::sharedRouteWaitsWhileSavingFails() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::Claude);
    QVERIFY(t.conn);
    t.w->consentStore().grant(qt::consentRequestFor(t.settings(qt::ProviderChoice::Claude)), qt::ConsentScope::Persistent);
    auto* tracker = t.w->document()->saveTracker();
    QVERIFY(tracker);
    tracker->failed(Error{"ws.store.io", "planted save failure"});
    // The way every AI action of the studio sends: through the connection's one-at-a-time provider, which asks right before the send.
    const auto send = [&t] {
        const auto c = t.conn->songConnection();
        ai::StructuredRequest req;
        req.content = mg::ai::SongContent::noSong();
        req.model = c.model.toStdString();
        req.maxTokens = 100;
        req.turns.push_back(ai::ChatTurn{"user", "a plan please", {}, {}});
        return c.provider ? c.provider->send(req) : ai::StructuredResponse{};
    };
    const auto paused = send();
    QVERIFY(!paused.ok);
    QCOMPARE(QString::fromStdString(paused.failure.code), QString::fromLatin1(qt::kPersistencePausedCode));
    QCOMPARE(t.claude->calls(), 0);
    tracker->clearFailure();  // a save succeeded
    QTest::qWait(50);
    QCOMPARE(t.claude->calls(), 0);  // nothing sent by itself
    const auto sent = send();
    QVERIFY2(sent.ok, sent.failure.message.c_str());
    QCOMPARE(t.claude->calls(), 1);
}

// MG-1254 FR-010: the stored choice "Constrain plans to the MGL grammar" reaches the connection that the song flow asks, both ways,
// for either AI. Asking for the connection sends nothing.
void TestAiConnectionE2e::grammarOptionReachesTheSongFlow() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::LocalCompatible);
    QVERIFY(t.conn);
    for (const auto choice : {qt::ProviderChoice::LocalCompatible, qt::ProviderChoice::Claude}) {
        for (const bool on : {false, true, false}) {
            auto ps = t.settings(choice);
            ps.local.constrainPlans = on;
            t.use(ps);
            QCOMPARE(t.conn->songConnection().constrainToGrammar, on);
        }
    }
    QCOMPARE(t.claude->calls() + t.local->calls(), 0);
}

// MG-4316 FR-013 on the Create page: the first plan was made without a price; then a price and a cost limit are entered.
void TestAiConnectionE2e::earlierUnknownPriceIsNamed() {
    TwoRecipients t;
    t.claude = std::make_shared<RecordingMock>(exampleMgl());
    t.open(qt::ProviderChoice::Claude);
    QVERIFY(t.conn);
    t.enter([](qt::StudioProviderPrefs& p) { p.allowUnpricedBillable = true; });
    composer::SongBrief brief;
    brief.prompt = "A calm piece for piano and bass.";
    qobject_cast<BriefPanel*>(tab(*t.w, "brief"))->setBrief(brief);
    AiSongFlow* flow = t.w->studioShell()->aiSongFlow();
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    settle();
    QCOMPARE(t.claude->calls(), 1);
    t.enter([](qt::StudioProviderPrefs& p) {
        p.priceModel = "claude-opus-mock-8";
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
        p.budgetMaxCost = 5.0;
    });
    (void)flow->askForPlan();
    flow->waitForIdle();
    settle();
    QCOMPARE(t.claude->calls(), 1);
    const QString said = flow->statusText() + " | " + flow->fallbackReason();
    QVERIFY2(said.contains("cannot be checked: an earlier request") && said.contains("has no known price") && said.contains("Remove the limit in") &&
                 !said.contains("this model has no price"),
             qPrintable(said));
}

// MG-4316 FR-014: two requests are allowed; between them the other limits, the price and the connection change.
void TestAiConnectionE2e::changedLimitKeepsTheCountOnCreate() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::Claude);
    QVERIFY(t.conn);
    t.enter([](qt::StudioProviderPrefs& p) {
        p.priceModel = "claude-opus-mock-8";
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
        p.budgetMaxRequests = 2;
    });
    QString why;
    QVERIFY2(t.ask(&why).ok, qPrintable(why));
    t.enter([](qt::StudioProviderPrefs& p) {
        p.budgetMaxCost = 5.0;
        p.outputPerMTok = 16.0;
    });
    auto ps = t.settings(qt::ProviderChoice::Claude);
    ps.limits.maxOutputTokens = 2048;
    t.use(ps);
    (void)t.ask(&why);  // the MOCK answers its second request with a refusal; it left the computer and counts
    QCOMPARE(t.claude->calls(), 2);
    t.enter([](qt::StudioProviderPrefs& p) { p.budgetMaxTotalTokens = 900000; });
    const auto refused = t.ask(&why);
    QVERIFY2(!refused.ok && refused.failure.code == "budget.requests", (refused.failure.code + ": " + refused.failure.message).c_str());
    QCOMPARE(t.claude->calls(), 2);
}

// MG-4844: an AI action goes only to the model it was made for; an accepted cloud offer, which names its own model, still goes through.
void TestAiConnectionE2e::actionGoesOnlyToItsModel() {
    TwoRecipients t;
    t.open(qt::ProviderChoice::LocalCompatible);
    QVERIFY(t.conn);
    orch::ContextProviderCall call;
    call.content = ai::SongContent::noSong();
    call.action = "vary";
    call.role = "melody";
    call.payload = R"({"schema":"test"})";
    const auto local = t.conn->peek(qt::ProviderEntryPoint::StudioComposeClaude);
    call.providerProfile = local.profileId.toStdString();
    call.model = local.model.toStdString();
    // Claude is connected meanwhile, and its consent isn't on record: no question and no request.
    t.use(t.settings(qt::ProviderChoice::Claude));
    const auto refused = t.conn->contextReply(call);
    QVERIFY(!refused.ok());
    QCOMPARE(QString::fromStdString(refused.error().code), QString("ctx.model_changed"));
    const QString why = QString::fromStdString(refused.error().message);
    QVERIFY2(why.contains("test/mock-local-27b") && why.contains("claude-opus-mock-8") && why.contains("nothing was sent"), qPrintable(why));
    QCOMPARE(t.claude->calls() + t.local->calls(), 0);
    QCOMPARE(t.prompts.size(), std::size_t{0});
    // The same model at another address is another recipient too.
    auto moved = t.settings(qt::ProviderChoice::LocalCompatible);
    moved.localEndpoint = "http://127.0.0.1:2/v1";
    t.use(moved);
    QVERIFY(!t.conn->contextReply(call).ok());
    QCOMPARE(t.claude->calls() + t.local->calls(), 0);
    // Changed back: nothing differs.
    t.use(t.settings(qt::ProviderChoice::LocalCompatible));
    (void)t.conn->contextReply(call);
    QCOMPARE(t.local->calls(), 1);
    // The server goes away; the person accepts the offer of Claude for one request.
    t.w->consentStore().grant(qt::consentRequestFor(t.settings(qt::ProviderChoice::Claude)), qt::ConsentScope::Persistent);
    int offers = 0;
    t.conn->setCloudOfferAsk([&](const ai::CloudOffer&) {
        ++offers;
        return true;
    });
    t.localDown = true;
    (void)t.conn->contextReply(call);
    QCOMPARE(t.claude->calls(), 0);
    settle();
    (void)t.conn->contextReply(call);
    QCOMPARE(offers, 1);
    QCOMPARE(t.claude->calls(), 1);
}

MG_QTEST_MAIN(test_ai_connection_e2e, TestAiConnectionE2e)
#include "test_ai_connection_e2e.moc"
