// MG-177: typed failures for both adapters, bounded backoff end to end and no silent remote fallback. All traffic
// goes to 127.0.0.1 mock servers with fake keys; message texts below are synthetic fixtures, not copied provider
// output. Protocol evidence only, never a real model run (MG-181).
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
ClaudeConfig claudeFor(const MockHttpServer& s) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>(QStringLiteral("test-key-not-real-0000")); };
    c.consent = [] { return true; };
    return c;
}
LlmEndpointConfig localFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "local-test-model";
    c.timeoutMs = 5000;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
StructuredRequest req() {
    StructuredRequest r;
    r.model = "local-test-model";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}
QByteArray claudeError(const QString& type, const QString& message) {
    return QJsonDocument(QJsonObject{{"type", "error"}, {"error", QJsonObject{{"type", type}, {"message", message}}}, {"request_id", "req_x"}})
        .toJson(QJsonDocument::Compact);
}
QByteArray claudeMessage(const QString& stop, const QJsonObject& extra = {}) {
    QJsonObject o{{"type", "message"}, {"role", "assistant"}, {"model", "claude-test-model"},
                  {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "partial"}}}}, {"stop_reason", stop},
                  {"usage", QJsonObject{{"input_tokens", 10}, {"output_tokens", 5}}}};
    for (auto it = extra.begin(); it != extra.end(); ++it) o[it.key()] = it.value();
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
const QByteArray kClaudeOk = claudeMessage("end_turn");
const QByteArray kLocalOk = R"({"id":"c1","model":"local-test-model","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}]})";

struct Row {
    const char* label;
    int status;
    QByteArray body;
    QByteArray headers;
    FailureKind kind;
    bool retry;
};
}  // namespace

class TestResilienceHttp : public QObject {
    Q_OBJECT
private slots:
    void claudeFailureTable();
    void compatibleFailureTable();
    void resilientRetryEndToEnd();
    void authenticationIsNotRetried();
    void remoteCompatibleFallbackIsRefusedBeforeAnyConnection();
};

void TestResilienceHttp::claudeFailureTable() {
    const QList<Row> rows = {
        {"401", 401, claudeError("authentication_error", "invalid x-api-key"), {}, FailureKind::Authentication, false},
        {"403", 403, claudeError("permission_error", "no access"), {}, FailureKind::Permission, false},
        {"404", 404, claudeError("not_found_error", "no such model"), {}, FailureKind::NotFound, false},
        {"400", 400, claudeError("invalid_request_error", "messages: field required"), {}, FailureKind::InvalidRequest, false},
        {"413", 413, claudeError("request_too_large", "too many bytes"), {}, FailureKind::InvalidRequest, false},
        {"429", 429, claudeError("rate_limit_error", "slow down"), "retry-after: 1\r\n", FailureKind::RateLimited, true},
        {"429 ramp", 429,
         R"({"type":"error","error":{"type":"rate_limit_error","message":"ramping too fast","details":{"error_code":"ramp_limit_exceeded"}},"request_id":"req_x"})",
         "retry-after: 1\r\n", FailureKind::RateLimited, true},
        {"500", 500, claudeError("api_error", "internal"), {}, FailureKind::ServerError, true},
        {"500 no-retry", 500, claudeError("api_error", "internal"), "x-should-retry: false\r\n", FailureKind::ServerError, false},
        {"502 html", 502, "<html>bad gateway</html>", {}, FailureKind::ServerError, true},
        {"504", 504, claudeError("timeout_error", "timed out"), {}, FailureKind::Timeout, true},
        {"529", 529, claudeError("overloaded_error", "overloaded"), {}, FailureKind::Overloaded, true},
        {"spend 400", 400, claudeError("invalid_request_error", "You have reached your specified API usage limits. You will regain access later."), {},
         FailureKind::SpendLimit, false},
        {"context 400", 400, claudeError("invalid_request_error", "prompt is too long: 300000 tokens > 200000 maximum"), {},
         FailureKind::ContextExhausted, false},
        {"context stop", 200, claudeMessage("model_context_window_exceeded"), {}, FailureKind::ContextExhausted, false},
        {"refusal", 200, claudeMessage("refusal", QJsonObject{{"stop_details", QJsonObject{{"type", "refusal"}, {"category", "cyber"}}}}), {},
         FailureKind::Refusal, false},
        {"not json", 200, "not json at all", {}, FailureKind::MalformedResponse, false},
        {"truncated", 200, R"({"type":"message","content":[{"type":"te)", {}, FailureKind::MalformedResponse, false},
        {"wrong shape", 200, R"({"foo":1})", {}, FailureKind::MalformedResponse, false},
    };
    for (const auto& row : rows) {
        MockHttpServer srv;
        srv.status = row.status;
        srv.reason = "X";
        srv.body = row.body;
        srv.extraHeaders = row.headers;
        ClaudeMessagesProvider p(claudeFor(srv));
        const auto r = p.send(req());
        QVERIFY2(!r.ok, row.label);
        QVERIFY2(r.failure.kind == row.kind, (QByteArray(row.label) + " -> " + QByteArray::fromStdString(failureKindName(r.failure.kind))).constData());
        QVERIFY2(r.failure.retryable == row.retry, row.label);
        QVERIFY2(!adviseFailure(r.failure).remediation.empty(), row.label);
        QVERIFY2(r.failure.message.find("test-key-not-real") == std::string::npos, row.label);
        if (QByteArray(row.label) == "429 ramp") QCOMPARE(r.failure.retryAfterMs, 1000);
        QCOMPARE(srv.requests.size(), 1);
    }
}

void TestResilienceHttp::compatibleFailureTable() {
    const QList<Row> rows = {
        {"401", 401, R"({"error":{"message":"invalid token","type":"auth"}})", {}, FailureKind::Authentication, false},
        {"403", 403, R"({"error":{"message":"forbidden"}})", {}, FailureKind::Permission, false},
        {"404 model", 404, R"({"error":{"message":"model not loaded","code":"model_not_found"}})", {}, FailureKind::NotFound, false},
        {"400", 400, R"({"error":{"message":"bad field"}})", {}, FailureKind::InvalidRequest, false},
        {"429", 429, R"({"error":{"message":"busy"}})", "retry-after: 1\r\n", FailureKind::RateLimited, true},
        {"500", 500, R"({"error":{"message":"crash"}})", {}, FailureKind::ServerError, true},
        {"500 no-retry", 500, R"({"error":{"message":"crash"}})", "x-should-retry: false\r\n", FailureKind::ServerError, false},
        {"503 text", 503, "Service Unavailable", {}, FailureKind::ServerError, true},
        {"529", 529, R"({"error":{"message":"overloaded"}})", {}, FailureKind::Overloaded, true},
        {"context code", 400, R"({"error":{"message":"too big","type":"invalid_request_error","code":"context_length_exceeded"}})", {},
         FailureKind::ContextExhausted, false},
        {"context string", 400, R"({"error":"the request exceeds the context length of the loaded model"})", {}, FailureKind::ContextExhausted, false},
        {"not json", 200, "not json", {}, FailureKind::MalformedResponse, false},
        {"truncated", 200, R"({"choices":[{"message":)", {}, FailureKind::MalformedResponse, false},
        {"no choices", 200, R"({"choices":[]})", {}, FailureKind::MalformedResponse, false},
    };
    for (const auto& row : rows) {
        MockHttpServer srv;
        srv.status = row.status;
        srv.reason = "X";
        srv.body = row.body;
        srv.extraHeaders = row.headers;
        OpenAiCompatibleProvider p(localFor(srv));
        const auto r = p.send(req());
        QVERIFY2(!r.ok, row.label);
        QVERIFY2(r.failure.kind == row.kind, (QByteArray(row.label) + " -> " + QByteArray::fromStdString(failureKindName(r.failure.kind))).constData());
        QVERIFY2(r.failure.retryable == row.retry, row.label);
        QVERIFY2(!adviseFailure(r.failure).remediation.empty(), row.label);
        QCOMPARE(srv.requests.size(), 1);
    }
}

void TestResilienceHttp::resilientRetryEndToEnd() {
    auto fast = resilientRetryPolicy();
    fast.baseDelayMs = 1;
    fast.maxDelayMs = 4;
    {
        MockHttpServer srv;
        srv.script = {{429, "X", claudeError("rate_limit_error", "slow down"), {}}, {429, "X", claudeError("rate_limit_error", "slow down"), {}},
                      {200, "OK", kClaudeOk, {}}};
        ClaudeMessagesProvider p(claudeFor(srv));
        BudgetedProvider b(p, {}, {});
        b.setRetryPolicy(fast);
        const auto r = b.send(req());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QCOMPARE(srv.requests.size(), 3);
        QCOMPARE(b.ledger().totals().attempts, 3);
    }
    // Owner rule: 5xx answers and overload are never resent automatically; exactly one request reaches the server.
    for (int status : {500, 502, 503, 529}) {
        MockHttpServer srv;
        srv.script = {{status, "X", R"({"error":{"message":"crash"}})", {}}, {200, "OK", kLocalOk, {}}};
        OpenAiCompatibleProvider p(localFor(srv));
        BudgetedProvider b(p, {}, {});
        b.setRetryPolicy(fast);
        QVERIFY(!b.send(req()).ok);
        QCOMPARE(srv.requests.size(), 1);
    }
}

void TestResilienceHttp::authenticationIsNotRetried() {
    MockHttpServer srv;
    srv.script = {{401, "X", claudeError("authentication_error", "bad key"), {}}, {200, "OK", kClaudeOk, {}}};
    ClaudeMessagesProvider p(claudeFor(srv));
    BudgetedProvider b(p, {}, {});
    b.setRetryPolicy(resilientRetryPolicy());
    QCOMPARE(b.send(req()).failure.kind, FailureKind::Authentication);
    QCOMPARE(srv.requests.size(), 1);
}

void TestResilienceHttp::remoteCompatibleFallbackIsRefusedBeforeAnyConnection() {
    MockHttpServer primarySrv;
    primarySrv.status = 529;
    primarySrv.body = R"({"error":{"message":"overloaded"}})";
    OpenAiCompatibleProvider primary(localFor(primarySrv));
    LlmEndpointConfig rc;
    rc.baseUrl = "https://compatible.example.test/v1";
    rc.model = "remote-model";
    rc.network.mode = NetworkMode::ApprovedRemote;
    rc.network.allowlist = {{"compatible.example.test", 443, "test", false}};
    rc.consent = [] { return true; };
    OpenAiCompatibleProvider remote(rc);
    QVERIFY(remote.capabilities().remote);
    FallbackNotice notice;
    const auto r = sendWithVisibleFallback(primary, &remote, req(), &notice);
    QCOMPARE(r.failure.kind, FailureKind::RemoteFallbackRefused);
    QCOMPARE(primarySrv.requests.size(), 0);  // refused before anything is sent
    QCOMPARE(remote.last().httpStatus, 0);
    QCOMPARE(remote.last().elapsedMs, qint64(0));
    QVERIFY(!notice.usedFallback);
}

MG_QTEST_GUILESS_MAIN(test_resilience_http, TestResilienceHttp)
#include "test_resilience_http.moc"
