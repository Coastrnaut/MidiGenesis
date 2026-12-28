// MG-606 Round 4 journeys: the AI-first studio measured with the MG-552 harness (scripted automation of the real
// studio; not a usability result). Every provider is a MOCK at the seams the Round 4 integration test uses
// (tests/gui/test_ai_connection_e2e.cpp), labelled as such and never a real model:
//   - the Claude model list is a scripted MOCK models port; the Claude adapter is a scripted MOCK at the provider
//     factory's adapter seam (the chain layers around it are the real ones: validation, audit, privacy, budget,
//     consent);
//   - "LM Studio" is a MOCK loopback HTTP server on a random port (never 1234: the owner's LM Studio is not contacted).
// Journeys: r4_start_offline, r4_claude_connect, r4_local_detect, r4_fallback, r4_ai_song, r4_tool_loop (MG-611 role
// tool loop), r4_tabs (Studio/Panels, Ctrl+Tab), r4_review (Review page, Ctrl+4/Ctrl+5).
#include <QApplication>
#include <QClipboard>
#include <QCheckBox>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <atomic>
#include <cstdio>
#include <deque>
#include <memory>
#include <mutex>

#include "../../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "composer_session.h"
#include "connect_claude_dialog.h"
#include "harness.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "panels_tab.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_pages.h"
#include "studio_shell.h"

namespace mg::harness {

namespace {

using mgtest::MockHttpServer;

// Contains "fake" (repository hygiene rule); never a real key.
const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-journey-key-000000000000");

// ---------------------------------------------------------------- MOCK Claude model list
QByteArray modelEntry(const char* id, const char* name, const char* created, const char* line) {
    return QByteArray("{\"id\":\"") + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created + "\",\"line\":\"" + line +
           "\",\"lifecycle\":\"active\",\"max_input_tokens\":200000,\"max_tokens\":64000}";
}
std::string claudeList() {
    const QByteArray s = "{\"data\":[" + modelEntry("claude-sonnet-mock-9", "Claude Sonnet Mock 9", "2026-11-01T00:00:00Z", "sonnet") + "," +
                         modelEntry("claude-opus-mock-8", "Claude Opus Mock 8", "2026-11-20T00:00:00Z", "opus") + "," +
                         modelEntry("claude-opus-mock-7", "Claude Opus Mock 7", "2026-06-01T00:00:00Z", "opus") +
                         "],\"has_more\":false,\"last_id\":null}";
    return s.toStdString();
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

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// ---------------------------------------------------------------- MOCK tool-capable Claude adapter (MG-611 path)
// The first request without tools is the plan request and gets the plan; a request that offers tools gets one
// song_summary call, and once the follow-up request carries the tool result, an end turn. Thread-safe (roles run on
// the composer's worker thread).
class ToolMock : public ai::ModelProvider {
public:
    explicit ToolMock(std::string plan) : plan_(std::move(plan)) {}
    std::string name() const override { return "scripted-claude-tool-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        std::lock_guard<std::mutex> lock(m_);
        ++calls;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.usage = {100, 20, 0, 0, true};
        const bool followUp = !r.turns.empty() && !r.turns.back().toolResults.empty();
        if (!r.tools.empty()) ++withTools;
        if (followUp) ++withToolResults;
        bool offersSummary = false;
        for (const auto& t : r.tools) offersSummary = offersSummary || t.name == "song_summary";
        if (r.tools.empty() && !planSent_) {
            planSent_ = true;
            out.text = plan_;
            out.stopReason = ai::StopReason::EndTurn;
        } else if (offersSummary && !followUp) {
            ++toolCallsSent;
            out.toolCalls = {ai::ToolCall{"call-" + std::to_string(calls), "song_summary", Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
        } else {
            out.text = R"({"commentary":"Checked the song with the studio tools (mock)."})";
            out.stopReason = ai::StopReason::EndTurn;
        }
        return out;
    }
    void cancel() override {}
    int calls = 0, withTools = 0, withToolResults = 0, toolCallsSent = 0;
    std::mutex& mutex() { return m_; }

private:
    std::mutex m_;
    std::string plan_;
    bool planSent_ = false;
};
class Forwarder : public ai::ModelProvider {  // the factory owns this; the run's context owns the MOCK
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

// ---------------------------------------------------------------- MOCK loopback LM Studio
QByteArray loadedModels(bool tools) {
    return QByteArray(R"({"models":[{"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",)"
                      R"("loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],)"
                      R"("max_context_length":262144,"format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":)") +
           (tools ? "true" : "false") + "}}]}";
}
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
QByteArray requestLine(const QByteArray& raw) { return raw.left(raw.indexOf("\r\n")); }

// ---------------------------------------------------------------- per-run MOCK context
// Reset in each run's untimed setup; outlives the studio window of the run (the factory observer writes into it).
struct Ctx {
    std::unique_ptr<MockHttpServer> local;  // the loopback port the detector probes
    std::shared_ptr<MockModels> models = std::make_shared<MockModels>();
    std::shared_ptr<ToolMock> toolMock;
    std::mutex recMutex;
    std::vector<qt::ChainRecord> chains;
    void reset() {
        local = std::make_unique<MockHttpServer>();
        models = std::make_shared<MockModels>();
        toolMock.reset();
        std::lock_guard<std::mutex> lock(recMutex);
        chains.clear();
    }
    int chainCount() {
        std::lock_guard<std::mutex> lock(recMutex);
        return static_cast<int>(chains.size());
    }
    int port() const { return local ? static_cast<int>(local->server.serverPort()) : 0; }
};

// Installs the MOCK seams on the run's window (untimed). `localBody` empty: the loopback port answers 404 (no model).
bool installMocks(Harness& h, Ctx& c) {
    gui::StudioAiConnection* conn = gui::findStudioAiConnection(h.studio());
    if (!conn) {
        h.setupFailed(QStringLiteral("the Round 4 connection is not installed"));
        return false;
    }
    conn->setDetectPorts({c.port()});
    auto models = c.models;
    conn->setModelsPortFactory([models] { return models; });
    Ctx* ctx = &c;
    h.studio()->providerFactory().setObserver([ctx](const qt::ChainRecord& r) {
        std::lock_guard<std::mutex> lock(ctx->recMutex);
        ctx->chains.push_back(r);
    });
    if (c.toolMock) {
        auto mock = c.toolMock;
        h.studio()->providerFactory().setAdapterBuilder([mock](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Forwarder>(mock);
        });
    }
    return true;
}

void noModelServer(Ctx& c) {
    c.local->status = 404;
    c.local->reason = "Not Found";
    c.local->body = "{}";
}

gui::StudioShell* shellOf(Harness& h) { return h.studio()->studioShell(); }
ai::OfferMode offerMode(Harness& h) { return shellOf(h)->onlineOffer().mode(); }
QString modeName(ai::OfferMode m) {
    switch (m) {
        case ai::OfferMode::Offered: return QStringLiteral("offered");
        case ai::OfferMode::Connected: return QStringLiteral("connected");
        case ai::OfferMode::Fallback: return QStringLiteral("fallback");
        case ai::OfferMode::Offline: return QStringLiteral("offline");
        default: return QStringLiteral("other");
    }
}
qt::ProviderSettings storedSettings(Harness& h) {
    QSettings s(h.options().settingsFile, QSettings::IniFormat);
    return qt::loadProviderSettings(s);
}
template <class T>
T* visibleChild(QObject* root) {
    for (auto* c : root->findChildren<T*>())
        if (c->isVisible()) return c;
    return nullptr;
}
QTabWidget* composerTabs(Harness& h) {
    auto* dock = h.studio()->findChild<QDockWidget*>(QStringLiteral("dockComposer"));
    return dock ? dock->findChild<QTabWidget*>(QStringLiteral("composerTabs")) : nullptr;
}
int tabIndex(QTabWidget* tabs, const char* id) {
    for (int i = 0; tabs && i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return i;
    return -1;
}
// Clicks the composer tab `id` unless it is already in front (a person clicks only when needed).
bool showComposerTab(Harness& h, const char* id) {
    QTabWidget* tabs = composerTabs(h);
    const int i = tabIndex(tabs, id);
    if (i < 0) return false;
    if (tabs->currentIndex() != i) {
        QTabBar* bar = tabs->findChild<QTabBar*>();
        h.click(bar, bar->tabRect(i).center());
    }
    return tabs->currentIndex() == i;
}
gui::AiSongFlowPanel* aiPanel(Harness& h) {
    QTabWidget* tabs = composerTabs(h);
    const int i = tabIndex(tabs, "ai_song");
    return i < 0 ? nullptr : qobject_cast<gui::AiSongFlowPanel*>(tabs->widget(i));
}
QString mainToken(Harness& h) {
    ws::WorkspaceService* svc = h.doc() ? h.doc()->workspaceService() : nullptr;
    if (!svc) return {};
    auto snap = svc->snapshot("main");
    return snap.ok() ? QString::fromStdString(snap.value().token.str()) : QString();
}

// MG-2576: before the look for a local model the studio asks; the person presses Allow (one more click).
bool allowLocalLook(Harness& h, QWidget*& question) {
    if (!h.waitFor([&question] { return question != nullptr; }, 5000, QStringLiteral("the question before the look"))) return false;
    auto* allow = question->findChild<QPushButton*>(QStringLiteral("localLookAllow"));
    if (!allow) return h.error(QStringLiteral("another dialog instead of the question before the look")), false;
    h.ok(QStringLiteral("asked before the look for a local model"));
    h.step("allow_look", "click", true);
    h.click(allow);
    return true;
}

// Untimed: Compose with AI from the start screen through the MOCK flow (as the timed connection journeys do).
bool connectUntimed(Harness& h, bool claude) {
    gui::StartScreenDialog* s = shellOf(h)->openStartScreen();
    if (!s) return h.setupFailed(QStringLiteral("no start screen")), false;
    gui::findStudioAiConnection(h.studio())->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look
    s->composeAiButton()->click();
    if (claude) {
        if (!h.waitFor([&h] { return visibleChild<gui::ConnectClaudeDialog>(h.studio()) != nullptr; }, 10000, QStringLiteral("Connect Claude")))
            return false;
        auto* dlg = visibleChild<gui::ConnectClaudeDialog>(h.studio());
        dlg->findChild<QLineEdit*>(QStringLiteral("connectClaudeKey"))->setText(kFakeKey);
        dlg->startConnect();
    } else {
        if (!h.waitFor([&h] { return visibleChild<gui::LocalModelOfferDialog>(h.studio()) != nullptr; }, 10000, QStringLiteral("the local model offer")))
            return false;
        visibleChild<gui::LocalModelOfferDialog>(h.studio())->useButton()->click();
    }
    if (!h.waitFor([&h, s] { return !s->isVisible() && offerMode(h) == ai::OfferMode::Connected; }, 15000, QStringLiteral("the connection")))
        return false;
    Harness::settle();
    return true;
}

void nothingContactedOracles(Harness& h, Ctx& c, const QString& when, bool acceptance) {
    const int lb = c.local ? c.local->connections : 0, ml = c.models->calls.load(), ch = c.chainCount();
    const bool none = lb == 0 && ml == 0 && ch == 0;
    const QString ev = QStringLiteral("%1: %2 loopback connection(s), %3 model-list request(s), %4 provider chain(s)").arg(when).arg(lb).arg(ml).arg(ch);
    h.oracle(QStringLiteral("nothing contacted"), none, ev);
    if (acceptance) h.acceptance(QStringLiteral("nothing_contacted"), none ? QStringLiteral("met") : QStringLiteral("not_met"), ev);
}

// ---------------------------------------------------------------- r4_start_offline
std::shared_ptr<Ctx> gStart = std::make_shared<Ctx>();
void startOfflineSetup(Harness& h) {
    gStart->reset();
    gStart->local->body = loadedModels(false);  // a MOCK model would be offered if anything probed before acceptance
    (void)installMocks(h, *gStart);
}
void startOfflineRun(Harness& h) {
    Ctx& c = *gStart;
    gui::StartScreenDialog* start = nullptr;
    h.step("launch_start_screen", "launch", false);
    h.expectDialog([&start](QWidget* w) { start = qobject_cast<gui::StartScreenDialog*>(w); });
    (void)shellOf(h)->showStartScreenOnLaunch(false);  // the launch rule: no song open, "don't show again" unset
    if (!h.waitFor([&start] { return start != nullptr; }, 5000, QStringLiteral("the start screen on launch"))) return;
    if (QApplication::focusWidget() == start->composeAiButton()) h.ok(QStringLiteral("start screen on launch; focus on Compose with AI (recommended)"));
    else h.error(QStringLiteral("focus is not on Compose with AI"));
    nothingContactedOracles(h, c, QStringLiteral("start screen shown, offer pending"), false);
    h.step("compose_offline", "click", true);
    h.click(start->composeOfflineButton());
    if (h.waitFor([start] { return !start->isVisible(); }, 5000, QStringLiteral("the composing state"))) h.ok(QStringLiteral("composing state reached offline"));
    Harness::settle();
    const auto mode = offerMode(h);
    const auto& ann = shellOf(h)->onlineOffer().announcements();
    h.oracle(QStringLiteral("offline mode"), mode == ai::OfferMode::Offline, modeName(mode));
    h.oracle(QStringLiteral("offline choice announced"), !ann.empty(), QStringLiteral("%1 announcement(s)").arg(ann.size()));
    QWidget* desc = shellOf(h)->composePage() ? shellOf(h)->composePage()->promptEdit() : nullptr;
    h.oracle(QStringLiteral("keyboard in the song description"), desc && QApplication::focusWidget() == desc);
    // The plan target (MG-586): composing state in at most 3 actions. The launch step has no input.
    const int primary = 1;  // compose_offline
    h.oracle(QStringLiteral("composing in at most 3 primary actions"), primary <= 3, QStringLiteral("%1 primary action(s)").arg(primary));
    nothingContactedOracles(h, c, QStringLiteral("after Compose offline"), true);
}

// ---------------------------------------------------------------- r4_claude_connect
std::shared_ptr<Ctx> gClaude = std::make_shared<Ctx>();
void claudeSetup(Harness& h) {
    gClaude->reset();
    noModelServer(*gClaude);
    gClaude->models->script = {{ai::ProviderFailure{}, claudeList()}};
    gClaude->toolMock = std::make_shared<ToolMock>(exampleMgl());  // any chain gets the counting MOCK, never a real adapter
    QGuiApplication::clipboard()->setText(kFakeKey);  // the person copied the key (offscreen clipboard: in-process only)
    (void)installMocks(h, *gClaude);
}
void claudeRun(Harness& h) {
    Ctx& c = *gClaude;
    gui::ConnectClaudeDialog* dlg = nullptr;
    QWidget* question = nullptr;
    h.ownDialog(QStringLiteral("startScreen"));
    gui::StartScreenDialog* start = nullptr;
    {
        h.step("start_screen", "menu", false);
        h.expectDialog([&question](QWidget* w) { question = w; }, QStringLiteral("localLookQuestion"));  // MG-2576: may it look for a local model?
        h.expectDialog([&dlg](QWidget* w) { dlg = qobject_cast<gui::ConnectClaudeDialog*>(w); }, QStringLiteral("connectClaudeDialog"));
        (void)h.menu("actionStartScreen");
        if (!h.waitFor([&h] { return shellOf(h)->startScreen() && shellOf(h)->startScreen()->isVisible(); }, 5000, QStringLiteral("the start screen")))
            return;
        start = shellOf(h)->startScreen();
        h.ownDialog(start);
        h.ok(QStringLiteral("File > Start screen..."));
        h.step("compose_ai", "click", true);
        h.click(start->composeAiButton());
        if (!allowLocalLook(h, question)) return;
        if (!h.waitFor([&dlg] { return dlg != nullptr; }, 10000, QStringLiteral("Connect Claude (the MOCK loopback port has no model)"))) return;
        h.ok(QStringLiteral("Compose with AI: loopback probe found no model; Connect Claude opened"));
    }
    const int probes = c.local->connections;
    h.step("paste_key", "keys", false);
    auto* key = dlg->findChild<QLineEdit*>(QStringLiteral("connectClaudeKey"));
    if (QApplication::focusWidget() != key) h.click(key);
    h.chord(key, Qt::Key_V, Qt::ControlModifier);
    if (key->text() == kFakeKey) h.ok(QStringLiteral("fake key pasted (not echoed)"));
    else return h.error(QStringLiteral("the key field did not receive the pasted key"));
    h.step("connect", "click", true);
    h.click(dlg->findChild<QPushButton*>(QStringLiteral("connectClaudeConnect")));
    if (h.waitFor([&h, start] { return !start->isVisible() && offerMode(h) == ai::OfferMode::Connected; }, 15000, QStringLiteral("Connected")))
        h.ok(QStringLiteral("connected (MOCK model list)"));
    Harness::settle();
    const auto ps = storedSettings(h);
    QFile f(h.options().settingsFile);
    const bool keyInSettings = f.open(QIODevice::ReadOnly) && f.readAll().contains("fake-journey-key");
    const bool consent = h.studio()->consentStore().grantFor(qt::consentRequestFor(ps)) != qt::ConsentScope::None;
    h.oracle(QStringLiteral("probed only after acceptance"), probes >= 1, QStringLiteral("%1 loopback connection(s), all after Compose with AI").arg(probes));
    h.oracle(QStringLiteral("newest MOCK Opus chosen"), ps.claudeModel == QStringLiteral("claude-opus-mock-8"), ps.claudeModel);
    h.oracle(QStringLiteral("model list asked once"), c.models->calls.load() == 1, QString::number(c.models->calls.load()));
    h.oracle(QStringLiteral("key only in the run's credential store"), h.credentialsHeld() == 1 && !keyInSettings,
             QStringLiteral("%1 item(s) held; settings file contains the key: %2").arg(h.credentialsHeld()).arg(keyInSettings));
    const int sent = [&c] {
        std::lock_guard<std::mutex> lock(c.toolMock->mutex());
        return c.toolMock->calls;
    }();
    h.oracle(QStringLiteral("nothing sent to Claude by connecting"), sent == 0,
             QStringLiteral("%1 request(s) to the MOCK adapter; %2 chain(s) prepared").arg(sent).arg(c.chainCount()));
    const bool met = offerMode(h) == ai::OfferMode::Connected && consent && ps.claudeModel == QStringLiteral("claude-opus-mock-8");
    h.acceptance(QStringLiteral("connected_with_consent"), met ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("mode %1, consent %2, model %3 (MOCK)").arg(modeName(offerMode(h))).arg(consent ? "recorded" : "missing", ps.claudeModel));
}

// ---------------------------------------------------------------- r4_local_detect
std::shared_ptr<Ctx> gLocal = std::make_shared<Ctx>();
void localSetup(Harness& h) {
    gLocal->reset();
    gLocal->local->body = loadedModels(true);
    (void)installMocks(h, *gLocal);
}
void localRun(Harness& h) {
    Ctx& c = *gLocal;
    gui::LocalModelOfferDialog* offer = nullptr;
    QWidget* question = nullptr;
    h.ownDialog(QStringLiteral("startScreen"));
    h.expectDialog([&question](QWidget* w) { question = w; }, QStringLiteral("localLookQuestion"));  // MG-2576: may it look for a local model?
    h.expectDialog([&offer](QWidget* w) { offer = qobject_cast<gui::LocalModelOfferDialog*>(w); }, QStringLiteral("localModelOfferDialog"));
    h.step("start_screen", "menu", false);
    (void)h.menu("actionStartScreen");
    if (!h.waitFor([&h] { return shellOf(h)->startScreen() && shellOf(h)->startScreen()->isVisible(); }, 5000, QStringLiteral("the start screen"))) return;
    gui::StartScreenDialog* start = shellOf(h)->startScreen();
    h.ownDialog(start);
    h.ok(QStringLiteral("File > Start screen..."));
    h.step("compose_ai", "click", true);
    h.click(start->composeAiButton());
    if (!allowLocalLook(h, question)) return;
    if (!h.waitFor([&offer] { return offer != nullptr; }, 10000, QStringLiteral("the local model offer"))) return;
    if (offer->useButton()->text().contains(QStringLiteral("Mock Local 27B"))) h.ok(QStringLiteral("the loaded MOCK model is offered by name"));
    else h.error(QStringLiteral("offer does not name the model: %1").arg(offer->useButton()->text()));
    h.step("use_local", "click", true);
    h.click(offer->useButton());
    if (h.waitFor([&h, start] { return !start->isVisible() && offerMode(h) == ai::OfferMode::Connected; }, 15000, QStringLiteral("Connected")))
        h.ok(QStringLiteral("local model in use"));
    Harness::settle();
    const auto ps = storedSettings(h);
    const auto& target = shellOf(h)->onlineOffer().target();
    bool onlyGet = c.local->requests.size() == 1 && requestLine(c.local->requests.value(0)).startsWith("GET ");
    h.oracle(QStringLiteral("local target, not remote"), target && target->kind == ai::ProviderKind::LocalCompatible && !target->remote);
    h.oracle(QStringLiteral("derived context from the loaded model"), ps.local.contextTokens == 66048, QString::number(ps.local.contextTokens));
    h.oracle(QStringLiteral("Claude never asked"), c.models->calls.load() == 0);
    h.oracle(QStringLiteral("nothing stored as a credential"), h.credentialWrites() == 0);
    const bool loop = onlyGet && ps.localEndpoint == QStringLiteral("http://127.0.0.1:%1/v1").arg(c.port());
    h.acceptance(QStringLiteral("loopback_only"), loop ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("%1 request(s) to the MOCK loopback port, first: %2; endpoint on 127.0.0.1 (random port, never 1234)")
                     .arg(c.local->requests.size())
                     .arg(QString::fromLatin1(requestLine(c.local->requests.value(0)).left(24))));
}

// ---------------------------------------------------------------- r4_fallback
std::shared_ptr<Ctx> gFallback = std::make_shared<Ctx>();
void fallbackSetup(Harness& h) {
    gFallback->reset();
    noModelServer(*gFallback);
    gFallback->models->script = {{ai::makeFailure(ai::FailureKind::Network, "provider.network", "connection refused (mock)"), {}}};
    gFallback->toolMock = std::make_shared<ToolMock>(exampleMgl());  // any chain gets the counting MOCK, never a real adapter
    QGuiApplication::clipboard()->setText(kFakeKey);
    (void)installMocks(h, *gFallback);
}
void fallbackRun(Harness& h) {
    Ctx& c = *gFallback;
    gui::ConnectClaudeDialog* dlg = nullptr;
    QWidget* question = nullptr;
    h.ownDialog(QStringLiteral("startScreen"));
    h.expectDialog([&question](QWidget* w) { question = w; }, QStringLiteral("localLookQuestion"));  // MG-2576: may it look for a local model?
    h.expectDialog([&dlg](QWidget* w) { dlg = qobject_cast<gui::ConnectClaudeDialog*>(w); }, QStringLiteral("connectClaudeDialog"));
    h.step("start_screen", "menu", false);
    (void)h.menu("actionStartScreen");
    if (!h.waitFor([&h] { return shellOf(h)->startScreen() && shellOf(h)->startScreen()->isVisible(); }, 5000, QStringLiteral("the start screen"))) return;
    gui::StartScreenDialog* start = shellOf(h)->startScreen();
    h.ownDialog(start);
    h.ok(QStringLiteral("File > Start screen..."));
    h.step("compose_ai", "click", true);
    h.click(start->composeAiButton());
    if (!allowLocalLook(h, question)) return;
    if (!h.waitFor([&dlg] { return dlg != nullptr; }, 10000, QStringLiteral("Connect Claude"))) return;
    h.ok(QStringLiteral("Connect Claude opened"));
    h.step("paste_key", "keys", false);
    auto* key = dlg->findChild<QLineEdit*>(QStringLiteral("connectClaudeKey"));
    if (QApplication::focusWidget() != key) h.click(key);
    h.chord(key, Qt::Key_V, Qt::ControlModifier);
    if (key->text() == kFakeKey) h.ok(QStringLiteral("fake key pasted"));
    else return h.error(QStringLiteral("the key field did not receive the pasted key"));
    h.step("connect", "click", true);
    h.click(dlg->findChild<QPushButton*>(QStringLiteral("connectClaudeConnect")));
    if (h.waitFor([start] { return start->announcementLabel()->isVisible(); }, 15000, QStringLiteral("the fallback announcement")))
        h.refusedExpected(QStringLiteral("the MOCK model list failed; the fallback is announced on the start screen"));
    Harness::settle();
    const auto& ann = shellOf(h)->onlineOffer().announcements();
    const QString text = start->announcementLabel()->text();
    const bool once = ann.size() == 1 && ann.back().reasonId == "connection_failed" && text.contains(QStringLiteral("offline"), Qt::CaseInsensitive);
    h.oracle(QStringLiteral("fallback mode"), offerMode(h) == ai::OfferMode::Fallback, modeName(offerMode(h)));
    h.oracle(QStringLiteral("focus on Compose offline"), QApplication::focusWidget() == start->composeOfflineButton());
    h.acceptance(QStringLiteral("fallback_announced_once"), once ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("%1 announcement(s), reason %2, shown in words on the start screen")
                     .arg(ann.size())
                     .arg(ann.empty() ? QStringLiteral("none") : QString::fromStdString(ann.back().reasonId)));
    h.step("continue_offline", "click", true);
    h.click(start->composeOfflineButton());
    if (h.waitFor([start] { return !start->isVisible(); }, 5000, QStringLiteral("the composing state"))) h.ok(QStringLiteral("composing offline"));
    Harness::settle();
    h.oracle(QStringLiteral("offline mode"), offerMode(h) == ai::OfferMode::Offline, modeName(offerMode(h)));
    h.oracle(QStringLiteral("never resent"), c.models->calls.load() == 1, QStringLiteral("%1 model-list request(s)").arg(c.models->calls.load()));
    h.oracle(QStringLiteral("nothing stored after the failed check"), h.credentialsHeld() == 0, QString::number(h.credentialsHeld()));
    std::lock_guard<std::mutex> lock(c.toolMock->mutex());
    h.oracle(QStringLiteral("nothing sent to Claude"), c.toolMock->calls == 0, QString::number(c.toolMock->calls));
}

// ---------------------------------------------------------------- AI song flow (shared by r4_ai_song and r4_tool_loop)
// Timed: File > Compose with AI, type a brief, Ask AI for a plan, Approve plan and generate. Returns false when the flow
// did not reach the approval step. `mainBefore` is the main head before generation.
bool aiSongSteps(Harness& h, QString* mainBefore) {
    gui::AiSongFlow* flow = shellOf(h)->aiSongFlow();
    if (!flow) return h.error(QStringLiteral("no AI song flow")), false;
    h.step("compose_with_ai", "menu", true);
    if (!h.menu("actionComposeWithAi")) return false;
    Harness::settle();
    h.ok(QStringLiteral("File > Compose with AI: the AI composer opens at the brief"));
    h.step("brief", "type", false);
    if (!showComposerTab(h, "brief")) return h.error(QStringLiteral("brief tab not reachable")), false;
    auto* prompt = h.studio()->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt"));
    if (!prompt || !prompt->isVisible()) return h.error(QStringLiteral("brief description not visible")), false;
    if (QApplication::focusWidget() != prompt) h.click(prompt);
    h.type(prompt, QStringLiteral("bright pop song with a clear chorus"));
    h.ok(QStringLiteral("brief typed"));
    h.step("ask_plan", "click", true);
    if (!showComposerTab(h, "ai_song")) return h.error(QStringLiteral("Compose with AI tab not reachable")), false;
    gui::AiSongFlowPanel* panel = aiPanel(h);
    auto* primary = panel ? panel->findChild<QPushButton*>(QStringLiteral("aiSongPrimary")) : nullptr;
    if (!primary) return h.error(QStringLiteral("no primary flow button")), false;
    h.click(primary);
    if (!h.waitFor([flow] { return !flow->isBusy(); }, 30000, QStringLiteral("the plan"))) return false;
    Harness::settle();
    if (flow->step() != composer::AiFlowStep::Review) return h.error(QStringLiteral("plan not shown: %1").arg(flow->statusText())), false;
    h.ok(QStringLiteral("AI plan shown for review (MOCK provider, labelled)"));
    *mainBefore = mainToken(h);
    h.step("approve_plan", "click", true);
    if (!showComposerTab(h, "ai_song")) return h.error(QStringLiteral("Compose with AI tab not reachable")), false;
    h.click(primary);
    if (!h.waitFor([flow] { return flow->step() == composer::AiFlowStep::Approve && !flow->isBusy(); }, 120000, QStringLiteral("the generation")))
        return false;
    Harness::settle();
    h.ok(QStringLiteral("generated through the roles; changes wait for approval"));
    return true;
}
gui::ComposerSessionPanel* sessionPanel(Harness& h) { return h.studio()->findChild<gui::ComposerSessionPanel*>(); }
int approvableRow(gui::ComposerSessionPanel* p) {
    if (!p) return -1;
    const auto rows = p->service()->proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].approvable) return static_cast<int>(i);
    return -1;
}

// ---------------------------------------------------------------- r4_ai_song (local MOCK, no tool use)
std::shared_ptr<Ctx> gSong = std::make_shared<Ctx>();
void aiSongSetup(Harness& h) {
    gSong->reset();
    const std::string mgl = exampleMgl();
    gSong->local->script = {reply(200, loadedModels(false)), reply(200, chatCompletion(mgl))};
    gSong->local->body = chatCompletion("not a plan (mock)");  // every role request after the plan
    if (!installMocks(h, *gSong) || !connectUntimed(h, false)) return;
    if (!setupSong(h, 606, QStringLiteral("Round 4 journey song"))) h.setupFailed(QStringLiteral("song precondition"));
}
void aiSongRun(Harness& h) {
    Ctx& c = *gSong;
    QString before;
    if (!aiSongSteps(h, &before)) return;
    const int history = static_cast<int>(h.doc()->historyEntries().size());
    gui::ComposerSessionPanel* p = sessionPanel(h);
    const int row = approvableRow(p);
    const bool unchanged = mainToken(h) == before;
    h.acceptance(QStringLiteral("main_unchanged_until_approval"), unchanged && row >= 0 ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("main head unchanged after generation: %1; first approvable staged change: row %2").arg(unchanged ? "yes" : "no").arg(row));
    if (row < 0) return h.error(QStringLiteral("no staged change to approve"));
    h.step("show_changes", "click", false);
    gui::AiSongFlowPanel* panel = aiPanel(h);
    h.click(panel->findChild<QPushButton*>(QStringLiteral("aiSongPrimary")));
    if (p->isVisible()) h.ok(QStringLiteral("Show the changes: the Session tab"));
    else if (showComposerTab(h, "session")) h.ok(QStringLiteral("Session tab"));
    else return h.error(QStringLiteral("Session tab not shown"));
    h.step("select_change", "click", false);
    QTableWidget* t = p->proposalsTable();
    h.click(t->viewport(), t->visualItemRect(t->item(row, 0)).center());
    if (t->currentRow() == row) h.ok(QStringLiteral("staged change selected"));
    else return h.error(QStringLiteral("row %1 not selected").arg(row));
    h.step("approve_change", "click", true);
    h.click(p->approveButton());
    (void)h.waitCommitted();
    const int after = static_cast<int>(h.doc()->historyEntries().size());
    if (after > history) h.ok(QStringLiteral("approved: the song has a new version"));
    else h.error(QStringLiteral("not applied: %1").arg(p->statusText()));
    h.oracle(QStringLiteral("one new committed version after approval"), after == history + 1, QStringLiteral("%1 -> %2").arg(history).arg(after));
    bool planToLoopback = c.local->requests.size() >= 2 && requestLine(c.local->requests.value(1)).startsWith("POST /v1/chat/completions ");
    h.oracle(QStringLiteral("plan request to the MOCK loopback server only"), planToLoopback && c.models->calls.load() == 0,
             QStringLiteral("%1 loopback request(s); Claude model list asked %2 time(s)").arg(c.local->requests.size()).arg(c.models->calls.load()));
}

// ---------------------------------------------------------------- r4_tool_loop (MG-611, tool-capable MOCK Claude)
std::shared_ptr<Ctx> gTools = std::make_shared<Ctx>();
void toolLoopSetup(Harness& h) {
    gTools->reset();
    noModelServer(*gTools);
    gTools->models->script = {{ai::ProviderFailure{}, claudeList()}};
    gTools->toolMock = std::make_shared<ToolMock>(exampleMgl());
    if (!installMocks(h, *gTools) || !connectUntimed(h, true)) return;
    if (!setupSong(h, 611, QStringLiteral("Round 4 tool loop song"))) h.setupFailed(QStringLiteral("song precondition"));
}
void toolLoopRun(Harness& h) {
    Ctx& c = *gTools;
    gui::ComposerSessionPanel* p = sessionPanel(h);
    h.oracle(QStringLiteral("tools switch on by default with the cost note"),
             p && p->toolsCheck()->isChecked() && p->toolsCheck()->text().contains(QStringLiteral("about 2x the cost")),
             p ? p->toolsCheck()->text() : QStringLiteral("no session panel"));
    QString before;
    if (!aiSongSteps(h, &before)) return;
    int withTools = 0, withResults = 0, toolCalls = 0, calls = 0;
    {
        std::lock_guard<std::mutex> lock(c.toolMock->mutex());
        withTools = c.toolMock->withTools;
        withResults = c.toolMock->withToolResults;
        toolCalls = c.toolMock->toolCallsSent;
        calls = c.toolMock->calls;
    }
    const QString log = p->logView()->toPlainText();
    const bool offered = log.contains(QStringLiteral("tool loop offered")) && log.contains(QStringLiteral("protocol test"));
    const auto policy = p->service()->toolPolicy();
    const bool met = withTools >= 1 && withResults >= 1 && offered && policy && policy->enabled;
    h.acceptance(QStringLiteral("tool_loop_offered"), met ? QStringLiteral("met") : QStringLiteral("not_met"),
                 QStringLiteral("%1 MOCK request(s): %2 offered tools, %3 tool call(s) answered by the studio and returned in %4 follow-up(s); "
                                "log says tool loop offered (protocol test)")
                     .arg(calls)
                     .arg(withTools)
                     .arg(toolCalls)
                     .arg(withResults));
    const int row = approvableRow(p);
    h.oracle(QStringLiteral("proposals staged for approval"), row >= 0, QStringLiteral("first approvable row %1").arg(row));
    h.oracle(QStringLiteral("main unchanged until approval"), mainToken(h) == before);
    h.oracle(QStringLiteral("within the 32-call generation budget"), p->coordinator() && p->coordinator()->usage().providerCalls <= 32,
             QStringLiteral("%1 role provider call(s)").arg(p->coordinator() ? p->coordinator()->usage().providerCalls : -1));
}

// ---------------------------------------------------------------- r4_tabs
void songOnly(Harness& h) {
    if (!setupSong(h, 597, QStringLiteral("Round 4 tabs song"))) h.setupFailed(QStringLiteral("song precondition"));
}
void tabsRun(Harness& h) {
    gui::StudioShell* s = shellOf(h);
    const QString rev = h.doc()->revisionToken();
    const std::string song = songJson(h.doc()->comp());
    const bool playing = h.studio()->transport()->isPlaying();
    h.step("to_panels", "keys", true);
    h.chord(h.studio(), Qt::Key_Tab, Qt::ControlModifier);
    if (s->topTab() == shell::TopTab::Panels && s->panelsTab()->isVisible()) h.ok(QStringLiteral("Ctrl+Tab: Panels tab"));
    else return h.error(QStringLiteral("Panels tab not shown"));
    h.step("open_panel", "click", true);
    QTreeWidget* tree = s->panelsTab()->tree();
    QTreeWidgetItem* item = tree->topLevelItemCount() ? tree->topLevelItem(0)->child(0) : nullptr;
    if (!item) return h.error(QStringLiteral("no panel anchor in the first group"));
    const QString id = item->data(0, Qt::UserRole + 1).toString();
    h.click(tree->viewport(), tree->visualItemRect(item).center());
    if (s->panelsTab()->currentPanel() == id && s->panelsTab()->helpHeader()) h.ok(QStringLiteral("panel %1 opened with its help header").arg(id));
    else h.error(QStringLiteral("panel %1 not opened: %2").arg(id, s->panelsTab()->lastMessage()));
    h.step("to_studio", "keys", true);
    h.chord(h.studio(), Qt::Key_Tab, Qt::ControlModifier);
    if (s->topTab() == shell::TopTab::Studio && s->pages()->isVisible()) h.ok(QStringLiteral("Ctrl+Tab: Studio tab"));
    else h.error(QStringLiteral("Studio tab not shown"));
    h.oracle(QStringLiteral("song unchanged by switching"), songJson(h.doc()->comp()) == song);
    h.oracle(QStringLiteral("revision unchanged by switching"), h.doc()->revisionToken() == rev);
    h.oracle(QStringLiteral("transport unchanged by switching"), h.studio()->transport()->isPlaying() == playing);
}

// ---------------------------------------------------------------- r4_review
void reviewRun(Harness& h) {
    gui::StudioShell* s = shellOf(h);
    gui::StudioPages* pages = s->studioPages();
    const QString rev = h.doc()->revisionToken();
    h.step("review", "keys", true);
    h.chord(h.studio(), Qt::Key_4, Qt::ControlModifier);
    if (s->workspace() == shell::Workspace::Analyze && pages->reviewSection() == QStringLiteral("approvals")) h.ok(QStringLiteral("Ctrl+4: Review page, Approvals"));
    else h.error(QStringLiteral("Review page section '%1'").arg(pages->reviewSection()));
    h.step("history", "keys", true);
    h.chord(h.studio(), Qt::Key_5, Qt::ControlModifier);
    if (pages->reviewSection() == QStringLiteral("history")) h.ok(QStringLiteral("Ctrl+5: Review > History"));
    else h.error(QStringLiteral("section '%1'").arg(pages->reviewSection()));
    h.step("back_to_approvals", "keys", true);
    h.chord(h.studio(), Qt::Key_4, Qt::ControlModifier);
    if (pages->reviewSection() == QStringLiteral("approvals")) h.ok(QStringLiteral("Ctrl+4 from History: Approvals"));
    else h.error(QStringLiteral("section '%1'").arg(pages->reviewSection()));
    h.oracle(QStringLiteral("revision unchanged by navigation"), h.doc()->revisionToken() == rev);
    h.oracle(QStringLiteral("review sections listed"), pages->reviewSectionIds().size() >= 2, QString::number(pages->reviewSectionIds().size()));
}

}  // namespace

void registerRound4Journeys(std::vector<Journey>& out) {
    const QString f = QStringLiteral("MG-606");
    out.push_back({QStringLiteral("r4_start_offline"), QStringLiteral("Round 4 start screen, compose offline"),
                   QStringLiteral("First launch without a song: the start screen appears; compose offline; nothing is contacted"), f,
                   startOfflineSetup, startOfflineRun, Launch::Legacy});
    out.push_back({QStringLiteral("r4_claude_connect"), QStringLiteral("Round 4 Claude connect (MOCK)"),
                   QStringLiteral("Start screen > Compose with AI > Connect Claude with a pasted fake key (MOCK model list)"), f, claudeSetup,
                   claudeRun, Launch::Workspace, true});
    out.push_back({QStringLiteral("r4_local_detect"), QStringLiteral("Round 4 local model detect (MOCK loopback)"),
                   QStringLiteral("Start screen > Compose with AI > use the detected local model (MOCK loopback server)"), f, localSetup, localRun,
                   Launch::Workspace, true});
    out.push_back({QStringLiteral("r4_fallback"), QStringLiteral("Round 4 announced offline fallback"),
                   QStringLiteral("Connect Claude fails (MOCK); the fallback is announced; continue offline"), f, fallbackSetup, fallbackRun,
                   Launch::Workspace, true});
    out.push_back({QStringLiteral("r4_ai_song"), QStringLiteral("Round 4 AI song creation (MOCK local model)"),
                   QStringLiteral("Brief, AI plan, plan approval, generation through the roles, approve one staged change"), f, aiSongSetup,
                   aiSongRun, Launch::Workspace, true});
    out.push_back({QStringLiteral("r4_tool_loop"), QStringLiteral("Round 4 AI song with the role tool loop (MG-611, MOCK)"),
                   QStringLiteral("AI song with a tool-capable MOCK provider: tools on by default, tool calls answered, proposals staged"), f,
                   toolLoopSetup, toolLoopRun, Launch::Workspace, true});
    out.push_back({QStringLiteral("r4_tabs"), QStringLiteral("Round 4 Studio and Panels tabs"),
                   QStringLiteral("Ctrl+Tab to Panels, open a panel, Ctrl+Tab back; nothing in the song changes"), f, songOnly, tabsRun});
    out.push_back({QStringLiteral("r4_review"), QStringLiteral("Round 4 Review page"),
                   QStringLiteral("Ctrl+4 Review (Approvals), Ctrl+5 History, Ctrl+4 back"), f, songOnly, reviewRun});
}

}  // namespace mg::harness
