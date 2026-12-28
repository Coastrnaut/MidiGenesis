// MG-1357 (backlog.cap_0071.ac01_record_time_first_byte_separately): the audit record keeps the transport's connection
// set-up time and its time to the first answer byte beside the total latency. Claude and local compatible chains, built
// by the provider factory, send to fake servers on 127.0.0.1 only (fake keys, MG_NO_LIVE_CALLS=1): a 400 ms wait before
// the first byte shows in first_byte_ms and not in connect_ms; a fast first byte with a 400 ms stream shows in latency_ms
// and not in first_byte_ms. Calls that never reached the network, mock calls and older audits carry neither field, and
// the hashes do not change. Protocol tests only, never real model results; nothing is resent.
#include "mg_test_main.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
constexpr int kDelayMs = 400;
constexpr int kAtLeastMs = kDelayMs - 20;  // the mock server's timer may wake a little early (397 ms seen)
const char* kFakeKey = "sk-ant-FAKE-timing-fixture-key";

QByteArray claudeOk() {
    return QJsonDocument(QJsonObject{{"id", "msg_fake"},
                                     {"type", "message"},
                                     {"role", "assistant"},
                                     {"model", "mock-model"},
                                     {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "ok"}}}},
                                     {"stop_reason", "end_turn"},
                                     {"usage", QJsonObject{{"input_tokens", 7}, {"output_tokens", 3}}}})
        .toJson(QJsonDocument::Compact);
}
QByteArray compatibleOk() {
    const QJsonObject choice{{"index", 0}, {"message", QJsonObject{{"role", "assistant"}, {"content", "ok"}}}, {"finish_reason", "stop"}};
    return QJsonDocument(QJsonObject{{"id", "chatcmpl-1"}, {"model", "mock-model"}, {"choices", QJsonArray{choice}},
                                     {"usage", QJsonObject{{"prompt_tokens", 7}, {"completion_tokens", 3}}}})
        .toJson(QJsonDocument::Compact);
}
QByteArray ev(const char* name, const QByteArray& data) { return QByteArray("event: ") + name + "\n" + "data: " + data + "\n\n"; }

StructuredRequest request() {
    StructuredRequest r;
    r.content = SongContent::noSong();
    r.model = "mock-model";
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return r;
}
// Plant (SC-004): a layer directly above the real adapter that keeps the total latency only and drops both figures.
class TotalOnly : public ModelProvider {
public:
    explicit TotalOnly(ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    StructuredResponse send(const StructuredRequest& r) override {
        auto out = inner_.send(r);
        out.transportConnectMs.reset();
        out.transportFirstByteMs.reset();
        return out;
    }

private:
    ModelProvider& inner_;
};
std::unique_ptr<ProviderChain> claudeChain(const MockHttpServer& srv, bool consent = true, bool stream = false, int timeoutMs = 5000, bool totalOnly = false,
                                           const QString& baseUrl = {}) {
    ProviderChainOptions o;
    if (totalOnly) o.innerGuard = [](ModelProvider& adapter) -> std::unique_ptr<ModelProvider> { return std::make_unique<TotalOnly>(adapter); };
    ClaudeConfig c;
    c.baseUrl = baseUrl.isEmpty() ? QString("http://127.0.0.1:%1").arg(srv.server.serverPort()) : baseUrl;
    c.model = "mock-model";
    c.timeoutMs = timeoutMs;
    c.network.mode = NetworkMode::LocalOnly;
    c.consent = [consent] { return consent; };
    c.credential = [] { return std::optional<QString>(kFakeKey); };
    c.stream = stream;
    c.streamIdleTimeoutMs = 3000;
    o.claude = c;
    BudgetLimits limits;
    limits.maxRateLimitRetries = 0;
    o.budget = limits;
    o.unpricedApproved = !baseUrl.isEmpty();  // else a missing price refuses the request before the network policy is asked
    ProviderFactory f;
    auto chain = f.build(o);
    return chain.ok() ? std::move(chain.value()) : nullptr;
}
std::unique_ptr<ProviderChain> compatibleChain(const MockHttpServer& srv) {
    ProviderChainOptions o;
    LlmEndpointConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1/v1").arg(srv.server.serverPort());
    c.model = "mock-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.consent = [] { return true; };
    o.local = c;
    ProviderFactory f;
    auto chain = f.build(o);
    return chain.ok() ? std::move(chain.value()) : nullptr;
}

// The record's three figures from the audit JSON (what is stored), -1 when absent.
struct Figures {
    qint64 connect = -1, firstByte = -1, latency = -1;
};
Figures figures(const ProviderChain& chain) {
    Figures f;
    const Json j = auditToJson(chain.audit());
    const auto& recs = j["records"].asArray();
    if (recs.empty()) return f;
    const Json& r = recs.back();
    if (r.contains("connect_ms")) f.connect = r["connect_ms"].asInt();
    if (r.contains("first_byte_ms")) f.firstByte = r["first_byte_ms"].asInt();
    if (r.contains("latency_ms")) f.latency = r["latency_ms"].asInt();
    return f;
}
// Empty when the record holds both figures in order (FR-005); else what is wrong.
QString orderProblem(const Figures& f) {
    if (f.connect < 0) return "connect_ms missing";
    if (f.firstByte < 0) return "first_byte_ms missing";
    if (!(f.connect <= f.firstByte && f.firstByte <= f.latency)) return QString("out of order: %1 %2 %3").arg(f.connect).arg(f.firstByte).arg(f.latency);
    return {};
}
// A mock provider: answers in process, never reaches a network.
class Mock : public ModelProvider {
public:
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& r) override {
        StructuredResponse out;
        out.ok = true;
        out.isMock = true;
        out.model = r.model;
        out.text = "ok";
        out.stopReason = StopReason::EndTurn;
        return out;
    }
};
QString figuresText(const Figures& f) { return QString("connect %1, first byte %2, latency %3").arg(f.connect).arg(f.firstByte).arg(f.latency); }
}  // namespace

class TestProviderTransportTiming : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }

    // SC-001 on the Claude route.
    void slowFirstByteClaude() {
        MockHttpServer srv;
        srv.body = claudeOk();
        srv.firstByteDelayMs = kDelayMs;
        auto chain = claudeChain(srv);
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        const Figures f = figures(*chain);
        QVERIFY2(orderProblem(f).isEmpty(), qPrintable(orderProblem(f)));
        QVERIFY2(f.firstByte >= kAtLeastMs && f.connect < kDelayMs, qPrintable(figuresText(f)));
        QCOMPARE(srv.requests.size(), 1);
    }
    // SC-001 on the local compatible route.
    void slowFirstByteCompatible() {
        MockHttpServer srv;
        srv.body = compatibleOk();
        srv.firstByteDelayMs = kDelayMs;
        auto chain = compatibleChain(srv);
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        const Figures f = figures(*chain);
        QVERIFY2(orderProblem(f).isEmpty(), qPrintable(orderProblem(f)));
        QVERIFY2(f.firstByte >= kAtLeastMs && f.connect < kDelayMs, qPrintable(figuresText(f)));
        QCOMPARE(srv.requests.size(), 1);
    }
    // SC-002: the first byte comes at once and the stream lasts at least 400 ms.
    void slowStreamClaude() {
        MockHttpServer srv;
        const QByteArray start = ev("message_start", R"({"type":"message_start","message":{"id":"msg_s","type":"message","role":"assistant","content":[],"model":"mock-model","stop_reason":null,"stop_sequence":null,"usage":{"input_tokens":12,"output_tokens":1}}})");
        const QByteArray block = ev("content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"text","text":""}})");
        const QByteArray delta = ev("content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":"ok"}})");
        const QByteArray finish = ev("content_block_stop", R"({"type":"content_block_stop","index":0})") +
                                  ev("message_delta", R"({"type":"message_delta","delta":{"stop_reason":"end_turn","stop_sequence":null},"usage":{"output_tokens":9}})") +
                                  ev("message_stop", R"({"type":"message_stop"})");
        srv.chunks = {start, block, delta, delta, finish};
        srv.chunkIntervalMs = 100;  // 5 pieces: the stream lasts at least 500 ms after the headers
        auto chain = claudeChain(srv, true, true);
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        const Figures f = figures(*chain);
        QVERIFY2(orderProblem(f).isEmpty(), qPrintable(orderProblem(f)));
        QVERIFY2(f.firstByte < kDelayMs && f.latency >= kAtLeastMs, qPrintable(figuresText(f)));
    }
    // FR-004: refused before any connection (no consent): neither field; a mock call: neither field.
    void refusedAndMockHaveNone() {
        MockHttpServer srv;
        srv.body = claudeOk();
        auto chain = claudeChain(srv, false);
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY(!r.ok);
        QCOMPARE(srv.connections, 0);
        const Json j = auditToJson(chain->audit());
        for (const auto& rec : j["records"].asArray()) QVERIFY(!rec.contains("connect_ms") && !rec.contains("first_byte_ms"));

        Mock mock;
        SessionAudit a;
        RecordingProvider rec(mock, a, false, PrivacyPolicy{});
        (void)rec.send(request());
        QVERIFY(!a.records.empty());
        QVERIFY(!a.records.back().connectMs && !a.records.back().firstByteMs);
    }
    // FR-004: refused by the network policy (an address outside this computer in local-only mode): no connection, neither field.
    void policyRefusalHasNone() {
        MockHttpServer srv;
        srv.body = claudeOk();
        auto chain = claudeChain(srv, true, false, 5000, false, QStringLiteral("https://203.0.113.1"));
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY(!r.ok);
        QVERIFY2(r.failure.kind == FailureKind::PolicyRefused, r.failure.code.c_str());
        QVERIFY(!r.transportConnectMs && !r.transportFirstByteMs);
        QCOMPARE(srv.connections, 0);
        const Json j = auditToJson(chain->audit());
        for (const auto& rec : j["records"].asArray()) QVERIFY(!rec.contains("connect_ms") && !rec.contains("first_byte_ms"));
    }
    // SC-004, FR-008 (plant): a route that keeps only the total is caught by the same check the slow cases pass.
    void plantTotalOnlyFails() {
        MockHttpServer srv;
        srv.body = claudeOk();
        srv.firstByteDelayMs = kDelayMs;
        auto chain = claudeChain(srv, true, false, 5000, true);
        QVERIFY(chain);
        QVERIFY(chain->send(request()).ok);
        const Figures f = figures(*chain);
        QVERIFY2(f.latency >= kAtLeastMs, qPrintable(figuresText(f)));
        QCOMPARE(orderProblem(f), QString("connect_ms missing"));
    }
    // A server that takes the request and never answers: connect_ms only.
    void timeoutBeforeFirstByte() {
        MockHttpServer srv;
        srv.silent = true;
        auto chain = claudeChain(srv, true, false, 600);
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY(!r.ok);
        const Figures f = figures(*chain);
        QVERIFY2(f.connect >= 0 && f.firstByte < 0, qPrintable(figuresText(f)));
        QCOMPARE(srv.requests.size(), 1);  // never resent
    }
    // SC-003: an older audit read and written again gains no timing field and keeps its bytes from then on (the
    // fixture's first rewrite already adds the long-standing defaults of earlier features, so the first pass is
    // compared with the second, not with the file).
    void olderAuditRoundTrip() {
        QFile file(QStringLiteral(MG_FIXTURE_DIR) + "/r6/e13/mock-session-audit.json");
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto parsed = Json::parse(file.readAll().toStdString());
        QVERIFY(parsed.ok());
        const auto back = auditFromJson(parsed.value());
        QVERIFY(back.ok());
        const std::string again = auditToJson(back.value()).dump();
        const auto reread = auditFromJson(Json::parse(again).value());
        QVERIFY(reread.ok());
        QVERIFY(auditToJson(reread.value()).dump() == again);
        QVERIFY(again.find("connect_ms") == std::string::npos && again.find("first_byte_ms") == std::string::npos);
    }
    // FR-009: the figures are in no hash: two real calls of the same request, one recorded with them and one whose answer
    // lost them before the audit wrapper, give the same three hashes.
    void hashesUnchanged() {
        MockHttpServer srv;
        srv.body = claudeOk();
        auto chain = claudeChain(srv);
        QVERIFY(chain);
        QVERIFY(chain->send(request()).ok);
        srv.firstByteDelayMs = 50;  // other figures, too
        auto stripped = claudeChain(srv, true, false, 5000, true);
        QVERIFY(stripped);
        QVERIFY(stripped->send(request()).ok);
        QCOMPARE(srv.requests.size(), 2);
        const Json a = auditToJson(chain->audit())["records"].asArray().back();
        const Json b = auditToJson(stripped->audit())["records"].asArray().back();
        QVERIFY(a.contains("connect_ms") && a.contains("first_byte_ms"));
        QVERIFY(!b.contains("connect_ms") && !b.contains("first_byte_ms"));
        for (const char* h : {"request_hash", "response_hash", "schema_hash"}) QVERIFY2(a.contains(h) && a[h].isString(), h);
        QVERIFY(!a["request_hash"].asString().empty() && !a["response_hash"].asString().empty());
        QCOMPARE(a["request_hash"].asString(), b["request_hash"].asString());
        QCOMPARE(a["response_hash"].asString(), b["response_hash"].asString());
        QCOMPARE(a["schema_hash"].asString(), b["schema_hash"].asString());
    }
};

MG_QTEST_MAIN(test_provider_transport_timing, TestProviderTransportTiming)
#include "test_provider_transport_timing.moc"
