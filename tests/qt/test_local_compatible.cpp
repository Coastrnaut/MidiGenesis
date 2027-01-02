// MG-178 local OpenAI-compatible server (LM Studio and similar): model discovery, large-model settings, optional
// token, and the remote-backend policy. Everything runs against 127.0.0.1 mock servers, an in-memory credential
// store and injected resolvers: no LM Studio installation, no model, no remote connection. Model ids below are
// synthetic test strings; a mock reply is never a real model result (the real run is MG-181).
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

#include <map>
#include <optional>

#include <QElapsedTimer>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kToken = "lmstudio-token-test-0000000";
const QByteArray kLocalOk = R"({"id":"c1","model":"test-model-b","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}],"usage":{"prompt_tokens":5,"completion_tokens":1}})";

LlmEndpointConfig localFor(const MockHttpServer& s, const QString& model = "test-model-b") {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = model;
    c.timeoutMs = 5000;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
StructuredRequest req(const std::string& text = "hello", int maxTokens = 64) {
    StructuredRequest r;
    r.turns = {{"user", text}};
    r.maxTokens = maxTokens;
    return r;
}
QByteArray modelList(int n) {
    QJsonArray data;
    for (int i = 0; i < n; ++i) data.append(QJsonObject{{"id", QString("test-model-%1").arg(i)}, {"object", "model"}});
    return QJsonDocument(QJsonObject{{"object", "list"}, {"data", data}}).toJson(QJsonDocument::Compact);
}

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        const auto v = validateStoredSecret(t, s);  // MG-4613: the check of the real stores
        if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

// A closed loopback port that no parallel test can be handed: mock servers ask for port 0, which the OS picks from its
// ephemeral range (Windows and macOS 49152-65535, Linux 32768-60999), so a port found free below 32768 is never given to
// them. A connection to it is refused at once on every platform. Two earlier forms failed: a port freed after
// QTcpServer::listen could be reused at once by a parallel test's mock server, which accepted and never answered
// (macos-ci: Timeout after 10 s); a socket bound and never listening is refused on Linux but silently dropped by
// Darwin/BSD (SYN ignored, Timeout every run on macOS).
class RefusingPort {
public:
    RefusingPort() {
        for (quint16 p = 20000; p < 32000 && port_ == 0; ++p) {
            QTcpServer probe;
            if (probe.listen(QHostAddress::LocalHost, p)) {
                probe.close();
                port_ = p;
                mg::ai::registerPlantedStandInPort(p);  // MG-3774: a planted (refusing) stand-in, not a live model
            }
        }
    }
    bool bound() const { return port_ != 0; }
    quint16 port() const { return port_; }

private:
    quint16 port_ = 0;
};
}  // namespace

class TestLocalCompatible : public QObject {
    Q_OBJECT
private slots:
    void lmStudioPresetHasNoModel();
    void listsModelsInServerOrder();
    void modelListEdgeCases();
    void chatUsesSelectedModel();
    void offlineMakesZeroConnections();
    void noServerRunningIsTyped();
    void refusedGetMakesOneAttempt();
    void tokenIsSentAndRedacted();
    void tokenTargetAndSource();
    void tokenWriteRefusals();      // MG-4613 FR-002, FR-003
    void tokenOnlyToItsServer();    // MG-4613 FR-006
    void tokenMasked();             // MG-4613 FR-007
    void detectTokenOnlyItsPort();  // MG-4613 FR-006, MG-4734 FR-001 and FR-004 (detection)
    void configRangesAreValidated();
    void contextLimitRefusedBeforeSending();
    void unsupportedToolsAndSchemaRefused();
    void grammarSentOnlyWhenSupported();
    void structuredOutputAndToolsAreSent();
    void timeoutAboveMaximumRefusedAtSend();
    void remotePolicyRefusalsMakeNoConnection();
    void loopbackPostNeverUsesAProxy();
    void proxyVariablesAreIgnoredForThisComputer();
    void lanServerNeverUsesAProxy();  // MG-4072 AC-1
    void transportReportsWhatWasSent();
    void nonChatModelsAreLabeled();
    void reasoningContentIsNeverParsed();
    void truncatedBeforeAnswerIsTyped();
    void cutToolArgumentsAreTruncated();  // MG-1954
    void refusedToolCallHandsItsWordsOver();  // MG-5293
    void brokenUsageIsNotGiven();         // MG-5240
    void anErrorCanNameItsUsage();        // MG-5240
    void aRefusedAnswerKeepsItsCounts();  // MG-5240
    void reasoningCountDecidesNothing();  // MG-5240
    void noPriceAddsNoCost();             // MG-5240
};

// Synthetic reasoning-model reply in the shape the lead observed from a local server (content + hidden
// reasoning_content + completion_tokens_details.reasoning_tokens); the strings are test fixtures.
namespace {
const char* kHiddenReasoning = "HIDDEN-REASONING-TEXT-should-never-surface";
QByteArray reasoningReply(const QString& content, const QString& finish, int completion, int reasoning) {
    QJsonObject msg{{"role", "assistant"}, {"content", content}, {"reasoning_content", kHiddenReasoning}};
    QJsonObject usage{{"prompt_tokens", 20}, {"completion_tokens", completion}, {"total_tokens", 20 + completion},
                      {"completion_tokens_details", QJsonObject{{"reasoning_tokens", reasoning}}}};
    return QJsonDocument(QJsonObject{{"id", "c2"}, {"model", "test-reasoning-model"},
                                     {"choices", QJsonArray{QJsonObject{{"index", 0}, {"message", msg}, {"finish_reason", finish}}}},
                                     {"usage", usage}})
        .toJson(QJsonDocument::Compact);
}
}  // namespace

void TestLocalCompatible::nonChatModelsAreLabeled() {
    MockHttpServer srv;
    srv.body = R"({"object":"list","data":[{"id":"test-chat-model","object":"model"},{"id":"text-embedding-test-v1","object":"model"},{"id":"test-other","object":"model","type":"embeddings"}]})";
    std::atomic<bool> cancel{false};
    const auto r = listCompatibleModels(localFor(srv, ""), cancel);
    QVERIFY(r.ok);
    QCOMPARE(r.models.size(), size_t(3));  // everything the server reported, in order
    QCOMPARE(r.chatModels, std::vector<QString>{"test-chat-model"});
    QCOMPARE(r.entries.size(), size_t(3));
    QVERIFY(r.entries[0].chat);
    QVERIFY(!r.entries[1].chat);
    QVERIFY(r.entries[1].note.contains("embedding"));
    QVERIFY(!r.entries[2].chat);
}

void TestLocalCompatible::reasoningContentIsNeverParsed() {
    MockHttpServer srv;
    srv.body = reasoningReply(R"({"title":"x"})", "stop", 245, 189);
    auto r = OpenAiCompatibleProvider(localFor(srv)).send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string(R"({"title":"x"})"));  // content only
    QCOMPARE(r.usage.outputTokens, std::int64_t(245));
    QCOMPARE(r.usage.reasoningTokens, std::int64_t(189));
    // the hidden reasoning appears nowhere in what the adapter returns
    const std::string all = r.text + r.failure.message + r.model + r.requestId + r.stopReasonRaw;
    QVERIFY(all.find(kHiddenReasoning) == std::string::npos);
    // the budget ledger counts reasoning tokens (they are billed/used as output) and shows them separately
    MockHttpServer srv2;
    srv2.body = reasoningReply("ok", "stop", 245, 189);
    OpenAiCompatibleProvider p2(localFor(srv2));
    BudgetedProvider b(p2, {}, {});
    QVERIFY(b.send(req()).ok);
    QCOMPARE(b.ledger().totals().outputTokens, std::int64_t(245));
    QCOMPARE(b.ledger().totals().reasoningTokens, std::int64_t(189));
    QVERIFY(QString::fromStdString(b.ledger().summary()).contains("reasoning"));
    QVERIFY(!QString::fromStdString(b.ledger().summary()).contains(kHiddenReasoning));
}

void TestLocalCompatible::truncatedBeforeAnswerIsTyped() {
    MockHttpServer srv;
    srv.body = reasoningReply("", "length", 64, 64);  // the cap was spent on hidden reasoning
    const auto r = OpenAiCompatibleProvider(localFor(srv)).send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::LimitExceeded);
    QCOMPARE(r.failure.code, std::string("response.truncated"));
    QVERIFY(!r.failure.retryable);
    QVERIFY(QString::fromStdString(adviseFailure(r.failure).remediation).contains("output limit"));
    QVERIFY(r.usage.reported);  // spent tokens stay visible to the budget
    // MG-1293: the reported breakdown reaches the visible message
    QVERIFY(r.usage.reasoningReported);
    QVERIFY2(QString::fromStdString(r.failure.message).contains("64 of the 64 output tokens were reasoning tokens"),
             r.failure.message.c_str());
    // a truncated but non-empty answer is still returned (the caller decides), with the stop reason
    MockHttpServer partial;
    partial.body = reasoningReply("partial answer", "length", 64, 10);
    const auto p = OpenAiCompatibleProvider(localFor(partial)).send(req());
    QVERIFY(p.ok);
    QCOMPARE(p.stopReason, StopReason::MaxTokens);
}

// MG-1954: tool-call arguments cut off at the output limit ("length") get tool.arguments_truncated; the same bytes with
// a normal finish keep response.malformed. Loopback mock server only.
void TestLocalCompatible::cutToolArgumentsAreTruncated() {
    auto reply = [](const QString& finish) {
        QJsonObject fn{{"name", "suggest_chord"}, {"arguments", R"({"bar":)"}};
        QJsonObject call{{"id", "call_1"}, {"type", "function"}, {"function", fn}};
        QJsonObject msg{{"role", "assistant"}, {"content", ""}, {"tool_calls", QJsonArray{call}}};
        return QJsonDocument(QJsonObject{{"id", "c3"}, {"model", "test-model-b"},
                                         {"choices", QJsonArray{QJsonObject{{"index", 0}, {"message", msg}, {"finish_reason", finish}}}},
                                         {"usage", QJsonObject{{"prompt_tokens", 5}, {"completion_tokens", 64}}}})
            .toJson(QJsonDocument::Compact);
    };
    MockHttpServer cut;
    cut.body = reply("length");
    const auto r = OpenAiCompatibleProvider(localFor(cut)).send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.arguments_truncated"));
    QCOMPARE(r.failure.kind, FailureKind::LimitExceeded);
    QVERIFY(QString::fromStdString(r.failure.message).contains("output limit"));
    MockHttpServer bad;
    bad.body = reply("tool_calls");
    const auto m = OpenAiCompatibleProvider(localFor(bad)).send(req());
    QVERIFY(!m.ok);
    QCOMPARE(m.failure.code, std::string("response.malformed"));
    QCOMPARE(m.failure.message, std::string("tool call arguments are not valid JSON"));
}

// MG-5293 FR-007a: an answer refused for its tool calls hands over its text, the calls read so far and the raw part of the bad one.
void TestLocalCompatible::refusedToolCallHandsItsWordsOver() {
    const auto call = [](const char* id, const char* name, const char* arguments) {
        return QJsonObject{{"id", id}, {"type", "function"}, {"function", QJsonObject{{"name", name}, {"arguments", arguments}}}};
    };
    const auto answer = [](const char* finish, const QJsonArray& calls) {
        const QJsonObject msg{{"role", "assistant"}, {"content", "The first bars"}, {"reasoning_content", "PRIVATEWORD"}, {"tool_calls", calls}};
        MockHttpServer srv;
        srv.body = QJsonDocument(QJsonObject{{"id", "c4"}, {"model", "test-model-b"},
                                             {"choices", QJsonArray{QJsonObject{{"index", 0}, {"message", msg}, {"finish_reason", finish}}}},
                                             {"usage", QJsonObject{{"prompt_tokens", 5}, {"completion_tokens", 64}}}})
                       .toJson(QJsonDocument::Compact);
        return OpenAiCompatibleProvider(localFor(srv)).send(req());
    };
    const auto cut = answer("length", {call("t1", "set_tempo", R"({"bpm": 90})"), call("t2", "set_key", R"({"key": "D)")});
    QCOMPARE(cut.failure.code, std::string("tool.arguments_truncated"));
    QVERIFY(cut.text.empty() && cut.toolCalls.empty());
    QCOMPARE(cut.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}\n\nset_key\n{\"key\": \"D"));
    const auto twice = answer("tool_calls", {call("t1", "set_tempo", R"({"bpm":90})"), call("t1", "set_key", "{}")});
    QVERIFY(!twice.ok && twice.text.empty() && twice.toolCalls.empty());
    QCOMPARE(twice.refusedText, std::string("The first bars\n\nset_tempo\n{\"bpm\":90}\n\nset_key\n{}"));
}

// MG-5240 FR-004: an answer with a usage that can't be read in full. The stand-in's model has a price in this test, so a limit counts
// it as a paid address; how the usage is read is the same for every address.
void TestLocalCompatible::brokenUsageIsNotGiven() {
    PriceTable prices;
    QVERIFY(prices.set(ModelPrice{"test-model-b", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    const auto q = [] {
        auto r = req("hello", 64);
        r.model = "test-model-b";
        return r;
    }();
    const PreflightEstimate worst = preflightEstimate(q, prices, "test-model-b");
    struct Case {
        const char* usage;
        bool given;
        std::int64_t in, out;  // the good counts
    };
    for (const Case& c : {Case{R"({"prompt_tokens":5,"completion_tokens":1})", true, 5, 1}, Case{R"({"prompt_tokens":5,"completion_tokens":0})", true, 5, 0},
                          Case{R"({"completion_tokens":7})", false, 0, 7}, Case{R"({"prompt_tokens":5})", false, 5, 0}, Case{"{}", false, 0, 0},
                          Case{R"({"total_tokens":12})", false, 0, 0}, Case{R"({"prompt_tokens":0,"completion_tokens":7})", false, 0, 7},
                          Case{R"({"prompt_tokens":-3,"completion_tokens":7})", false, 0, 7}, Case{R"({"prompt_tokens":5,"completion_tokens":-1})", false, 5, 0},
                          Case{R"({"prompt_tokens":2.5,"completion_tokens":7})", false, 0, 7}, Case{R"({"prompt_tokens":5,"completion_tokens":"7"})", false, 5, 0},
                          Case{R"({"prompt_tokens":null,"completion_tokens":7})", false, 0, 7}, Case{R"({"prompt_tokens":5,"completion_tokens":null})", false, 5, 0},
                          Case{R"({"prompt_tokens":9000,"completion_tokens":null})", false, 9000, 0}, Case{R"({"completion_tokens":300})", false, 0, 300}}) {
        MockHttpServer server;
        server.body = kLocalOk;
        server.body.replace(R"({"prompt_tokens":5,"completion_tokens":1})", c.usage);
        OpenAiCompatibleProvider inner(localFor(server));
        BudgetedProvider p(inner, {}, prices);
        const auto r = p.send(q);
        QVERIFY2(r.ok && r.text == "ok", c.usage);  // the answer is kept
        QVERIFY2(r.usage.reported == c.given, c.usage);
        QVERIFY2(r.usage.inputTokens == c.in && r.usage.outputTokens == c.out, c.usage);
        const auto t = p.ledger().totals();
        const std::int64_t in = c.given ? c.in : std::max(worst.inputTokens, c.in), out = c.given ? c.out : std::max(worst.outputTokens, c.out);
        QVERIFY2(t.inputTokens == in && t.outputTokens == out, c.usage);
        QVERIFY2(qAbs(t.knownCost - (static_cast<double>(in) * 3.0 + static_cast<double>(out) * 15.0) / 1e6) < 1e-9, c.usage);
        // The song's own cost record holds the same.
        ws::MemoryWorkspaceStore store;
        QVERIFY(ws::WorkspaceService::create(store, "broken usage").ok());
        ws::ProviderBudgetLedger song(store);
        QVERIFY(song.openSession("s", ws::BudgetLimitValues{}).ok());
        ws::DirectBudgetPort port(store);
        ws::PersistentBudgetProvider inSong(inner, port, ws::BudgetBinding{"s", "critic", "prof_test", ""}, prices);
        QVERIFY2(inSong.send(q).text == "ok", c.usage);
        const auto u = song.usage("s");
        QVERIFY2(u.ok() && u->inputTokens == in && u->outputTokens == out && u->knownCostMicros == in * 3 + out * 15, c.usage);
    }
}

// MG-5240 FR-016 (ruling 462): a usage in the body of an error never lowers what is booked (the same rule as for Claude's format).
void TestLocalCompatible::anErrorCanNameItsUsage() {
    PriceTable prices;
    QVERIFY(prices.set(ModelPrice{"test-model-b", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    auto q = req("hello", 64);
    q.model = "test-model-b";
    const PreflightEstimate worst = preflightEstimate(q, prices, "test-model-b");
    struct Case {
        const char* usage;
        std::int64_t in, out;  // the counts that can be read
    };
    for (const Case& c : {Case{R"({"prompt_tokens":5,"completion_tokens":7})", 5, 7}, Case{R"({"prompt_tokens":5,"completion_tokens":300})", 5, 300},
                          Case{R"({"prompt_tokens":9000,"completion_tokens":300})", 9000, 300}, Case{R"({"completion_tokens":7})", 0, 7},
                          Case{R"({"completion_tokens":300})", 0, 300}, Case{R"({"prompt_tokens":5})", 5, 0},
                          Case{R"({"prompt_tokens":0,"completion_tokens":0})", 0, 0}, Case{"{}", 0, 0}, Case{"null", 0, 0}})
        for (const int status : {401, 429, 503}) {
            MockHttpServer server;
            server.status = status;
            server.extraHeaders = "x-should-retry: false\r\n";
            server.body = QByteArray(R"({"error":{"message":"no"},"usage":)") + c.usage + "}";
            OpenAiCompatibleProvider inner(localFor(server));
            BudgetLimits once;
            once.maxRateLimitRetries = 0;
            BudgetedProvider p(inner, once, prices);
            p.expectNamedModel(true);  // as the studio does for every paid address
            const auto r = p.send(q);
            const QByteArray label = QByteArray::number(status) + " " + c.usage;
            QVERIFY2(!r.ok && !r.usage.reported && r.usage.inputTokens == c.in && r.usage.outputTokens == c.out, label.constData());
            const bool free = c.in == 0 && c.out == 0 && status != 503;
            const std::int64_t in = free ? 0 : std::max(worst.inputTokens, c.in), out = free ? 0 : std::max(worst.outputTokens, c.out);
            const auto t = p.ledger().totals();
            QVERIFY2(t.inputTokens == in && t.outputTokens == out, label.constData());
            QVERIFY2(qAbs(t.knownCost - (static_cast<double>(in) * 3.0 + static_cast<double>(out) * 15.0) / 1e6) < 1e-9, label.constData());
        }
}

// MG-5240 FR-015: a whole answer that this program refuses is booked at the higher of the worst case and its own counts.
void TestLocalCompatible::aRefusedAnswerKeepsItsCounts() {
    PriceTable prices;
    QVERIFY(prices.set(ModelPrice{"test-model-b", 3.0, 15.0, std::nullopt, std::nullopt, "USD"}).ok());
    auto q = req("hello", 64);
    q.model = "test-model-b";
    const PreflightEstimate worst = preflightEstimate(q, prices, "test-model-b");
    const char* call = R"("choices":[{"index":0,"message":{"role":"assistant","content":"","tool_calls":[{"id":"c1","type":"function","function":{"name":"%1","arguments":"%2"}}]},"finish_reason":"%3"}])";
    const QString brokenArguments = QString(call).arg("notes", "{", "tool_calls"), cutArguments = QString(call).arg("notes", "{", "length"),
                  nameless = QString(call).arg("", "{}", "tool_calls"), noAnswer = "\"choices\":[]";
    for (const QString& answer : {brokenArguments, cutArguments, nameless, noAnswer})
        for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{5, 7}, {5, 300}, {9000, 7}}) {
            MockHttpServer server;
            server.body = QString(R"({"id":"c1","model":"test-model-b",%1,"usage":{"prompt_tokens":%2,"completion_tokens":%3}})").arg(answer).arg(in).arg(out).toUtf8();
            OpenAiCompatibleProvider inner(localFor(server));
            BudgetedProvider p(inner, {}, prices);
            const auto r = p.send(q);
            QVERIFY2(!r.ok && !r.usage.reported && r.usage.inputTokens == in && r.usage.outputTokens == out, server.body.constData());
            QCOMPARE(r.model, std::string("test-model-b"));  // MG-5239 FR-030: paid at the price of the model that it names
            const auto t = p.ledger().totals();
            const std::int64_t bookedIn = std::max(worst.inputTokens, in), bookedOut = std::max(worst.outputTokens, out);
            QVERIFY2(t.inputTokens == bookedIn && t.outputTokens == bookedOut, server.body.constData());
            QVERIFY2(qAbs(t.knownCost - (static_cast<double>(bookedIn) * 3.0 + static_cast<double>(bookedOut) * 15.0) / 1e6) < 1e-9, server.body.constData());
        }
}

// MG-5240 FR-005: the optional breakdown of hidden reasoning never decides whether the usage is given.
void TestLocalCompatible::reasoningCountDecidesNothing() {
    for (const auto& [count, given, tokens] : {std::tuple{"3", true, 3}, std::tuple{"0", true, 0}, std::tuple{"-3", false, 0}, std::tuple{"2.5", false, 0},
                                               std::tuple{"\"3\"", false, 0}, std::tuple{"null", false, 0}}) {
        MockHttpServer server;
        server.body = kLocalOk;
        server.body.replace("\"completion_tokens\":1", QByteArray("\"completion_tokens\":1,\"completion_tokens_details\":{\"reasoning_tokens\":") + count + "}");
        const auto r = OpenAiCompatibleProvider(localFor(server)).send(req());
        QVERIFY2(r.ok && r.usage.reported && r.usage.inputTokens == 5 && r.usage.outputTokens == 1, count);
        QVERIFY2(r.usage.reasoningReported == given && r.usage.reasoningTokens == tokens, count);
    }
}

// MG-5240 FR-006: a local server without a price adds no cost, whatever its answer says or lacks. Green before MG-5240 too.
void TestLocalCompatible::noPriceAddsNoCost() {
    for (const int status : {200, 500}) {
        MockHttpServer server;
        server.status = status;
        server.body = kLocalOk;
        server.body.replace(R"({"prompt_tokens":5,"completion_tokens":1})", "{}");
        OpenAiCompatibleProvider inner(localFor(server));
        BudgetedProvider p(inner, {}, {});
        (void)p.send(req());
        (void)p.send(req());
        QCOMPARE(server.requests.size(), qsizetype(2));
        QCOMPARE(p.ledger().totals().knownCost, 0.0);
    }
}

void TestLocalCompatible::lmStudioPresetHasNoModel() {
    const auto p = lmStudioPreset();
    QCOMPARE(p.name, QString("LM Studio"));
    QCOMPARE(p.baseUrl, QString("http://127.0.0.1:1234/v1"));
    QCOMPARE(p.timeoutMs, 300000);
    const auto c = configFromPreset(p);
    QVERIFY(c.model.isEmpty());  // no built-in model id
    QCOMPARE(c.network.mode, NetworkMode::LocalOnly);
    QCOMPARE(c.timeoutMs, 300000);
    QVERIFY(validateEndpointConfig(c).ok());
    QVERIFY(!OpenAiCompatibleProvider(c).capabilities().requiresConsent);
}

void TestLocalCompatible::listsModelsInServerOrder() {
    MockHttpServer srv;
    srv.body = R"({"object":"list","data":[{"id":"test-model-a","object":"model"},{"id":"test-model-b","object":"model"}]})";
    std::atomic<bool> cancel{false};
    const auto r = listCompatibleModels(localFor(srv, ""), cancel);  // no model needed to list
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.models, (std::vector<QString>{"test-model-a", "test-model-b"}));
    QVERIFY(!r.truncated);
    QVERIFY(srv.lastRequest.startsWith("GET /v1/models "));
    QVERIFY(srv.lastHeader("authorization").isEmpty());
    QCOMPARE(srv.connections, 1);
}

void TestLocalCompatible::modelListEdgeCases() {
    std::atomic<bool> cancel{false};
    {
        MockHttpServer srv;
        srv.body = R"({"object":"list","data":[]})";
        const auto r = listCompatibleModels(localFor(srv), cancel);
        QVERIFY(r.ok);
        QVERIFY(r.models.empty());
    }
    {
        MockHttpServer srv;
        srv.body = "not json";
        const auto r = listCompatibleModels(localFor(srv), cancel);
        QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
        QCOMPARE(r.failure.code, std::string("models.malformed"));
    }
    {
        MockHttpServer srv;
        srv.status = 401;
        srv.body = R"({"error":{"message":"token required"}})";
        QCOMPARE(listCompatibleModels(localFor(srv), cancel).failure.kind, FailureKind::Authentication);
    }
    {
        MockHttpServer srv;
        srv.body = modelList(600);
        const auto r = listCompatibleModels(localFor(srv), cancel);
        QVERIFY(r.ok);
        QCOMPARE(r.models.size(), size_t(kMaxListedModels));
        QVERIFY(r.truncated);
    }
}

void TestLocalCompatible::chatUsesSelectedModel() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    OpenAiCompatibleProvider p(localFor(srv, "test-model-b"));
    const auto r = p.send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["model"].toString(), QString("test-model-b"));
    QVERIFY(!r.isMock);  // the adapter is real code; the server is a mock and this is protocol evidence only
    MockHttpServer none;
    OpenAiCompatibleProvider empty(localFor(none, ""));
    const auto refused = empty.send(req());
    QCOMPARE(refused.failure.code, std::string("compatible.model_missing"));
    QTest::qWait(50);
    QCOMPARE(none.connections, 0);
}

void TestLocalCompatible::offlineMakesZeroConnections() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    c.network.mode = NetworkMode::Offline;
    std::atomic<bool> cancel{false};
    QCOMPARE(listCompatibleModels(c, cancel).failure.kind, FailureKind::Offline);
    QCOMPARE(OpenAiCompatibleProvider(c).send(req()).failure.kind, FailureKind::Offline);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

void TestLocalCompatible::noServerRunningIsTyped() {
    const RefusingPort closed;
    QVERIFY(closed.bound());
    LlmEndpointConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1/v1").arg(closed.port());
    c.model = "test-model-b";
    // Windows retries a refused loopback connection for about 2 s before reporting it; the timeout leaves room for
    // that so the result is the typed "connection failed" rather than a timeout.
    c.timeoutMs = 10000;
    c.network.mode = NetworkMode::LocalOnly;
    QElapsedTimer t;
    t.start();
    const auto r = OpenAiCompatibleProvider(c).send(req());
    QVERIFY2(r.failure.kind == FailureKind::Network, failureKindName(r.failure.kind).c_str());
    QVERIFY(QString::fromStdString(adviseFailure(r.failure).remediation).contains("server is running"));
    // MAC-TEST-038: the second call scans for a fresh closed port right before it runs. On the macOS runner the
    // first port was taken between the two calls (listCompatibleModels then timed out instead of being refused), so
    // each call gets a port that was closed a moment earlier.
    const RefusingPort closed2;
    QVERIFY(closed2.bound());
    LlmEndpointConfig c2 = c;
    c2.baseUrl = QString("http://127.0.0.1:%1/v1").arg(closed2.port());
    std::atomic<bool> cancel{false};
    QCOMPARE(listCompatibleModels(c2, cancel).failure.kind, FailureKind::Network);
    QVERIFY(t.elapsed() < 2 * 10000);  // within the configured timeout for each of the two calls
}

// MAC-TEST-038: the model-list GET makes exactly one connection attempt. QNetworkAccessManager resends an idempotent
// GET by itself after the connection drops (3 connections for one GET on Qt 6.11.1) and on Qt 6.8.3 (macos-ci) a GET
// to a refused loopback port waited the whole limit (Timeout) while a POST failed at once. A loopback server that
// accepts and closes at once counts every connection: one attempt only, typed Network well under the timeout, never
// resent. Then a closed port (RefusingPort): Network well under the timeout. Loopback only, ports opened here.
void TestLocalCompatible::refusedGetMakesOneAttempt() {
    QTcpServer dropper;
    QVERIFY(dropper.listen(QHostAddress::LocalHost, 0));
    mg::ai::registerPlantedStandInPort(dropper.serverPort());  // MG-3774: a planted stand-in
    int connections = 0;
    QObject::connect(&dropper, &QTcpServer::newConnection, &dropper, [&] {
        while (QTcpSocket* s = dropper.nextPendingConnection()) {
            ++connections;
            s->abort();
            s->deleteLater();
        }
    });
    LlmEndpointConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1/v1").arg(dropper.serverPort());
    c.timeoutMs = 10000;
    c.network.mode = NetworkMode::LocalOnly;
    std::atomic<bool> cancel{false};
    QElapsedTimer t;
    t.start();
    const auto listed = listCompatibleModels(c, cancel);
    const qint64 listMs = t.elapsed();
    QTest::qWait(500);  // a resend Qt might schedule after the reply would arrive within this window
    QCOMPARE(connections, 1);
    QVERIFY2(listed.failure.kind == FailureKind::Network, failureKindName(listed.failure.kind).c_str());
    QCOMPARE(listed.failure.code, std::string("net.unreachable"));
    QVERIFY2(listMs < 5000, qPrintable(QString::number(listMs)));
    QVERIFY(!isAutoResendable(listed.failure.kind));  // never resent automatically

    // The transport itself: one GET, one connection, a network error (not uncertain delivery: nothing billable).
    connections = 0;
    GuardedHttpRequest hr;
    hr.url = c.baseUrl + "/models";
    hr.method = "GET";
    hr.network = c.network;
    hr.timeoutMs = 10000;
    const auto res = guardedPostJson(hr, cancel);
    QTest::qWait(500);
    QCOMPARE(connections, 1);
    QVERIFY(res.networkError);
    QVERIFY(!res.timedOut);
    QVERIFY(!res.uploadComplete);
    QCOMPARE(res.status, 0);

    // A closed loopback port: refused at the first attempt, typed Network well under the 10 s limit.
    const RefusingPort closed;
    QVERIFY(closed.bound());
    c.baseUrl = QString("http://127.0.0.1:%1/v1").arg(closed.port());
    t.restart();
    const auto refused = listCompatibleModels(c, cancel);
    QVERIFY2(refused.failure.kind == FailureKind::Network, failureKindName(refused.failure.kind).c_str());
    QVERIFY2(t.elapsed() < 6000, qPrintable(QString::number(t.elapsed())));  // Windows retries the SYN for about 2 s
}

void TestLocalCompatible::tokenIsSentAndRedacted() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    c.apiToken = [] { return std::optional<QString>(QString(kToken)); };
    QVERIFY(OpenAiCompatibleProvider(c).send(req()).ok);
    QCOMPARE(srv.lastHeader("authorization"), QByteArray("Bearer ") + kToken);
    std::atomic<bool> cancel{false};
    srv.body = modelList(1);
    QVERIFY(listCompatibleModels(c, cancel).ok);
    QCOMPARE(srv.lastHeader("authorization"), QByteArray("Bearer ") + kToken);
    MockHttpServer echo;
    echo.status = 401;
    echo.body = QByteArray(R"({"error":{"message":"token )") + kToken + R"( is not valid"}})";
    auto ce = localFor(echo);
    ce.apiToken = c.apiToken;
    const auto r = OpenAiCompatibleProvider(ce).send(req());
    QCOMPARE(r.failure.kind, FailureKind::Authentication);
    QVERIFY2(r.failure.message.find(kToken) == std::string::npos, r.failure.message.c_str());
    const auto l = listCompatibleModels(ce, cancel);
    QVERIFY2(l.failure.message.find(kToken) == std::string::npos, l.failure.message.c_str());
}

void TestLocalCompatible::tokenTargetAndSource() {
    QCOMPARE(compatibleTokenTarget("http://127.0.0.1:1234/v1"), QString("MidiGenesis/compatible-token/127.0.0.1:1234"));
    QCOMPARE(compatibleTokenTarget("https://llm.example.org/v1"), QString("MidiGenesis/compatible-token/llm.example.org:443"));
    auto store = std::make_shared<MemoryStore>();
    const QString target = compatibleTokenTarget("http://127.0.0.1:1234/v1");
    auto source = makeCompatibleTokenSource(store, target);
    QVERIFY(!source().has_value());
    store->items[target] = kToken;
    QCOMPARE(source().value(), QString(kToken));
    store->items[target] = "  ";
    QVERIFY(!source().has_value());
}

// MG-4613: writeCompatibleToken refuses a token with a control character or over 512 characters, and a token for an http
// server on another computer, keeping the old token each time; an https server's token is stored under host:443.
void TestLocalCompatible::tokenWriteRefusals() {
    MemoryStore store;
    const QString base = "http://127.0.0.1:1234/v1", target = compatibleTokenTarget(base);
    QVERIFY(writeCompatibleToken(store, base, " lm-token-4613-old-0000 ").ok());
    QCOMPARE(store.items[target], QString("lm-token-4613-old-0000"));
    auto nl = writeCompatibleToken(store, base, "lm-token\n4613");
    QVERIFY(!nl.ok());
    QCOMPARE(QString::fromStdString(nl.error().code), QString("cred.token_invalid"));
    auto longOne = writeCompatibleToken(store, base, QString(513, QChar('a')));
    QVERIFY(!longOne.ok());
    QCOMPARE(QString::fromStdString(longOne.error().code), QString("cred.token_invalid"));
    QVERIFY(writeCompatibleToken(store, base, QString(512, QChar('b'))).ok());  // the limit itself is allowed
    QVERIFY(writeCompatibleToken(store, base, "lm-token-4613-old-0000").ok());
    auto lan = writeCompatibleToken(store, "http://192.168.1.20:1234/v1", "lm-token-4613-lan-0000");
    QVERIFY(!lan.ok());
    QCOMPARE(QString::fromStdString(lan.error().code), QString("cred.token_needs_tls"));
    QCOMPARE(store.items.count(compatibleTokenTarget("http://192.168.1.20:1234/v1")), std::size_t(0));
    QCOMPARE(store.items[target], QString("lm-token-4613-old-0000"));  // every refusal kept the old token
    QVERIFY(writeCompatibleToken(store, "https://llm.example.org/v1", "lm-token-4613-tls-0000").ok());
    QCOMPARE(store.items["MidiGenesis/compatible-token/llm.example.org:443"], QString("lm-token-4613-tls-0000"));
}

// MG-4613: a token stored for server A goes only to A; server B on another port gets no Authorization header.
void TestLocalCompatible::tokenOnlyToItsServer() {
    MockHttpServer a, b;
    a.body = kLocalOk;
    b.body = kLocalOk;
    auto store = std::make_shared<MemoryStore>();
    auto ca = localFor(a), cb = localFor(b);
    QVERIFY(compatibleTokenTarget(ca.baseUrl) != compatibleTokenTarget(cb.baseUrl));
    QVERIFY(writeCompatibleToken(*store, ca.baseUrl, kToken).ok());
    ca.apiToken = makeCompatibleTokenSource(store, compatibleTokenTarget(ca.baseUrl));
    cb.apiToken = makeCompatibleTokenSource(store, compatibleTokenTarget(cb.baseUrl));
    QVERIFY(OpenAiCompatibleProvider(ca).send(req()).ok);
    QVERIFY(OpenAiCompatibleProvider(cb).send(req()).ok);
    QCOMPARE(a.lastHeader("authorization"), QByteArray("Bearer ") + kToken);
    QVERIFY2(b.lastHeader("authorization").isEmpty(), b.lastHeader("authorization").constData());
    QVERIFY(!b.lastRequest.toLower().contains("authorization:"));
}

// MG-4613: a written token and a token read from the store are masked by redactSecrets; a server's error text that quotes
// the token shows it masked.
void TestLocalCompatible::tokenMasked() {
    mg::ai::clearSessionSecrets();
    MemoryStore store;
    const QString written = "lm-token-4613-mask-a-0000";
    QVERIFY(writeCompatibleToken(store, "http://127.0.0.1:1234/v1", written).ok());
    const QString a = redactSecrets("the server said " + written + " is wrong");  // (a)
    QVERIFY2(!a.contains(written), qPrintable(a));
    auto shared = std::make_shared<MemoryStore>();
    const QString direct = "lm-token-4613-mask-b-0000";
    shared->items[compatibleTokenTarget("http://127.0.0.1:5678/v1")] = direct;
    QCOMPARE(makeCompatibleTokenSource(shared, compatibleTokenTarget("http://127.0.0.1:5678/v1"))().value(), direct);
    const QString b = redactSecrets("read " + direct);  // (b)
    QVERIFY2(!b.contains(direct), qPrintable(b));
    MockHttpServer echo;  // (c)
    echo.status = 401;
    echo.body = QByteArray(R"({"error":{"message":"token )") + direct.toUtf8() + R"( is not valid"}})";
    auto ce = localFor(echo);
    ce.apiToken = makeCompatibleTokenSource(shared, compatibleTokenTarget("http://127.0.0.1:5678/v1"));
    const auto r = OpenAiCompatibleProvider(ce).send(req());
    QVERIFY(!r.ok);
    QVERIFY2(r.failure.message.find(direct.toStdString()) == std::string::npos, r.failure.message.c_str());
    mg::ai::clearSessionSecrets();
}

// MG-4613: a token stored for port A goes only with a look at A, and since MG-4734 (FR-001, FR-004) only after the person picked that
// server: a first look sends none, and a picked B gets none of A.
void TestLocalCompatible::detectTokenOnlyItsPort() {
    const QByteArray models = R"({"models":[{"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
        "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144}]})";
    MockHttpServer a, b;
    a.body = models;
    b.body = models;
    auto store = std::make_shared<MemoryStore>();
    const int pa = static_cast<int>(a.server.serverPort()), pb = static_cast<int>(b.server.serverPort());
    QVERIFY(writeCompatibleToken(*store, detectBaseUrl(pa), kToken).ok());
    const auto look = [&](int p, bool picked) {
        LocalDetectOptions o;
        o.trigger = ProbeTrigger::AiSettingsOpened;
        o.ports = {p};
        o.requestTimeoutMs = 1500;
        o.tokenFor = [store](const QString& base) { return makeCompatibleTokenSource(store, compatibleTokenTarget(base)); };
        if (picked) o.pickedServer = detectBaseUrl(p);
        std::atomic<bool> cancel{false};
        return detectLocalModels(o, cancel).state;
    };
    for (int p : {pa, pb}) QCOMPARE(look(p, false), DetectState::Found);
    for (const auto* s : {&a, &b}) {
        QVERIFY(!s->requests.isEmpty());
        for (const QByteArray& raw : s->requests) QVERIFY(!raw.toLower().contains("authorization:"));
    }
    for (int p : {pa, pb}) QCOMPARE(look(p, true), DetectState::Found);
    QVERIFY(a.lastRequest.toLower().contains(QByteArray("authorization: bearer ") + QByteArray(kToken).toLower()));
    QVERIFY(!b.lastRequest.toLower().contains("authorization:"));
}

void TestLocalCompatible::configRangesAreValidated() {
    auto c = configFromPreset(lmStudioPreset());
    for (int bad : {0, 500, 7200000}) {
        c.timeoutMs = bad;
        QVERIFY2(!validateEndpointConfig(c).ok(), QByteArray::number(bad).constData());
        QCOMPARE(validateEndpointConfig(c).error().code, std::string("endpoint.timeout"));
    }
    for (int good : {1000, 900000}) {
        c.timeoutMs = good;
        QVERIFY(validateEndpointConfig(c).ok());
    }
    c.maxTokens = 0;
    QCOMPARE(validateEndpointConfig(c).error().code, std::string("endpoint.max_tokens"));
    c.maxTokens = 2048;
    c.contextTokens = -1;
    QCOMPARE(validateEndpointConfig(c).error().code, std::string("endpoint.context"));
    c.contextTokens = 2048;
    QCOMPARE(validateEndpointConfig(c).error().code, std::string("endpoint.context"));  // output must leave room for input
    c.contextTokens = 32768;
    QVERIFY(validateEndpointConfig(c).ok());
}

void TestLocalCompatible::contextLimitRefusedBeforeSending() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    c.maxTokens = 800;
    c.contextTokens = 1000;
    const auto r = OpenAiCompatibleProvider(c).send(req(std::string(1000, 'x'), 800));
    QCOMPARE(r.failure.kind, FailureKind::ContextExhausted);
    QCOMPARE(r.failure.code, std::string("context.exceeds_configured"));
    QVERIFY(OpenAiCompatibleProvider(c).send(req("short", 100)).ok);  // fits
    QCOMPARE(srv.requests.size(), 1);
}

void TestLocalCompatible::unsupportedToolsAndSchemaRefused() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    c.supportsTools = false;
    c.supportsStructuredOutput = false;
    auto withTools = req();
    withTools.tools = {{"set_tempo", "sets the tempo", Json::parse(R"({"type":"object","properties":{"bpm":{"type":"number"}}})").value(), true}};
    QCOMPARE(OpenAiCompatibleProvider(c).send(withTools).failure.kind, FailureKind::Unsupported);
    auto withSchema = req();
    withSchema.outputSchema = Json::parse(R"({"type":"object"})").value();
    QCOMPARE(OpenAiCompatibleProvider(c).send(withSchema).failure.kind, FailureKind::Unsupported);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

// MG-1254: the body holds "grammar" only when one is attached; a server not stated to take one is not contacted with it.
void TestLocalCompatible::grammarSentOnlyWhenSupported() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    c.maxTokens = 800;
    c.contextTokens = 0;  // no configured context limit: the grammar text is long
    auto r = req("short", 100);
    r.grammar = mg::ai::mglDecodingGrammar(mg::ai::kGrammarFormatGbnf);
    QCOMPARE(OpenAiCompatibleProvider(c).send(r).failure.kind, FailureKind::Unsupported);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
    c.supportsGrammar = true;
    QVERIFY(OpenAiCompatibleProvider(c).send(r).ok);
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["grammar"].toString().toStdString(), r.grammar->text);
    QVERIFY(OpenAiCompatibleProvider(c).send(req("short", 100)).ok);
    QVERIFY(!QJsonDocument::fromJson(srv.lastBody()).object().contains("grammar"));
}

void TestLocalCompatible::structuredOutputAndToolsAreSent() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto r = req();
    r.tools = {{"set_tempo", "sets the tempo", Json::parse(R"({"type":"object","properties":{"bpm":{"type":"number"}}})").value(), true}};
    r.outputSchema = Json::parse(R"({"type":"object","properties":{"title":{"type":"string"}},"required":["title"]})").value();
    QVERIFY(OpenAiCompatibleProvider(localFor(srv)).send(r).ok);
    const auto body = QJsonDocument::fromJson(srv.lastBody()).object();
    QCOMPARE(body["response_format"].toObject()["type"].toString(), QString("json_schema"));
    QCOMPARE(body["response_format"].toObject()["json_schema"].toObject()["schema"].toObject()["required"].toArray().at(0).toString(), QString("title"));
    QCOMPARE(body["tools"].toArray().at(0).toObject()["function"].toObject()["name"].toString(), QString("set_tempo"));
}

void TestLocalCompatible::timeoutAboveMaximumRefusedAtSend() {
    MockHttpServer srv;
    auto c = localFor(srv);
    c.timeoutMs = kMaxEndpointTimeoutMs + 1;
    QCOMPARE(OpenAiCompatibleProvider(c).send(req()).failure.code, std::string("compatible.timeout_range"));
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

// MG-4072 AC-1: the transport's one proxy choice (requestGoesDirect, read by guardedPostJson for every POST and stream) is
// direct for an approved LAN server, as for this computer, and keeps the proxy for an approved remote host (MG-1365 ruling).
// The LAN server is never contacted in a test: a direct connection would leave this machine. The transport's own choice for it is
// read from its result (skipsProxy), which the manager's proxy is set from; the loopback POST shows it carried out.
void TestLocalCompatible::lanServerNeverUsesAProxy() {
    NetworkSettings loc;
    loc.mode = NetworkMode::LocalOnly;
    loc.localProfiles.push_back({QStringLiteral("192.168.1.20"), 1234, QStringLiteral("LM Studio on the studio PC")});
    const auto lan = evaluateEndpoint(QStringLiteral("http://192.168.1.20:1234/v1/chat/completions"), loc);
    QCOMPARE(lan.code, QString("net.ok_local_profile"));
    QVERIFY2(requestGoesDirect(lan), "a chat request to an approved LAN server would go through this computer's proxy");
    const auto self = evaluateEndpoint(QStringLiteral("http://127.0.0.1:1234/v1/chat/completions"), loc);
    QVERIFY(requestGoesDirect(self));
    NetworkSettings rem;
    rem.mode = NetworkMode::ApprovedRemote;
    rem.allowlist = {{QStringLiteral("llm.example.org"), 443, QStringLiteral("test"), false}};
    rem.localProfiles = loc.localProfiles;
    const auto remote = evaluateEndpoint(QStringLiteral("https://llm.example.org/v1/chat/completions"), rem);
    QCOMPARE(remote.code, QString("net.ok_allowlisted"));
    QVERIFY2(!requestGoesDirect(remote), "an approved remote host lost this computer's proxy settings (MG-1365: no reversal)");
    QVERIFY(requestGoesDirect(evaluateEndpoint(QStringLiteral("http://192.168.1.20:1234/v1/models"), rem)));  // also in Approved remote
    PolicyDecision refused = lan;
    refused.allowed = false;
    QVERIFY(!requestGoesDirect(refused));

    // The transport itself, with a stand-in proxy set for the program: the LAN request is admitted with no proxy and then refused by
    // MG_NO_LIVE_CALLS before any network object, so nothing leaves this machine and the proxy sees no connection.
    QVERIFY2(mg::ai::noLiveCalls(), "this test runs only with MG_NO_LIVE_CALLS=1 (CTest sets it)");
    MockHttpServer proxy, srv;
    srv.body = kLocalOk;
    struct ProxyGuard {
        QNetworkProxy before = QNetworkProxy::applicationProxy();
        ~ProxyGuard() { QNetworkProxy::setApplicationProxy(before); }
    } guard;
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), proxy.port()));
    std::atomic<bool> cancel{false};
    GuardedHttpRequest r;
    r.network = loc;
    r.body = "{}";
    r.timeoutMs = 5000;
    r.url = QStringLiteral("http://192.168.1.20:1234/v1/chat/completions");
    const auto objects = transportCounters().networkObjects;
    const auto toLan = guardedPostJson(r, cancel);
    QCOMPARE(toLan.decision.code, QString("provider.live_refused"));
    QVERIFY2(toLan.skipsProxy, "the transport would send an approved LAN request through this computer's proxy");
    QVERIFY(!requestLeft(toLan));
    QCOMPARE(transportCounters().networkObjects, objects);
    // The same choice, carried out: this computer is reached although the proxy is set.
    r.url = QStringLiteral("http://127.0.0.1:%1/v1/chat/completions").arg(srv.port());
    const auto toSelf = guardedPostJson(r, cancel);
    QVERIFY(toSelf.decision.allowed && toSelf.skipsProxy);
    QCOMPARE(toSelf.status, 200);
    QCOMPARE(srv.requests.size(), 1);
    QCOMPARE(proxy.connections, 0);
    // An approved remote host keeps the proxy of this computer.
    r.network = rem;
    r.url = QStringLiteral("https://llm.example.org/v1/chat/completions");
    const auto toRemote = guardedPostJson(r, cancel);
    QCOMPARE(toRemote.decision.code, QString("provider.live_refused"));
    QVERIFY(!toRemote.skipsProxy);
    QCOMPARE(proxy.connections, 0);
}

// MG-1196: with an application proxy set, a POST to this computer still goes to the server itself. The second half is the
// control: an approved remote host keeps using the proxy (the stand-in proxy answers 502, so nothing leaves the machine).
// Fail closed: MG_NO_LIVE_CALLS stays on for the whole test, so the transport lets the remote request start only when the
// proxy it will really use is the planted one; a request that skips the proxy is refused before anything is sent. As a
// second barrier the host is a reserved name (.invalid, RFC 6761) with a documentation address (RFC 5737): neither exists.
void TestLocalCompatible::loopbackPostNeverUsesAProxy() {
    QVERIFY2(mg::ai::noLiveCalls(), "this test runs only with MG_NO_LIVE_CALLS=1 (CTest sets it)");
    MockHttpServer srv;
    srv.body = kLocalOk;
    MockHttpServer proxy;
    proxy.status = 502;
    proxy.reason = "Bad Gateway";
    struct ProxyGuard {
        QNetworkProxy before = QNetworkProxy::applicationProxy();
        ~ProxyGuard() { QNetworkProxy::setApplicationProxy(before); }
    } guard;
    const auto useProxyPort = [](quint16 port) {
        QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), port));
    };
    useProxyPort(proxy.port());
    const auto r = OpenAiCompatibleProvider(localFor(srv)).send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(srv.requests.size(), 1);
    QCOMPARE(proxy.connections, 0);

    std::atomic<bool> cancel{false};
    GuardedHttpRequest remote;
    remote.url = QStringLiteral("https://llm.invalid/v1/chat/completions");
    remote.network.mode = NetworkMode::ApprovedRemote;
    remote.network.allowlist = {{QStringLiteral("llm.invalid"), 443, QStringLiteral("test"), false}};
    remote.resolver = [](const QString&) { return QList<QHostAddress>{QHostAddress(QStringLiteral("192.0.2.1"))}; };
    remote.timeoutMs = 5000;
    remote.body = "{}";
    const auto viaProxy = guardedPostJson(remote, cancel);
    QVERIFY2(viaProxy.decision.allowed, qPrintable("the approved remote host skipped this computer's proxy: " + viaProxy.decision.code));
    QVERIFY(viaProxy.networkError);
    QVERIFY(!viaProxy.withoutProxy);
    QVERIFY(proxy.connections >= 1);
    QVERIFY(proxy.lastRequest.startsWith("CONNECT llm.invalid:443"));

    // The barrier itself: without a proxy, or with one that is not a planted stand-in, the same request never starts.
    const int before = proxy.connections;
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::NoProxy));
    const auto direct = guardedPostJson(remote, cancel);
    QCOMPARE(direct.decision.code, QString("provider.live_refused"));
    QVERIFY(!requestLeft(direct));
    QTcpServer unknown;  // a loopback listener nobody registered as a stand-in
    QVERIFY(unknown.listen(QHostAddress::LocalHost, 0));
    useProxyPort(unknown.serverPort());
    const auto elsewhere = guardedPostJson(remote, cancel);
    QCOMPARE(elsewhere.decision.code, QString("provider.live_refused"));
    QVERIFY(!requestLeft(elsewhere));
    QTest::qWait(50);
    QVERIFY(!unknown.hasPendingConnections());
    QCOMPARE(proxy.connections, before);
}

// MG-1365 SC-001: HTTPS_PROXY and HTTP_PROXY name a stand-in proxy on this computer. Qt on Windows does not read the two
// variables, so the test adds a factory that answers every proxy question from them. Qt also never asks a proxy for a
// loopback address, whatever our rule says; it does for an approved LAN server. So the control is a plain client's request
// to a LAN address, which the stand-in proxy answers (nothing leaves this computer), and our own requests are judged by
// what the transport says of its connection (withoutProxy) as well as by the proxy's count: dropping the rule shows there.
void TestLocalCompatible::proxyVariablesAreIgnoredForThisComputer() {
    MockHttpServer srv;
    MockHttpServer proxy;
    proxy.status = 502;
    proxy.reason = "Bad Gateway";
    const std::vector<const char*> variables{"HTTPS_PROXY", "HTTP_PROXY", "https_proxy", "http_proxy"};
    struct Restore {
        std::vector<std::pair<QByteArray, std::optional<QByteArray>>> before;
        bool system = QNetworkProxyFactory::usesSystemConfiguration();
        ~Restore() {
            for (const auto& [name, value] : before) value ? qputenv(name.constData(), *value) : qunsetenv(name.constData());
            QNetworkProxyFactory::setApplicationProxyFactory(nullptr);
            QNetworkProxyFactory::setUseSystemConfiguration(system);
        }
    } restore;
    for (const char* name : variables)
        restore.before.push_back({name, qEnvironmentVariableIsSet(name) ? std::optional<QByteArray>(qgetenv(name)) : std::nullopt});
    for (const char* name : variables) qputenv(name, "http://127.0.0.1:" + QByteArray::number(proxy.port()));
    struct FromVariables : QNetworkProxyFactory {
        QList<QNetworkProxy> queryProxy(const QNetworkProxyQuery& query) override {
            const QUrl named(qEnvironmentVariable(query.protocolTag() == QLatin1String("https") ? "HTTPS_PROXY" : "HTTP_PROXY"));
            return {QNetworkProxy(QNetworkProxy::HttpProxy, named.host(), static_cast<quint16>(named.port()))};
        }
    };
    QNetworkProxyFactory::setApplicationProxyFactory(new FromVariables);
    {   // the control: a client without our rule asks that proxy for an approved LAN server
        const QUrl lan(QStringLiteral("http://192.168.1.20:1234/v1/models"));
        const auto chosen = QNetworkProxyFactory::proxyForQuery(QNetworkProxyQuery(lan));
        QCOMPARE(chosen.size(), 1);  // checked before the request, which would otherwise go to the network
        QCOMPARE(chosen.front().hostName(), QString("127.0.0.1"));
        QCOMPARE(chosen.front().port(), proxy.port());
        QNetworkAccessManager plain;
        QScopedPointer<QNetworkReply> reply(plain.get(QNetworkRequest(lan)));
        QTRY_VERIFY(reply->isFinished());
        QVERIFY(proxy.connections >= 1);
        QVERIFY2(proxy.lastRequest.contains("192.168.1.20:1234"), proxy.lastRequest.constData());
    }
    const int before = proxy.connections;
    srv.body = kLocalOk;
    const auto r = OpenAiCompatibleProvider(localFor(srv)).send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(srv.requests.size(), 1);
    std::atomic<bool> cancel{false};
    (void)listCompatibleModels(localFor(srv, ""), cancel);
    QCOMPARE(srv.requests.size(), 2);
    GuardedHttpRequest own;  // the transport's own word on its connection, for the chat request and for the model list
    own.url = srv.url() + QStringLiteral("/chat/completions");
    own.network.mode = NetworkMode::LocalOnly;
    own.timeoutMs = 5000;
    own.body = "{}";
    const auto chat = guardedPostJson(own, cancel);
    QCOMPARE(chat.status, 200);
    QVERIFY2(chat.withoutProxy, "the request to this computer kept the proxy settings of this computer");
    own.method = "GET";
    own.url = srv.url() + QStringLiteral("/models");
    const auto list = guardedPostJson(own, cancel);
    QCOMPARE(list.status, 200);
    QVERIFY(list.withoutProxy);
    QTest::qWait(50);
    QCOMPARE(proxy.connections, before);
}

// MG-1196: the transport says whether the request left the program: yes for an answer of any kind, a redirect included;
// no for a server that is not running; and a request refused before the transport is not reported at all.
void TestLocalCompatible::transportReportsWhatWasSent() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto c = localFor(srv);
    QList<QByteArray> bodies;
    QList<bool> sent;
    c.onTransport = [&](const QByteArray& body, bool left) {
        bodies.append(body);
        sent.append(left);
    };
    QVERIFY(OpenAiCompatibleProvider(c).send(req()).ok);
    QCOMPARE(sent, QList<bool>{true});
    QCOMPARE(bodies.first(), srv.lastBody());
    srv.status = 302;
    srv.reason = "Found";
    srv.extraHeaders = "Location: http://192.0.2.1/v1/chat/completions\r\n";
    QCOMPARE(OpenAiCompatibleProvider(c).send(req()).failure.code, std::string("net.redirect"));
    QCOMPARE(sent, (QList<bool>{true, true}));
    const RefusingPort closed;
    QVERIFY(closed.bound());
    auto down = c;
    down.baseUrl = QString("http://127.0.0.1:%1/v1").arg(closed.port());
    QVERIFY(!OpenAiCompatibleProvider(down).send(req()).ok);
    QCOMPARE(sent, (QList<bool>{true, true, false}));
    auto elsewhere = c;
    elsewhere.baseUrl = QStringLiteral("http://192.0.2.1:1234/v1");
    QCOMPARE(OpenAiCompatibleProvider(elsewhere).send(req()).failure.code, std::string("net.local_only"));
    QCOMPARE(sent.size(), 3);
}

void TestLocalCompatible::remotePolicyRefusalsMakeNoConnection() {
    std::atomic<bool> cancel{false};
    struct Case { const char* label; LlmEndpointConfig cfg; std::string code; FailureKind kind; };
    auto base = [](const QString& url, NetworkMode mode) {
        LlmEndpointConfig c;
        c.baseUrl = url;
        c.model = "test-model-b";
        c.timeoutMs = 3000;
        c.network.mode = mode;
        return c;
    };
    auto allowlisted = [&](bool consent, bool privateDns) {
        auto c = base("https://llm.example.org/v1", NetworkMode::ApprovedRemote);
        c.network.allowlist = {{"llm.example.org", 443, "test", false}};
        if (consent) c.consent = [] { return true; };
        if (privateDns) c.resolver = [](const QString&) { return QList<QHostAddress>{QHostAddress("10.0.0.5")}; };
        else c.resolver = [](const QString&) { return QList<QHostAddress>{}; };
        return c;
    };
    const QList<Case> cases = {
        {"local-only remote", base("https://llm.example.org/v1", NetworkMode::LocalOnly), "net.local_only", FailureKind::PolicyRefused},
        {"plain http remote", [&] { auto c = base("http://llm.example.org/v1", NetworkMode::ApprovedRemote);
                                     c.network.allowlist = {{"llm.example.org", 443, "test", false}}; return c; }(),
         "", FailureKind::PolicyRefused},
        {"not allowlisted", base("https://other.example.org/v1", NetworkMode::ApprovedRemote), "net.not_allowlisted", FailureKind::PolicyRefused},
        {"no consent", allowlisted(false, false), "consent.required", FailureKind::ConsentRequired},
        {"private dns", allowlisted(true, true), "net.resolved_private", FailureKind::PolicyRefused},
    };
    for (const auto& c : cases) {
        OpenAiCompatibleProvider p(c.cfg);
        const auto r = p.send(req());
        QVERIFY2(r.failure.kind == c.kind, (QByteArray(c.label) + " -> " + QByteArray::fromStdString(r.failure.code)).constData());
        if (!c.code.empty()) QVERIFY2(r.failure.code == c.code, (QByteArray(c.label) + " -> " + QByteArray::fromStdString(r.failure.code)).constData());
        QCOMPARE(p.last().httpStatus, 0);  // no exchange took place
        const auto l = listCompatibleModels(c.cfg, cancel);
        QVERIFY2(l.failure.kind == c.kind, (QByteArray(c.label) + " (list) -> " + QByteArray::fromStdString(l.failure.code)).constData());
    }
}

MG_QTEST_GUILESS_MAIN(test_local_compatible, TestLocalCompatible)
#include "test_local_compatible.moc"
