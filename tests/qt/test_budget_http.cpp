// MG-176: bounded, visible 429 retries through the real Claude adapter and the single guarded transport. All
// traffic goes to a 127.0.0.1 mock server with a fake key; protocol evidence only, never a real model or spend.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <thread>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/qt/claude.h"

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
StructuredRequest req() {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}
const QByteArray kOk = R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn","usage":{"input_tokens":12,"output_tokens":3}})";
const QByteArray k429 = R"({"type":"error","error":{"type":"rate_limit_error","message":"slow down"},"request_id":"req_test"})";
const QByteArray kSpend =
    R"({"type":"error","error":{"type":"rate_limit_error","message":"usage limits reached","details":{"error_code":"enforced_spend_limit_reached"}},"request_id":"req_test"})";
MockHttpServer::Reply rateLimited(const QByteArray& extra = "retry-after: 0\r\n") { return {429, "Too Many Requests", k429, extra}; }
}  // namespace

class TestBudgetHttp : public QObject {
    Q_OBJECT
private slots:
    void alwaysRateLimitedIsBoundedAndVisible();
    void rateLimitedThenSuccess();
    void spendLimitIsNotRetried();
    void shouldRetryFalseIsNotRetried();
    void retryAfterAboveMaximumIsNotRetried();
    void retryIsBudgetChecked();
    void cancelDuringRetryWait();
};

void TestBudgetHttp::alwaysRateLimitedIsBoundedAndVisible() {
    MockHttpServer srv;
    srv.status = 429;
    srv.reason = "Too Many Requests";
    srv.body = k429;
    srv.extraHeaders = "retry-after: 0\r\n";
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetedProvider b(claude, {}, {});
    const auto r = b.send(req());
    QCOMPARE(r.failure.kind, FailureKind::RateLimited);
    QCOMPARE(srv.requests.size(), 3);  // 1 + default bound 2
    QCOMPARE(b.ledger().totals().attempts, 3);
    QCOMPARE(b.ledger().totals().requestsSent, 3);
    QVERIFY2(QString::fromStdString(r.failure.message).contains("rate-limit retries: 2 of max 2"), r.failure.message.c_str());
}

void TestBudgetHttp::rateLimitedThenSuccess() {
    MockHttpServer srv;
    srv.script = {rateLimited(), {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetedProvider b(claude, {}, {});
    const auto r = b.send(req());
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(srv.requests.size(), 2);
    QCOMPARE(b.ledger().totals().inputTokens, std::int64_t(12));
    QCOMPARE(b.ledger().totals().outputTokens, std::int64_t(3));
    QCOMPARE(b.ledger().totals().unknownCostAttempts, 1);  // no user price: labeled unknown
}

void TestBudgetHttp::spendLimitIsNotRetried() {
    MockHttpServer srv;
    srv.script = {{429, "Too Many Requests", kSpend, {}}, {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetedProvider b(claude, {}, {});
    QCOMPARE(b.send(req()).failure.kind, FailureKind::SpendLimit);
    QCOMPARE(srv.requests.size(), 1);
}

void TestBudgetHttp::shouldRetryFalseIsNotRetried() {
    MockHttpServer srv;
    srv.script = {rateLimited("retry-after: 0\r\nx-should-retry: false\r\n"), {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetedProvider b(claude, {}, {});
    QCOMPARE(b.send(req()).failure.kind, FailureKind::RateLimited);
    QCOMPARE(srv.requests.size(), 1);
}

void TestBudgetHttp::retryAfterAboveMaximumIsNotRetried() {
    MockHttpServer srv;
    srv.script = {rateLimited("retry-after: 120\r\n"), {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetLimits l;
    l.maxRetryWaitMs = 60000;
    BudgetedProvider b(claude, l, {});
    const auto r = b.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(srv.requests.size(), 1);
    QVERIFY2(QString::fromStdString(r.failure.message).contains("120 s"), r.failure.message.c_str());
}

void TestBudgetHttp::retryIsBudgetChecked() {
    MockHttpServer srv;
    srv.script = {rateLimited(), {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetLimits l;
    l.maxRequests = 1;
    BudgetedProvider b(claude, l, {});
    const auto r = b.send(req());
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.requests"));
    QCOMPARE(srv.requests.size(), 1);
}

void TestBudgetHttp::cancelDuringRetryWait() {
    MockHttpServer srv;
    srv.script = {rateLimited("retry-after: 5\r\n"), {200, "OK", kOk, {}}};
    ClaudeMessagesProvider claude(claudeFor(srv));
    BudgetedProvider b(claude, {}, {});
    // The steady clock sleeps on this thread, so cancel from another thread 300 ms in (the first exchange
    // completes well before that on loopback).
    QElapsedTimer t;
    t.start();
    std::atomic<qint64> cancelAt{-1};
    std::thread canceller([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        cancelAt = t.elapsed();
        b.cancel();
    });
    const auto r = b.send(req());
    const qint64 elapsed = t.elapsed();
    canceller.join();
    QCOMPARE(r.failure.kind, FailureKind::Cancelled);
    QCOMPARE(srv.requests.size(), 1);
    QVERIFY(cancelAt.load() >= 0);
    QVERIFY2(elapsed - cancelAt.load() < 100, qPrintable(QString::number(elapsed - cancelAt.load())));  // SC-006
    QVERIFY(elapsed < 5000);  // did not sit out the 5 s retry-after
}

MG_QTEST_GUILESS_MAIN(test_budget_http, TestBudgetHttp)
#include "test_budget_http.moc"
