// MG-1369 (CAP-0083 AC-1, FR-001): the real adapters fill the rate-limit reading from the answer's headers. The Claude
// Messages adapter and the OpenAI-compatible adapter each answer from a 127.0.0.1 mock server (fake key, LocalOnly network,
// nothing leaves the computer, no real model, 0 USD); the reading is on the response, after a success and after a 429, and a
// header-paced budget over the real Claude adapter refuses the next send before it leaves when the wait is too long.
#include "mg_test_main.h"
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/studioprefs.h"

#include <QDateTime>
#include <QSettings>
#include <QTemporaryDir>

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
LlmEndpointConfig compatibleFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "test-model-b";
    c.timeoutMs = 5000;
    c.maxTokens = 256;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
StructuredRequest req() {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    r.content = SongContent::noSong();
    r.maxTokens = 64;
    return r;
}
const QByteArray kClaudeOk =
    R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":12,"output_tokens":3}})";
const QByteArray kClaude429 = R"({"type":"error","error":{"type":"rate_limit_error","message":"slow down"},"request_id":"req_test"})";
const QByteArray kCompatibleOk =
    R"({"id":"c1","model":"test-model-b","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}],"usage":{"prompt_tokens":5,"completion_tokens":1}})";
// Reset times 30 s and 2 s after now, as a real answer gives them (RFC 3339, whole seconds); the reading counts from the
// answer's own date line, which the mock server writes from the same clock.
QByteArray claudeHeaders() {
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const auto at = [&](int s) { return now.addSecs(s).toString(Qt::ISODate).toLatin1(); };
    return "anthropic-ratelimit-requests-remaining: 0\r\n"
           "anthropic-ratelimit-requests-reset: " + at(30) + "\r\n"
           "anthropic-ratelimit-tokens-remaining: 4000\r\n"
           "anthropic-ratelimit-tokens-reset: " + at(2) + "\r\n";
}
bool about(std::optional<std::int64_t> v, std::int64_t want) { return v && *v > want - 3000 && *v <= want + 1000; }
}  // namespace

class TestMg1369AdapterHeaders : public QObject {
    Q_OBJECT
private slots:
    void claudeAnswerFillsTheReading() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        srv.extraHeaders = claudeHeaders();
        ClaudeMessagesProvider claude(claudeFor(srv));
        const auto r = claude.send(req());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QVERIFY(r.rateLimit.has_value());
        QCOMPARE(r.rateLimit->place, rateLimitPlace(claudeFor(srv).baseUrl, QStringLiteral("test-key-not-real-0000"), QStringLiteral("claude-test-model")));
        QVERIFY(QString::fromStdString(r.rateLimit->place).indexOf("test-key") < 0);
        QCOMPARE(r.rateLimit->requestsRemaining.value_or(-1), std::int64_t(0));
        QVERIFY2(about(r.rateLimit->requestsResetInMs, 30000), qPrintable(QString::number(r.rateLimit->requestsResetInMs.value_or(-1))));
        QCOMPARE(r.rateLimit->tokensRemaining.value_or(-1), std::int64_t(4000));
        QVERIFY(about(r.rateLimit->tokensResetInMs, 2000));
    }
    void claude429FillsTheReading() {
        MockHttpServer srv;
        srv.status = 429;
        srv.reason = "Too Many Requests";
        srv.body = kClaude429;
        srv.extraHeaders = "retry-after: 20\r\n" + claudeHeaders();
        ClaudeMessagesProvider claude(claudeFor(srv));
        const auto r = claude.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.httpStatus, 429);
        QVERIFY(r.rateLimit.has_value());
        QVERIFY(about(r.rateLimit->requestsResetInMs, 30000));
    }
    void compatibleAnswerFillsTheReading() {
        MockHttpServer srv;
        srv.body = kCompatibleOk;
        srv.extraHeaders = "x-ratelimit-remaining-requests: 3\r\nx-ratelimit-reset-requests: 6m0s\r\n"
                           "x-ratelimit-remaining-tokens: 900\r\nx-ratelimit-reset-tokens: 250ms\r\n";
        OpenAiCompatibleProvider p(compatibleFor(srv));
        const auto r = p.send(req());
        QVERIFY2(r.ok, r.failure.message.c_str());
        QVERIFY(r.rateLimit.has_value());
        QCOMPARE(r.rateLimit->requestsRemaining.value_or(-1), std::int64_t(3));
        QCOMPARE(r.rateLimit->requestsResetInMs.value_or(-1), std::int64_t(360000));
        QCOMPARE(r.rateLimit->tokensRemaining.value_or(-1), std::int64_t(900));
        QCOMPARE(r.rateLimit->tokensResetInMs.value_or(-1), std::int64_t(250));
    }
    void noHeadersNoReading() {
        MockHttpServer srv;
        srv.body = kCompatibleOk;
        OpenAiCompatibleProvider p(compatibleFor(srv));
        const auto r = p.send(req());
        QVERIFY(r.ok && !r.rateLimit);
    }
    void pacedBudgetOverTheRealAdapter() {
        // 0 requests left for 30 s and the longest wait 10 s: the second call ends before it leaves, the server sees one request
        MockHttpServer srv;
        srv.body = kClaudeOk;
        srv.extraHeaders = claudeHeaders();
        ClaudeMessagesProvider claude(claudeFor(srv));
        BudgetLimits l;
        l.paceFromHeaders = true;
        l.maxRetryWaitMs = 10000;
        BudgetedProvider b(claude, l, {});
        QVERIFY(b.send(req()).ok);
        const auto r = b.send(req());
        QVERIFY(!r.ok);
        QCOMPARE(QString::fromStdString(r.failure.code), QStringLiteral("budget.pace_header"));
        QCOMPARE(srv.requests.size(), 1);
        // without the option the same answers change nothing: both calls are sent
        MockHttpServer srv2;
        srv2.body = kClaudeOk;
        srv2.extraHeaders = claudeHeaders();
        ClaudeMessagesProvider claude2(claudeFor(srv2));
        BudgetedProvider off(claude2, {}, {});
        QVERIFY(off.send(req()).ok && off.send(req()).ok);
        QCOMPARE(srv2.requests.size(), 2);
    }
    void connectionsShareTheReadingOfOneKey() {
        // Two connections of the factory, one after the other: the second one with the same key knows that no request is left for
        // 30 s and sends nothing; one with another key sends. Without the person's consent the key is not even read.
        MockHttpServer srv;
        srv.body = kClaudeOk;
        srv.extraHeaders = claudeHeaders();
        int reads = 0;
        bool agreed = true;
        const auto sendWith = [&](const QString& key) {
            ProviderChainOptions o;
            o.claude = claudeFor(srv);
            o.claude->credential = [&reads, key] {
                ++reads;
                return std::optional<QString>(key);
            };
            o.claude->consent = [&agreed] { return agreed; };
            o.budget = BudgetLimits{};
            o.budget->paceFromHeaders = true;
            o.budget->maxRetryWaitMs = 1000;
            ProviderFactory f;
            auto chain = f.build(std::move(o));
            return chain.ok() ? QString::fromStdString(chain.value()->send(req()).failure.code) : QString::fromStdString(chain.error().code);
        };
        QCOMPARE(sendWith("test-key-not-real-aaaa"), QString());
        QCOMPARE(sendWith("test-key-not-real-aaaa"), QStringLiteral("budget.pace_header"));
        QCOMPARE(srv.requests.size(), 1);
        QCOMPARE(sendWith("test-key-not-real-bbbb"), QString());
        QCOMPARE(srv.requests.size(), 2);
        agreed = false;
        reads = 0;
        QCOMPARE(sendWith("test-key-not-real-aaaa"), QStringLiteral("consent.required"));
        QCOMPARE(reads, 0);
        QCOMPARE(srv.requests.size(), 2);
    }
    void switchIsStoredWithTheStudioSettings() {
        // FR-006: the studio's provider settings carry the switch to the budget; off by default, a file without the line reads
        // as off, and a file saved with it off has no line (files written before stay as they were)
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        StudioProviderPrefs p;
        QVERIFY(!p.paceFromHeaders && !budgetLimitsFor(p).paceFromHeaders);
        saveStudioProviderPrefs(s, p);
        QVERIFY(!s.allKeys().contains("studio/paceFromHeaders"));
        p.paceFromHeaders = true;
        saveStudioProviderPrefs(s, p);
        s.sync();
        QSettings again(d.filePath("s.ini"), QSettings::IniFormat);
        const StudioProviderPrefs q = loadStudioProviderPrefs(again);
        QVERIFY(q.paceFromHeaders);
        QVERIFY(budgetLimitsFor(q).paceFromHeaders && studioChainLimits(q, std::nullopt).paceFromHeaders);
        p.paceFromHeaders = false;
        saveStudioProviderPrefs(again, p);
        QVERIFY(!again.allKeys().contains("studio/paceFromHeaders"));
        QVERIFY(!loadStudioProviderPrefs(again).paceFromHeaders);
    }
};

MG_QTEST_GUILESS_MAIN(test_mg1369_adapter_headers, TestMg1369AdapterHeaders)
#include "test_mg1369_adapter_headers.moc"
