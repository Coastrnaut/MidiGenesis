// MG-1356 (backlog.cap_0070.ac01): the recorded provider latency starts after the key lookup. Claude and local
// compatible chains, built by the provider factory, send to a fake server on 127.0.0.1 (never anywhere else) with a key
// lookup slowed by 400 ms. The audit record's latency and the chain's elapsed time (studio status) stay under 400 ms,
// the lookup time is never written to the audit JSON, retries add up the lookup of every attempt, failures after the
// lookup are timed the same way and a request refused before the lookup reports none. Fake keys only; protocol tests,
// never real model results.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>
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
constexpr int kLookupMs = 400;
const char* kFakeKey = "sk-ant-FAKE-latency-fixture-key";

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
    return QJsonDocument(QJsonObject{{"id", "chatcmpl-1"},
                                     {"model", "mock-model"},
                                     {"choices", QJsonArray{choice}},
                                     {"usage", QJsonObject{{"prompt_tokens", 7}, {"completion_tokens", 3}}}})
        .toJson(QJsonDocument::Compact);
}
StructuredRequest request() {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "mock-model";
    r.system = "system";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    return r;
}
// A key lookup that takes kLookupMs (a slow secure-storage read), counting its calls.
std::function<std::optional<QString>()> slowKey(int* calls, bool present = true) {
    return [calls, present]() -> std::optional<QString> {
        ++*calls;
        QThread::msleep(kLookupMs);
        if (!present) return std::nullopt;
        return QString(kFakeKey);
    };
}
std::unique_ptr<ProviderChain> claudeChain(const MockHttpServer& srv, std::function<std::optional<QString>()> key, bool consent = true) {
    ProviderChainOptions o;
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(srv.server.serverPort());
    c.model = "mock-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.consent = [consent] { return consent; };
    c.credential = std::move(key);
    o.claude = c;
    BudgetLimits limits;
    limits.maxRateLimitRetries = 1;
    limits.maxRetryWaitMs = 1000;
    o.budget = limits;
    ProviderFactory f;
    auto chain = f.build(o);
    return chain.ok() ? std::move(chain.value()) : nullptr;
}
qint64 auditLatency(const ProviderChain& chain) {
    const auto& recs = chain.audit().records;
    return recs.empty() || !recs.back().latencyMs ? -1 : *recs.back().latencyMs;
}
}  // namespace

class TestProviderLatency : public QObject {
    Q_OBJECT
private slots:
    void claudeLatencyExcludesKeyLookup() {
        MockHttpServer srv;
        srv.body = claudeOk();
        int calls = 0;
        auto chain = claudeChain(srv, slowKey(&calls));
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QCOMPARE(calls, 1);
        QVERIFY(r.credentialReadMs >= kLookupMs - 20);  // the lookup was measured
        const qint64 audited = auditLatency(*chain);
        QVERIFY2(audited >= 0 && audited < kLookupMs, qPrintable(QString("audit latency %1 ms").arg(audited)));
        QVERIFY2(chain->adapterElapsedMs() < kLookupMs, qPrintable(QString("chain elapsed %1 ms").arg(chain->adapterElapsedMs())));
        // FR-005: the lookup time is not written to the audit record.
        const QString json = QString::fromStdString(auditToJson(chain->audit()).dump());
        QVERIFY(!json.contains("credential", Qt::CaseInsensitive));
        QVERIFY(!json.contains(kFakeKey));
    }

    void compatibleLatencyExcludesTokenLookup() {
        MockHttpServer srv;
        srv.body = compatibleOk();
        int calls = 0;
        ProviderChainOptions o;
        LlmEndpointConfig c;
        c.baseUrl = QString("http://127.0.0.1:%1/v1").arg(srv.server.serverPort());
        c.model = "mock-model";
        c.timeoutMs = 5000;
        c.network.mode = NetworkMode::LocalOnly;
        c.consent = [] { return true; };
        c.apiToken = slowKey(&calls);
        o.local = c;
        ProviderFactory f;
        auto built = f.build(o);
        QVERIFY(built.ok());
        auto& chain = *built.value();
        const auto r = chain.send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QCOMPARE(calls, 1);
        QVERIFY(r.credentialReadMs >= kLookupMs - 20);
        const qint64 audited = auditLatency(chain);
        QVERIFY2(audited >= 0 && audited < kLookupMs, qPrintable(QString("audit latency %1 ms").arg(audited)));
        QVERIFY2(chain.adapterElapsedMs() < kLookupMs, qPrintable(QString("chain elapsed %1 ms").arg(chain.adapterElapsedMs())));
        QVERIFY(srv.lastRequest.contains(QByteArray("Bearer ") + kFakeKey));  // the token was really used
    }

    // FR-004: a rate-limit retry reads the key again; both lookups are left out (2 x 400 ms > any figure allowed).
    void retriesExcludeEveryLookup() {
        MockHttpServer srv;
        srv.script = {{429, "Too Many Requests", R"({"type":"error","error":{"type":"rate_limit_error","message":"slow down"}})",
                       "retry-after: 0\r\n"},
                      {200, "OK", claudeOk(), {}}};
        int calls = 0;
        auto chain = claudeChain(srv, slowKey(&calls));
        QVERIFY(chain);
        const auto r = chain->send(request());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QCOMPARE(calls, 2);
        QCOMPARE(srv.requests.size(), 2);
        QVERIFY(r.credentialReadMs >= 2 * kLookupMs - 40);
        const qint64 audited = auditLatency(*chain);
        QVERIFY2(audited >= 0 && audited < kLookupMs, qPrintable(QString("audit latency %1 ms").arg(audited)));
        QVERIFY(chain->adapterElapsedMs() < kLookupMs);
    }

    // US2: failures after the lookup are timed the same way; a refusal before the lookup reports none.
    void failuresAfterLookupAndRefusalsBefore() {
        {  // the server answers 400 after a slow lookup
            MockHttpServer srv;
            srv.status = 400;
            srv.reason = "Bad Request";
            srv.body = R"({"type":"error","error":{"type":"invalid_request_error","message":"bad"}})";
            int calls = 0;
            auto chain = claudeChain(srv, slowKey(&calls));
            QVERIFY(chain);
            const auto r = chain->send(request());
            QVERIFY(!r.ok);
            QCOMPARE(calls, 1);
            QVERIFY(r.credentialReadMs >= kLookupMs - 20);
            QVERIFY(auditLatency(*chain) >= 0 && auditLatency(*chain) < kLookupMs);
        }
        {  // the lookup finds no key: credential_missing, nothing sent, the lookup still left out
            MockHttpServer srv;
            int calls = 0;
            auto chain = claudeChain(srv, slowKey(&calls, false));
            QVERIFY(chain);
            const auto r = chain->send(request());
            QVERIFY(!r.ok);
            QCOMPARE(r.failure.code, std::string("claude.credential_missing"));
            QCOMPARE(srv.connections, 0);
            QVERIFY(auditLatency(*chain) >= 0 && auditLatency(*chain) < kLookupMs);
        }
        {  // no consent: refused before the key is read; nothing to leave out
            MockHttpServer srv;
            int calls = 0;
            auto chain = claudeChain(srv, slowKey(&calls), false);
            QVERIFY(chain);
            const auto r = chain->send(request());
            QVERIFY(!r.ok);
            QCOMPARE(calls, 0);
            QCOMPARE(r.credentialReadMs, std::int64_t(0));
            QCOMPARE(srv.connections, 0);
        }
    }
};

MG_QTEST_MAIN(test_provider_latency, TestProviderLatency)
#include "test_provider_latency.moc"
