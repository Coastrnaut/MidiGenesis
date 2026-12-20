// MG-167: the local OpenAI-compatible transport implementing the provider contract, tested only against a
// 127.0.0.1 mock HTTP server. Protocol handling only; never a real model run (MG-181 is separate).
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
LlmEndpointConfig localCfg(const QString& url, int timeoutMs = 3000) {
    LlmEndpointConfig c;
    c.baseUrl = url;
    c.model = "local-test-model";
    c.timeoutMs = timeoutMs;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;  // tests opt in explicitly; the default is Offline
    return c;
}

StructuredRequest req() {
    StructuredRequest r;
    r.model = "local-test-model";
    r.system = "system text";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}

QByteArray completion(const QJsonObject& message, const QString& finish, bool withUsage) {
    QJsonObject choice{{"index", 0}, {"message", message}, {"finish_reason", finish}};
    QJsonObject root{{"id", "chatcmpl-1"}, {"model", "served-model"}, {"choices", QJsonArray{choice}}};
    if (withUsage) root["usage"] = QJsonObject{{"prompt_tokens", 11}, {"completion_tokens", 7}, {"total_tokens", 18}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QJsonObject textMessage(const QString& t) { return {{"role", "assistant"}, {"content", t}}; }

QJsonObject toolMessage(const QString& args) {
    QJsonObject fn{{"name", "transpose"}, {"arguments", args}};
    QJsonObject call{{"id", "call_1"}, {"type", "function"}, {"function", fn}};
    return {{"role", "assistant"}, {"content", QJsonValue::Null}, {"tool_calls", QJsonArray{call}}};
}
}  // namespace

class TestProviderLocal : public QObject {
    Q_OBJECT
private slots:
    void successTextAndUsage();
    void toolCallsAndStructuredOutputRequest();
    void capabilitiesFollowEndpointHost();
    void httpFailureTable();
    void malformedResponses();
    void redirectRefusedAndNotFollowed();
    void timeoutAndCancel();
    void offlineDefaultAndPolicyRefusalMakeNoConnection();
    void invalidRequestMakesNoConnection();
    void legacyCompleteStillWorks();
};

void TestProviderLocal::successTextAndUsage() {
    MockHttpServer srv;
    srv.body = completion(textMessage("hi there"), "stop", true);
    OpenAiCompatibleProvider p(localCfg(srv.url()));
    auto r = p.send(req());
    QVERIFY2(r.ok, describeFailure(r.failure).c_str());
    QCOMPARE(r.text, std::string("hi there"));
    QCOMPARE(r.model, std::string("served-model"));
    QCOMPARE(r.stopReason, StopReason::EndTurn);
    QCOMPARE(r.stopReasonRaw, std::string("stop"));
    QVERIFY(r.usage.reported);
    QCOMPARE(r.usage.inputTokens, std::int64_t(11));
    QCOMPARE(r.usage.outputTokens, std::int64_t(7));
    QVERIFY(!r.isMock);
    QCOMPARE(r.providerKind, ProviderKind::LocalCompatible);
    QVERIFY(srv.lastRequest.contains("POST /v1/chat/completions"));
    const auto body = QJsonDocument::fromJson(srv.lastBody()).object();
    QCOMPARE(body["max_tokens"].toInt(), 64);
    QCOMPARE(body["messages"].toArray().size(), 2);
    QCOMPARE(body["messages"].toArray()[0].toObject()["role"].toString(), QString("system"));
    QVERIFY(!body.contains("tools"));
    // Usage absent -> not reported (never "zero tokens used").
    MockHttpServer noUsage;
    noUsage.body = completion(textMessage("x"), "length", false);
    OpenAiCompatibleProvider p2(localCfg(noUsage.url()));
    auto r2 = p2.send(req());
    QVERIFY(r2.ok);
    QVERIFY(!r2.usage.reported);
    QCOMPARE(r2.stopReason, StopReason::MaxTokens);
}

void TestProviderLocal::toolCallsAndStructuredOutputRequest() {
    MockHttpServer srv;
    srv.body = completion(toolMessage(R"({"bars":4,"semitones":-2})"), "tool_calls", true);
    OpenAiCompatibleProvider p(localCfg(srv.url()));
    auto rq = req();
    JsonObject schema;
    schema["type"] = Json("object");
    rq.tools.push_back({"transpose", "Transpose a selection", Json(schema), true});
    rq.outputSchema = Json(schema);
    auto r = p.send(rq);
    QVERIFY2(r.ok, describeFailure(r.failure).c_str());
    QCOMPARE(r.stopReason, StopReason::ToolUse);
    QCOMPARE(r.toolCalls.size(), std::size_t(1));
    QCOMPARE(r.toolCalls[0].id, std::string("call_1"));
    QCOMPARE(r.toolCalls[0].name, std::string("transpose"));
    QCOMPARE(r.toolCalls[0].input["semitones"].asInt(), std::int64_t(-2));
    const auto body = QJsonDocument::fromJson(srv.lastBody()).object();
    const auto tool = body["tools"].toArray()[0].toObject();
    QCOMPARE(tool["type"].toString(), QString("function"));
    QCOMPARE(tool["function"].toObject()["name"].toString(), QString("transpose"));
    QCOMPARE(tool["function"].toObject()["parameters"].toObject()["type"].toString(), QString("object"));
    const auto rf = body["response_format"].toObject();
    QCOMPARE(rf["type"].toString(), QString("json_schema"));
    QCOMPARE(rf["json_schema"].toObject()["schema"].toObject()["type"].toString(), QString("object"));
}

void TestProviderLocal::capabilitiesFollowEndpointHost() {
    OpenAiCompatibleProvider loop(localCfg("http://127.0.0.1:1234/v1"));
    QVERIFY(!loop.capabilities().remote);
    QVERIFY(!loop.capabilities().requiresConsent);
    QCOMPARE(loop.capabilities().maxOutputTokens, 256);
    OpenAiCompatibleProvider remote(localCfg("https://llm.example.org/v1"));
    QVERIFY(remote.capabilities().remote);
    QVERIFY(remote.capabilities().requiresConsent);
    QCOMPARE(remote.capabilities().kind, ProviderKind::LocalCompatible);
}

void TestProviderLocal::httpFailureTable() {
    struct Row { int status; FailureKind kind; bool retry; QByteArray headers; int retryAfterMs; };
    const QList<Row> rows = {
        {400, FailureKind::InvalidRequest, false, {}, -1}, {401, FailureKind::Authentication, false, {}, -1},
        {403, FailureKind::Permission, false, {}, -1},     {404, FailureKind::NotFound, false, {}, -1},
        {429, FailureKind::RateLimited, true, "retry-after: 2\r\n", 2000},
        {500, FailureKind::ServerError, true, {}, -1},     {529, FailureKind::Overloaded, true, {}, -1},
    };
    for (const auto& row : rows) {
        MockHttpServer srv;
        srv.status = row.status;
        srv.reason = "ERR";
        srv.extraHeaders = row.headers;
        srv.body = R"({"error":{"message":"mock failure"}})";
        OpenAiCompatibleProvider p(localCfg(srv.url()));
        auto r = p.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, row.kind);
        QCOMPARE(r.failure.httpStatus, row.status);
        QCOMPARE(r.failure.retryable, row.retry);
        QCOMPARE(r.failure.retryAfterMs, row.retryAfterMs);
    }
}

void TestProviderLocal::malformedResponses() {
    const QList<QByteArray> bodies = {
        "not json",
        R"({"choices":[]})",
        completion(toolMessage("not-json-arguments"), "tool_calls", false),
        completion(toolMessage("[1,2]"), "tool_calls", false),
        completion(textMessage(QString(4 * 1024 * 1024 + 16, QChar('a'))), "stop", false),  // over the 4 MiB bound
    };
    for (const auto& b : bodies) {
        MockHttpServer srv;
        srv.body = b;
        OpenAiCompatibleProvider p(localCfg(srv.url()));
        auto r = p.send(req());
        QVERIFY2(!r.ok, b.constData());
        QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
        QVERIFY(!r.failure.retryable);
    }
}

void TestProviderLocal::redirectRefusedAndNotFollowed() {
    MockHttpServer target;
    target.body = completion(textMessage("x"), "stop", false);
    MockHttpServer redirecting;
    redirecting.status = 302;
    redirecting.reason = "Found";
    redirecting.extraHeaders = "Location: " + target.url().toUtf8() + "/chat/completions\r\n";
    OpenAiCompatibleProvider p(localCfg(redirecting.url()));
    auto r = p.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::PolicyRefused);
    QCOMPARE(r.failure.code, std::string("net.redirect"));
    QTest::qWait(200);
    QCOMPARE(target.connections, 0);
}

void TestProviderLocal::timeoutAndCancel() {
    MockHttpServer srv;
    srv.silent = true;
    OpenAiCompatibleProvider p(localCfg(srv.url(), 300));
    QElapsedTimer t;
    t.start();
    auto r = p.send(req());
    QCOMPARE(r.failure.kind, FailureKind::Timeout);
    QVERIFY(r.failure.retryable);
    QVERIFY(t.elapsed() < 5000);
    OpenAiCompatibleProvider c(localCfg(srv.url(), 10000));
    c.cancel();
    auto rc = c.send(req());
    QCOMPARE(rc.failure.kind, FailureKind::Cancelled);
    QVERIFY(!rc.failure.retryable);
    // Nothing listens: unreachable is a retryable network failure.
    QTcpServer probe;
    probe.listen(QHostAddress::LocalHost, 0);
    const quint16 port = probe.serverPort();
    mg::ai::registerPlantedStandInPort(port);  // MG-3774: a planted (refusing) stand-in, not a live model
    probe.close();
    // Windows retries SYNs to a closed loopback port for ~2 s, so allow well beyond that before the deadline.
    OpenAiCompatibleProvider dead(localCfg(QString("http://127.0.0.1:%1/v1").arg(port), 15000));
    auto rd = dead.send(req());
    QCOMPARE(rd.failure.kind, FailureKind::Network);
    QVERIFY(rd.failure.retryable);
}

void TestProviderLocal::offlineDefaultAndPolicyRefusalMakeNoConnection() {
    MockHttpServer srv;
    srv.body = completion(textMessage("x"), "stop", false);
    LlmEndpointConfig cfg;  // default network settings: Offline
    cfg.baseUrl = srv.url();
    cfg.model = "m";
    OpenAiCompatibleProvider p(cfg);
    auto r = p.send(req());
    QCOMPARE(r.failure.kind, FailureKind::Offline);
    QCOMPARE(r.failure.code, std::string("net.offline"));
    OpenAiCompatibleProvider remote(localCfg("https://llm.example.org/v1"));
    auto rr = remote.send(req());
    QCOMPARE(rr.failure.kind, FailureKind::PolicyRefused);
    QCOMPARE(rr.failure.code, std::string("net.local_only"));
    QTest::qWait(200);
    QCOMPARE(srv.connections, 0);
}

void TestProviderLocal::invalidRequestMakesNoConnection() {
    MockHttpServer srv;
    srv.body = completion(textMessage("x"), "stop", false);
    OpenAiCompatibleProvider p(localCfg(srv.url()));
    auto r = req();
    r.maxTokens = 0;
    QCOMPARE(p.send(r).failure.kind, FailureKind::InvalidRequest);
    r = req();
    r.turns.clear();
    QCOMPARE(p.send(r).failure.kind, FailureKind::InvalidRequest);
    QTest::qWait(200);
    QCOMPARE(srv.connections, 0);
}

void TestProviderLocal::legacyCompleteStillWorks() {
    MockHttpServer srv;
    srv.body = completion(textMessage("legacy"), "stop", true);
    OpenAiCompatibleProvider p(localCfg(srv.url()));
    auto r = p.complete("s", "u");
    QVERIFY(r.ok);
    QCOMPARE(r.text, std::string("legacy"));
    MockHttpServer bad;
    bad.status = 500;
    bad.body = "{}";
    OpenAiCompatibleProvider pb(localCfg(bad.url()));
    auto rb = pb.complete("s", "u");
    QVERIFY(!rb.ok);
    QVERIFY(rb.error.find("[server_error]") != std::string::npos);
    QVERIFY(rb.error.find("500") != std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_provider_local, TestProviderLocal)
#include "test_provider_local.moc"
