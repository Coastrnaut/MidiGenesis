// MG-168: Claude Messages API adapter contract tests. Every exchange is with a 127.0.0.1 mock server whose
// bodies are hand-written in the shapes documented by the official API reference (verified 2026-11-30, see
// specs/168-mg-168-claude-messages-api/research.md). No real network call, no real key: the key below is a
// fake. A real Claude call is MG-181 and is not claimed here.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/qt/claude.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kFakeKey = "test-key-not-real-0000";

ClaudeConfig cfgFor(const QString& base, int timeoutMs = 3000) {
    ClaudeConfig c;
    c.baseUrl = base;
    c.model = "claude-test-model";
    c.timeoutMs = timeoutMs;
    c.maxTokens = 1024;
    c.network.mode = NetworkMode::LocalOnly;  // the mock is loopback; the default stays Offline
    c.credential = [] { return std::optional<QString>(QString::fromLatin1(kFakeKey)); };
    c.consent = [] { return true; };  // MG-171: these protocol tests opt in explicitly
    return c;
}
QString baseOf(const MockHttpServer& s) { return QString("http://127.0.0.1:%1").arg(s.port()); }

StructuredRequest req() {
    StructuredRequest r;
    r.system = "You are a careful music assistant.";
    r.turns = {{"user", "Suggest a chord."}};
    r.maxTokens = 200;
    return r;
}

QByteArray message(const QJsonArray& content, const QString& stop, const QJsonObject& extra = {}) {
    QJsonObject o{{"id", "msg_01"}, {"type", "message"}, {"role", "assistant"}, {"model", "claude-test-model"},
                  {"content", content}, {"stop_reason", stop}, {"stop_sequence", QJsonValue::Null},
                  {"usage", QJsonObject{{"input_tokens", 25}, {"output_tokens", 9}, {"cache_creation_input_tokens", 3},
                                        {"cache_read_input_tokens", 4}}}};
    for (auto it = extra.begin(); it != extra.end(); ++it) o[it.key()] = it.value();
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}
QJsonObject textBlock(const QString& t) { return {{"type", "text"}, {"text", t}}; }

QByteArray errorBody(const QString& type, const QString& msg, const QString& code = {}) {
    QJsonObject err{{"type", type}, {"message", msg}};
    if (!code.isEmpty()) err["details"] = QJsonObject{{"error_code", code}};
    return QJsonDocument(QJsonObject{{"type", "error"}, {"error", err}, {"request_id", "req_err_1"}}).toJson(QJsonDocument::Compact);
}

std::vector<std::string> g_failureTexts;  // every failure description seen; checked for the key at the end
void remember(const StructuredResponse& r) { g_failureTexts.push_back(describeFailure(r.failure)); }
}  // namespace

class TestClaudeMessages : public QObject {
    Q_OBJECT
private slots:
    void requestContract();
    void keyCheckSeesTheSentKey();
    void successParsing();
    void usageNeedsBothCounts();
    void anErrorCanNameItsUsage();
    void aRefusedAnswerKeepsItsCounts();
    void stopReasons();
    void refusalIsAFailure();
    void errorTable();
    void refusalsBeforeAnyConnection();
    void httpsRuleAtPolicyLevel();
    void malformedBodies();
    void redirectTimeoutCancel();
    void capabilities();
    void keyNeverInFailureText();
    void effortIsOptional();
};

// MG-181: optional reasoning effort (output_config.effort). Absent by default (bodies unchanged), merged with the
// structured-output format when set, validated before anything is sent, and identical in the payload preview.
void TestClaudeMessages::effortIsOptional() {
    auto r = req();
    JsonObject schema;
    schema["type"] = Json("object");
    r.outputSchema = Json(schema);
    const QByteArray plain = buildMessagesBody(r, "m");
    QVERIFY(!QJsonDocument::fromJson(plain).object()["output_config"].toObject().contains("effort"));
    QCOMPARE(buildMessagesBody(r, "m", false, QString()), plain);
    const auto withEffort = QJsonDocument::fromJson(buildMessagesBody(r, "m", false, "low")).object();
    QCOMPARE(withEffort["output_config"].toObject()["effort"].toString(), QString("low"));
    QCOMPARE(withEffort["output_config"].toObject()["format"].toObject()["type"].toString(), QString("json_schema"));
    auto noSchema = req();
    const auto effortOnly = QJsonDocument::fromJson(buildMessagesBody(noSchema, "m", false, "high")).object();
    QCOMPARE(effortOnly["output_config"].toObject().keys(), QStringList({"effort"}));
    for (const char* ok : {"low", "medium", "high", "xhigh", "max"}) QVERIFY2(validateEffort(ok).ok(), ok);
    for (const char* bad : {"LOW ", "extreme", "low\r\nx-evil: 1", " "}) QVERIFY2(!validateEffort(bad).ok(), bad);

    MockHttpServer srv;
    srv.body = message(QJsonArray{textBlock("{}")}, "end_turn");
    auto cfg = cfgFor(baseOf(srv));
    cfg.effort = "low";
    ClaudeMessagesProvider p(cfg);
    auto resp = p.send(r);
    remember(resp);
    QVERIFY2(resp.ok, describeFailure(resp.failure).c_str());
    QCOMPARE(QJsonDocument::fromJson(srv.lastBody()).object()["output_config"].toObject()["effort"].toString(), QString("low"));
    cfg.effort = "extreme";
    ClaudeMessagesProvider bad(cfg);
    const int before = srv.requests.size();
    auto refused = bad.send(r);
    remember(refused);
    QVERIFY(!refused.ok);
    QCOMPARE(QString::fromStdString(refused.failure.code), QString("claude.effort_invalid"));
    QCOMPARE(srv.requests.size(), before);
}

void TestClaudeMessages::requestContract() {
    MockHttpServer srv;
    srv.body = message(QJsonArray{textBlock("C major")}, "end_turn");
    ClaudeMessagesProvider p(cfgFor(baseOf(srv)));
    auto r = req();
    JsonObject schema;
    schema["type"] = Json("object");
    r.tools.push_back({"suggest_chord", "Suggest one chord", Json(schema), true});
    r.outputSchema = Json(schema);
    auto resp = p.send(r);
    remember(resp);
    QVERIFY2(resp.ok, describeFailure(resp.failure).c_str());
    QVERIFY(srv.lastRequest.startsWith("POST /v1/messages HTTP/1.1"));
    QCOMPARE(srv.lastHeader("anthropic-version"), QByteArray("2026-10-21"));
    QCOMPARE(QByteArray(kAnthropicApiVersion), QByteArray("2026-10-21"));
    QCOMPARE(srv.lastHeader("authorization"), QByteArray("Bearer ") + kFakeKey);
    QVERIFY(srv.lastHeader("x-api-key").isEmpty());
    QVERIFY(srv.lastHeader("content-type").startsWith("application/json"));
    const auto body = QJsonDocument::fromJson(srv.lastBody()).object();
    QCOMPARE(body["model"].toString(), QString("claude-test-model"));
    QCOMPARE(body["max_tokens"].toInt(), 200);
    QCOMPARE(body["system"].toString(), QString("You are a careful music assistant."));
    const auto msg0 = body["messages"].toArray()[0].toObject();
    QCOMPARE(msg0["role"].toString(), QString("user"));
    QCOMPARE(msg0["content"].toArray()[0].toObject()["type"].toString(), QString("text"));
    QCOMPARE(msg0["content"].toArray()[0].toObject()["text"].toString(), QString("Suggest a chord."));
    const auto tool = body["tools"].toArray()[0].toObject();
    QCOMPARE(tool["name"].toString(), QString("suggest_chord"));
    QCOMPARE(tool["description"].toString(), QString("Suggest one chord"));
    QCOMPARE(tool["input_schema"].toObject()["type"].toString(), QString("object"));
    QCOMPARE(tool["strict"].toBool(), true);
    QCOMPARE(body["output_config"].toObject()["format"].toObject()["type"].toString(), QString("json_schema"));
    QCOMPARE(body["output_config"].toObject()["format"].toObject()["schema"].toObject()["type"].toString(), QString("object"));
    for (const char* banned : {"temperature", "top_p", "top_k", "stream"}) QVERIFY2(!body.contains(banned), banned);
    // The selected model is always the configured one; there is no built-in default.
    QVERIFY(ClaudeConfig().model.isEmpty());
}

// MG-1134 FR-027: usage counts as reported only with both counts as integers of 0 or more.
void TestClaudeMessages::usageNeedsBothCounts() {
    const auto reported = [](const QJsonObject& usage) {
        return parseMessagesResponse(message(QJsonArray{textBlock("x")}, "end_turn", QJsonObject{{"usage", usage}})).usage.reported;
    };
    QVERIFY(reported({{"input_tokens", 25}, {"output_tokens", 0}}));
    QVERIFY(!reported({}));
    QVERIFY(!reported({{"input_tokens", 25}}));
    QVERIFY(!reported({{"output_tokens", 9}}));
    QVERIFY(!reported({{"input_tokens", "25"}, {"output_tokens", 9}}));
    QVERIFY(!reported({{"input_tokens", 25}, {"output_tokens", 9.5}}));
    QVERIFY(!reported({{"input_tokens", -1}, {"output_tokens", 9}}));
    // A cache count left out or null is 0; one that is there but unusable is not.
    const auto cached = [&](const QString& name, const QJsonValue& value) {
        return reported({{"input_tokens", 25}, {"output_tokens", 9}, {name, value}});
    };
    for (const char* name : {"cache_creation_input_tokens", "cache_read_input_tokens"}) {
        QVERIFY(cached(name, 3));
        QVERIFY(cached(name, QJsonValue::Null));
        QVERIFY(!cached(name, "3"));
        QVERIFY(!cached(name, -3));
    }
    QVERIFY(cached("cache_creation", QJsonObject{{"ephemeral_1h_input_tokens", 2}}));
    QVERIFY(cached("cache_creation", QJsonValue::Null));
    QVERIFY(!cached("cache_creation", QJsonObject{{"ephemeral_1h_input_tokens", 1.5}}));
    QVERIFY(!cached("cache_creation", "x"));
    // MG-5240: a question has at least one input token, new or from the cache. Another address that speaks this format can answer 0.
    QVERIFY(!reported({{"input_tokens", 0}, {"output_tokens", 0}}));
    QVERIFY(!reported({{"input_tokens", 0}, {"output_tokens", 9}, {"cache_creation_input_tokens", 0}, {"cache_read_input_tokens", 0}}));
    QVERIFY(reported({{"input_tokens", 0}, {"output_tokens", 9}, {"cache_read_input_tokens", 25}}));
    QVERIFY(reported({{"input_tokens", 0}, {"output_tokens", 9}, {"cache_creation_input_tokens", 25}}));
}

namespace {
// 3 USD and 15 USD for a million tokens; the stand-in server on this computer counts as a paid address.
PriceTable testPrices() {
    PriceTable t;
    (void)t.set(ModelPrice{"claude-test-model", 3.0, 15.0, std::nullopt, std::nullopt, "USD"});
    return t;
}
StructuredRequest pricedRequest() {
    auto r = req();
    r.model = "claude-test-model";
    return r;
}
bool sameCost(double usd, std::int64_t in, std::int64_t out) { return qAbs(usd - (static_cast<double>(in) * 3.0 + static_cast<double>(out) * 15.0) / 1e6) < 1e-9; }
}  // namespace

// MG-5240 FR-016 (ruling 462): a usage in the body of an error never lowers what is booked. When it names a token, whole or not, the
// worst case stays, or the higher amount, also after an error that is otherwise free. Without a token the status decides.
void TestClaudeMessages::anErrorCanNameItsUsage() {
    const PreflightEstimate worst = preflightEstimate(pricedRequest(), testPrices(), "claude-test-model");
    struct Case {
        const char* usage;  // nullptr: none
        std::int64_t in, out;  // the counts that can be read
    };
    for (const Case& c : {Case{R"({"input_tokens":5,"output_tokens":7})", 5, 7}, Case{R"({"input_tokens":5,"output_tokens":3000})", 5, 3000},
                          Case{R"({"input_tokens":20000,"output_tokens":3000})", 20000, 3000}, Case{R"({"output_tokens":7})", 0, 7},
                          Case{R"({"output_tokens":3000})", 0, 3000}, Case{R"({"input_tokens":5})", 5, 0}, Case{R"({"input_tokens":0,"output_tokens":0})", 0, 0},
                          Case{"{}", 0, 0}, Case{R"("none")", 0, 0}, Case{nullptr, 0, 0}})
        for (const int status : {401, 429, 529}) {
            MockHttpServer srv;
            srv.status = status;
            srv.reason = "ERR";
            srv.extraHeaders = "x-should-retry: false\r\n";
            srv.body = errorBody("some_error", "no");
            if (c.usage) srv.body.insert(1, QByteArray("\"usage\":") + c.usage + ",");
            ClaudeMessagesProvider inner(cfgFor(baseOf(srv)));
            BudgetLimits once;
            once.maxRateLimitRetries = 0;
            BudgetedProvider p(inner, once, testPrices());
            p.expectNamedModel(true);  // as the studio does for every paid address
            const auto r = p.send(pricedRequest());
            remember(r);
            const QByteArray label = QByteArray::number(status) + " " + QByteArray(c.usage ? c.usage : "no usage");
            QVERIFY2(!r.ok && !r.usage.reported && r.usage.inputTokens == c.in && r.usage.outputTokens == c.out, label.constData());
            const bool free = c.in == 0 && c.out == 0 && status != 529;
            const std::int64_t in = free ? 0 : std::max(worst.inputTokens, c.in), out = free ? 0 : std::max(worst.outputTokens, c.out);
            const auto t = p.ledger().totals();
            QVERIFY2(t.inputTokens == in && t.outputTokens == out && sameCost(t.knownCost, in, out), (label + " booked " + QByteArray::number(t.knownCost, 'f', 6)).constData());
        }
}

// MG-5240 FR-015: a whole answer that this program refuses (a tool call without a name or with a text as its input) is booked at the
// higher of the worst case and its own counts.
void TestClaudeMessages::aRefusedAnswerKeepsItsCounts() {
    const PreflightEstimate worst = preflightEstimate(pricedRequest(), testPrices(), "claude-test-model");
    const QJsonObject nameless{{"type", "tool_use"}, {"id", "t"}, {"name", ""}, {"input", QJsonObject{}}};
    const QJsonObject textInput{{"type", "tool_use"}, {"id", "t"}, {"name", "x"}, {"input", "str"}};
    for (const QJsonObject& call : {nameless, textInput})
        for (const auto& [in, out] : {std::pair<std::int64_t, std::int64_t>{5, 7}, {5, 3000}, {20000, 7}}) {
            MockHttpServer srv;
            srv.body = message(QJsonArray{call}, "tool_use", QJsonObject{{"usage", QJsonObject{{"input_tokens", qint64{in}}, {"output_tokens", qint64{out}}}}});
            ClaudeMessagesProvider inner(cfgFor(baseOf(srv)));
            BudgetedProvider p(inner, {}, testPrices());
            const auto r = p.send(pricedRequest());
            remember(r);
            QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
            QVERIFY(!r.model.empty());  // MG-5239 FR-030: paid at the price of the model that it names
            QVERIFY(!r.usage.reported && r.usage.inputTokens == in && r.usage.outputTokens == out);
            const auto t = p.ledger().totals();
            const std::int64_t bookedIn = std::max(worst.inputTokens, in), bookedOut = std::max(worst.outputTokens, out);
            QVERIFY(t.inputTokens == bookedIn && t.outputTokens == bookedOut && sameCost(t.knownCost, bookedIn, bookedOut));
        }
}

void TestClaudeMessages::successParsing() {
    MockHttpServer srv;
    QJsonObject tool{{"type", "tool_use"}, {"id", "toolu_01"}, {"name", "suggest_chord"}, {"input", QJsonObject{{"root", "C"}, {"quality", "maj7"}}}};
    QJsonObject thinking{{"type", "thinking"}, {"thinking", ""}, {"signature", "sig"}};
    srv.body = message(QJsonArray{thinking, textBlock("Try "), textBlock("Cmaj7."), tool}, "tool_use");
    srv.extraHeaders = "request-id: req_header_42\r\n";
    ClaudeMessagesProvider p(cfgFor(baseOf(srv)));
    auto r = p.send(req());
    remember(r);
    QVERIFY2(r.ok, describeFailure(r.failure).c_str());
    QCOMPARE(r.text, std::string("Try Cmaj7."));
    QCOMPARE(r.toolCalls.size(), std::size_t(1));
    QCOMPARE(r.toolCalls[0].id, std::string("toolu_01"));
    QCOMPARE(r.toolCalls[0].name, std::string("suggest_chord"));
    QCOMPARE(r.toolCalls[0].input["quality"].asString(), std::string("maj7"));
    QCOMPARE(r.stopReason, StopReason::ToolUse);
    QVERIFY(r.usage.reported);
    QCOMPARE(r.usage.inputTokens, std::int64_t(25));
    QCOMPARE(r.usage.outputTokens, std::int64_t(9));
    QCOMPARE(r.usage.cacheCreationInputTokens, std::int64_t(3));
    QCOMPARE(r.usage.cacheReadInputTokens, std::int64_t(4));
    QCOMPARE(r.model, std::string("claude-test-model"));
    QCOMPARE(r.requestId, std::string("req_header_42"));
    QCOMPARE(r.providerKind, ProviderKind::Claude);
    QVERIFY(!r.isMock);
}

void TestClaudeMessages::stopReasons() {
    struct Row { const char* raw; StopReason expected; };
    const Row rows[] = {{"end_turn", StopReason::EndTurn},       {"max_tokens", StopReason::MaxTokens},
                        {"stop_sequence", StopReason::StopSequence}, {"tool_use", StopReason::ToolUse},
                        {"pause_turn", StopReason::PauseTurn},     {"model_context_window_exceeded", StopReason::ContextWindowExceeded},
                        {"a_future_reason", StopReason::Unknown}};
    for (const auto& row : rows) {
        auto r = parseMessagesResponse(message(QJsonArray{textBlock("x")}, row.raw));
        QVERIFY2(r.ok, row.raw);
        QCOMPARE(r.stopReason, row.expected);
        QCOMPARE(r.stopReasonRaw, std::string(row.raw));
    }
}

void TestClaudeMessages::refusalIsAFailure() {
    QJsonObject details{{"type", "refusal"}, {"category", "cyber"}, {"explanation", "declined"}};
    auto r = parseMessagesResponse(message(QJsonArray{textBlock("partial")}, "refusal", QJsonObject{{"stop_details", details}}));
    remember(r);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Refusal);
    QVERIFY(!r.failure.retryable);
    QCOMPARE(r.stopReason, StopReason::Refusal);
    QVERIFY(r.text.empty());
    QVERIFY(r.failure.message.find("cyber") != std::string::npos);
}

void TestClaudeMessages::errorTable() {
    struct Row { int status; QString type; QString code; QByteArray headers; FailureKind kind; bool retry; int retryAfterMs; bool jsonBody; };
    const QList<Row> rows = {
        {400, "invalid_request_error", {}, {}, FailureKind::InvalidRequest, false, -1, true},
        {401, "authentication_error", {}, {}, FailureKind::Authentication, false, -1, true},
        {402, "billing_error", {}, {}, FailureKind::SpendLimit, false, -1, true},
        {403, "permission_error", {}, {}, FailureKind::Permission, false, -1, true},
        {404, "not_found_error", {}, {}, FailureKind::NotFound, false, -1, true},
        {413, "request_too_large", {}, {}, FailureKind::InvalidRequest, false, -1, true},
        {429, "rate_limit_error", {}, "retry-after: 7\r\n", FailureKind::RateLimited, true, 7000, true},
        {429, "rate_limit_error", "enforced_spend_limit_reached", {}, FailureKind::SpendLimit, false, -1, true},
        {500, "api_error", {}, {}, FailureKind::ServerError, true, -1, true},
        {500, "api_error", {}, "x-should-retry: false\r\n", FailureKind::ServerError, false, -1, true},
        {504, "timeout_error", {}, {}, FailureKind::Timeout, true, -1, true},
        {529, "overloaded_error", {}, {}, FailureKind::Overloaded, true, -1, true},
        {503, {}, {}, {}, FailureKind::ServerError, true, -1, false},
    };
    for (const auto& row : rows) {
        MockHttpServer srv;
        srv.status = row.status;
        srv.reason = "ERR";
        srv.extraHeaders = row.headers;
        srv.body = row.jsonBody ? errorBody(row.type, "mock error message", row.code) : QByteArray("<html>gateway</html>");
        ClaudeMessagesProvider p(cfgFor(baseOf(srv)));
        auto r = p.send(req());
        remember(r);
        const QByteArray label = QByteArray::number(row.status) + " " + row.type.toUtf8() + " " + row.code.toUtf8();
        QVERIFY2(!r.ok, label.constData());
        QVERIFY2(r.failure.kind == row.kind, (label + " kind " + QByteArray::fromStdString(failureKindName(r.failure.kind))).constData());
        QVERIFY2(r.failure.retryable == row.retry, label.constData());
        QCOMPARE(r.failure.retryAfterMs, row.retryAfterMs);
        QCOMPARE(r.failure.httpStatus, row.status);
        if (row.jsonBody) {
            QCOMPARE(r.requestId, std::string("req_err_1"));
            QVERIFY(r.failure.message.find(row.type.toStdString()) != std::string::npos);
        }
    }
}

void TestClaudeMessages::refusalsBeforeAnyConnection() {
    MockHttpServer srv;
    srv.body = message(QJsonArray{textBlock("x")}, "end_turn");
    auto expect = [&](ClaudeConfig c, FailureKind k) {
        ClaudeMessagesProvider p(std::move(c));
        auto r = p.send(req());
        remember(r);
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, k);
    };
    auto offline = cfgFor(baseOf(srv));
    offline.network = NetworkSettings{};  // default: Offline
    expect(offline, FailureKind::Offline);
    auto noKey = cfgFor(baseOf(srv));
    noKey.credential = [] { return std::optional<QString>(); };
    expect(noKey, FailureKind::CredentialMissing);
    auto blankKey = cfgFor(baseOf(srv));
    blankKey.credential = [] { return std::optional<QString>(QString("   ")); };
    expect(blankKey, FailureKind::CredentialMissing);
    auto nullSource = cfgFor(baseOf(srv));
    nullSource.credential = nullptr;
    expect(nullSource, FailureKind::CredentialMissing);
    auto noModel = cfgFor(baseOf(srv));
    noModel.model.clear();
    expect(noModel, FailureKind::InvalidRequest);
    ClaudeConfig official;  // official base, approved-remote but nothing allowlisted
    official.model = "claude-test-model";
    official.network.mode = NetworkMode::ApprovedRemote;
    official.credential = [] { return std::optional<QString>(QString::fromLatin1(kFakeKey)); };
    expect(official, FailureKind::PolicyRefused);
    QTest::qWait(200);
    QCOMPARE(srv.connections, 0);
}

void TestClaudeMessages::httpsRuleAtPolicyLevel() {
    NetworkSettings s;
    s.mode = NetworkMode::ApprovedRemote;
    s.allowlist = knownProviderEntries();
    QVERIFY(evaluateEndpoint(QString(kAnthropicApiBase) + "/v1/messages", s).allowed);
    const auto plain = evaluateEndpoint("http://api.anthropic.com/v1/messages", s);
    QVERIFY(!plain.allowed);
    QCOMPARE(plain.code, QString("net.scheme"));
    QVERIFY(!evaluateEndpoint("https://api.anthropic.com.evil.example/v1/messages", s).allowed);
}

void TestClaudeMessages::malformedBodies() {
    const QList<QByteArray> bodies = {
        "not json",
        R"({"type":"error_like","content":[]})",
        R"({"type":"message","role":"assistant","stop_reason":"end_turn"})",
        message(QJsonArray{QJsonObject{{"type", "tool_use"}, {"name", "x"}, {"input", QJsonObject{}}}}, "tool_use"),
        message(QJsonArray{QJsonObject{{"type", "tool_use"}, {"id", "t"}, {"name", "x"}, {"input", "str"}}}, "tool_use"),
    };
    for (const auto& b : bodies) {
        MockHttpServer srv;
        srv.body = b;
        ClaudeMessagesProvider p(cfgFor(baseOf(srv)));
        auto r = p.send(req());
        remember(r);
        QVERIFY2(!r.ok, b.left(60).constData());
        QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
        QCOMPARE(r.model.empty(), !b.contains("\"model\""));  // MG-5239 FR-030
    }
}

void TestClaudeMessages::redirectTimeoutCancel() {
    MockHttpServer target;
    target.body = message(QJsonArray{textBlock("x")}, "end_turn");
    MockHttpServer redirecting;
    redirecting.status = 307;
    redirecting.reason = "Temporary Redirect";
    redirecting.extraHeaders = "Location: " + baseOf(target).toUtf8() + "/v1/messages\r\n";
    ClaudeMessagesProvider p(cfgFor(baseOf(redirecting)));
    auto r = p.send(req());
    remember(r);
    QCOMPARE(r.failure.kind, FailureKind::PolicyRefused);
    QCOMPARE(r.failure.code, std::string("net.redirect"));
    MockHttpServer silent;
    silent.silent = true;
    ClaudeMessagesProvider slow(cfgFor(baseOf(silent), 300));
    auto rt = slow.send(req());
    remember(rt);
    QCOMPARE(rt.failure.kind, FailureKind::Timeout);
    ClaudeMessagesProvider c(cfgFor(baseOf(silent), 10000));
    c.cancel();
    auto rc = c.send(req());
    remember(rc);
    QCOMPARE(rc.failure.kind, FailureKind::Cancelled);
    QTest::qWait(200);
    QCOMPARE(target.connections, 0);
}

void TestClaudeMessages::capabilities() {
    ClaudeMessagesProvider p(cfgFor("http://127.0.0.1:1"));
    const auto c = p.capabilities();
    QCOMPARE(c.kind, ProviderKind::Claude);
    QVERIFY(c.remote && c.requiresCredential && c.requiresConsent && c.toolUse && c.structuredOutput && c.systemPrompt);
    QCOMPARE(c.maxOutputTokens, 1024);
    QCOMPARE(p.name(), std::string("claude@127.0.0.1:1"));
    QVERIFY(!p.isMock());
}

void TestClaudeMessages::keyNeverInFailureText() {
    // A buggy or hostile server echoes the key in its error message and request id.
    MockHttpServer echo;
    echo.status = 401;
    echo.reason = "Unauthorized";
    echo.extraHeaders = QByteArray("request-id: req_") + kFakeKey + "\r\n";
    echo.body = errorBody("authentication_error", QString("bad key ") + kFakeKey);
    ClaudeMessagesProvider p(cfgFor(baseOf(echo)));
    auto r = p.send(req());
    remember(r);
    QCOMPARE(r.failure.kind, FailureKind::Authentication);
    QVERIFY(r.failure.message.find("[REDACTED]") != std::string::npos);
    QVERIFY(r.requestId.find(kFakeKey) == std::string::npos);
    QVERIFY(g_failureTexts.size() >= 20);
    for (const auto& t : g_failureTexts) QVERIFY2(t.find(kFakeKey) == std::string::npos, t.c_str());
}

// MG-5429: the check gets the key that would be sent; its refusal sends nothing.
void TestClaudeMessages::keyCheckSeesTheSentKey() {
    MockHttpServer server;
    server.body = message({textBlock("ok")}, "end_turn");
    ClaudeMessagesProvider p(cfgFor(baseOf(server)));
    StructuredRequest r = req();
    std::string seen;
    r.keyCheck = [&seen](const std::string& key) {
        seen = key;
        return Status::fail("test.other_key", "another key");
    };
    const auto refused = p.send(r);
    QCOMPARE(QString::fromStdString(refused.failure.code), QString("test.other_key"));
    QVERIFY(failedBeforeSending(refused.failure));
    QVERIFY(seen == kFakeKey);
    QCOMPARE(server.requests.size(), 0);
    r.keyCheck = [](const std::string&) { return okStatus(); };
    QVERIFY(p.send(r).ok);
    QCOMPARE(server.requests.size(), 1);
}

MG_QTEST_GUILESS_MAIN(test_claude_messages, TestClaudeMessages)
#include "test_claude_messages.moc"
