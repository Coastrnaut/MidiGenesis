// MG-2620 (R8-347): the Claude Messages adapter and the OpenAI-compatible local adapter report, with each answer, the
// effort value the request carried when it was handed to the transport; a request refused before that reports none.
// Every exchange is with a 127.0.0.1 mock server; the key is a fake and no real provider is contacted.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include "../support/mock_http_server.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"
using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kFakeKey = "test-key-not-real-2620";
ClaudeConfig claudeFor(const MockHttpServer& s) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 3000;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;  // the mock is loopback
    c.credential = [] { return std::optional<QString>(QString::fromLatin1(kFakeKey)); };
    c.consent = [] { return true; };
    return c;
}
QByteArray claudeReply() {
    return QJsonDocument(QJsonObject{{"id", "msg_01"}, {"type", "message"}, {"role", "assistant"}, {"model", "claude-test-model"},
                                     {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "{}"}}}},
                                     {"stop_reason", "end_turn"}, {"stop_sequence", QJsonValue::Null},
                                     {"usage", QJsonObject{{"input_tokens", 5}, {"output_tokens", 1}}}})
        .toJson(QJsonDocument::Compact);
}
LlmEndpointConfig localFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "test-model-b";
    c.timeoutMs = 5000;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
const QByteArray kLocalOk =
    R"({"id":"c1","model":"test-model-b","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}],"usage":{"prompt_tokens":5,"completion_tokens":1}})";
StructuredRequest req(const std::string& reasoning = {}) {
    StructuredRequest r;
    r.system = "sent effort test";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    r.reasoning = reasoning;
    return r;
}
}  // namespace

class TestSentEffortAdapters : public QObject {
    Q_OBJECT
private slots:
    void claudeReportsConfiguredEffort();
    void claudeRefusalReportsNone();
    void localReportsReasoning();
    void localRefusalReportsNone();
    void studioLocalPlanAsksForLowReasoning();
};

void TestSentEffortAdapters::claudeReportsConfiguredEffort() {
    MockHttpServer srv;
    srv.body = claudeReply();
    auto cfg = claudeFor(srv);
    cfg.effort = "medium";
    ClaudeMessagesProvider p(cfg);
    const auto r = p.send(req());
    QVERIFY2(r.ok, describeFailure(r.failure).c_str());
    QCOMPARE(QString::fromStdString(r.sentEffort), QString("medium"));
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["output_config"].toObject()["effort"].toString(), QString("medium"));
    QCOMPARE(QString::fromStdString(r.model), QString("claude-test-model"));
    cfg.effort.clear();
    ClaudeMessagesProvider plain(cfg);
    const auto none = plain.send(req());
    QVERIFY(none.ok);
    QVERIFY(none.sentEffort.empty());
}

void TestSentEffortAdapters::claudeRefusalReportsNone() {
    MockHttpServer srv;
    srv.body = claudeReply();
    auto cfg = claudeFor(srv);
    cfg.effort = "high";
    cfg.consent = [] { return false; };
    ClaudeMessagesProvider p(cfg);
    const auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(srv.requests.size(), 0);
    QVERIFY(r.sentEffort.empty());
}

void TestSentEffortAdapters::localReportsReasoning() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    OpenAiCompatibleProvider p(localFor(srv));
    const auto r = p.send(req("low"));
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(QString::fromStdString(r.sentEffort), QString("low"));
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["reasoning_effort"].toString(), QString("low"));
    const auto off = p.send(req("off"));
    QVERIFY(off.ok);
    QCOMPARE(QString::fromStdString(off.sentEffort), QString("off"));
    const auto none = p.send(req());
    QVERIFY(none.ok);
    QVERIFY(none.sentEffort.empty());
}

void TestSentEffortAdapters::localRefusalReportsNone() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    OpenAiCompatibleProvider p(localFor(srv));
    const auto r = p.send(req("huge"));
    QVERIFY(!r.ok);
    QCOMPARE(srv.requests.size(), 0);
    QVERIFY(r.sentEffort.empty());
}

// MG-2528 AC-3: the body the studio's song plan puts on the wire for a model server on this computer.
void TestSentEffortAdapters::studioLocalPlanAsksForLowReasoning() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    ProviderFactory factory;
    auto bodyFor = [&](ProviderEntryPoint entry) {
        ProviderChainOptions o;
        o.entry = entry;
        o.local = localFor(srv);
        auto chain = factory.build(std::move(o));
        if (!chain) return QJsonObject();
        chain.value()->stateContent(SongContent::noSong());  // MG-4338
        const auto r = chain.value()->complete("plan system", "a calm waltz");
        return r.ok ? QJsonDocument::fromJson(srv.lastBody()).object() : QJsonObject();
    };
    QCOMPARE(bodyFor(ProviderEntryPoint::StudioComposeLocal)["reasoning_effort"].toString(), QString("low"));
    const auto check = bodyFor(ProviderEntryPoint::ModelsConnectionTest);  // not a plan: unchanged
    QVERIFY(check.contains("model") && !check.contains("reasoning_effort"));
}

MG_QTEST_GUILESS_MAIN(test_sent_effort_adapters, TestSentEffortAdapters)
#include "test_sent_effort_adapters.moc"
