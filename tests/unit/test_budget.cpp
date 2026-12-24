// MG-176 cost and rate budget (core, Qt-free library code; QtTest only as the harness). Providers are scripted
// mocks and the clock is fake: these tests prove budget accounting and enforcement only, never a real model run
// or real spend (MG-181). Prices below are arbitrary test numbers entered as a user would, not provider prices.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <chrono>
#include <cmath>
#include <functional>
#include <future>
#include <limits>
#include <thread>

#include "midigenesis/ai/budget.h"

using namespace mg;
using namespace mg::ai;

namespace {
struct FakeClock : BudgetClock {
    std::int64_t now = 0;
    std::vector<std::int64_t> sleeps;
    std::int64_t nowMs() override { return now; }
    std::function<void()> onSleep;
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        if (cancel.load()) return false;
        sleeps.push_back(ms);
        if (onSleep) onSleep();
        now += ms;
        return true;
    }
};

const char* kPromptText = "PRIVATE-PROMPT-TEXT-42";

StructuredRequest req(int maxTokens = 100) {
    StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", kPromptText}};
    r.maxTokens = maxTokens;
    return r;
}
StructuredResponse okWith(std::int64_t in, std::int64_t out, bool reported = true) {
    StructuredResponse s;
    s.ok = true;
    s.text = "ok";
    s.model = "test-model";
    s.stopReason = StopReason::EndTurn;
    s.usage.inputTokens = in;
    s.usage.outputTokens = out;
    s.usage.reported = reported;
    return s;
}
StructuredResponse failWith(FailureKind k, int status, int retryAfterMs = 0, bool retryable = true) {
    StructuredResponse s;
    s.failure = makeFailure(k, "http." + std::to_string(status), "HTTP " + std::to_string(status), status, retryAfterMs);
    s.failure.retryable = retryable;
    return s;
}
PriceTable testPrices() {
    PriceTable t;
    ModelPrice p;
    p.model = "test-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.currency = "USD";
    t.set(p);
    return t;
}
ProviderCapabilities localCaps() { return localCompatibleCapabilities(false); }
}  // namespace

class TestBudget : public QObject {
    Q_OBJECT
private slots:
    void pricesAreValidated();
    void costMatchesOracle();
    void unknownPriceIsLabeledNeverZero();
    void cacheTokensWithoutCachePricesAreUnknown();
    void limitsAreValidated();
    void requestLimitFailsClosed();
    void worstCaseOutputIsCheckedBeforeSending();
    void approvalCoversOneAttempt();
    void declinedApprovalSendsNothing();
    void costLimitWithUnknownPriceNeedsApproval();
    void earlierUnknownCostHasItsOwnCode();
    void costLimitUsesWorstCase();
    void unreportedUsageIsChargedAtWorstCase();
    void durationLimit();
    void paceDelaysThenRefuses();
    void rateLimitRetriesAreBoundedAndRecorded();
    void rateLimitThenSuccess();
    void nonRetryableAndSpendLimitAreNotRetried();
    void reportedUsageComesBeforeNotSent();
    void retryAfterAboveMaximumIsNotRetried();
    void retryNeedsBudget();
    void cancelDuringWait();
    void ledgerHoldsNoPromptText();
    void defaultModelPricesAdapterRequests();
    void inputEstimateCountsToolTurns();
    void limitsAreAskedBeforeEverySend();         // MG-4354
    void limitLoweredDuringAWaitHolds();          // MG-4354
    void aSettingAddsNoRepeat();                  // MG-4354
    void twoProvidersOnOneCountSendOnce();        // MG-4354
    void aRefusedRequestGivesItsReservationBack();  // MG-4354
};

void TestBudget::inputEstimateCountsToolTurns() {
    // Tool-loop requests resend the assistant's tool calls and the tool results as input: the pessimistic estimate (and
    // with it every worst-case cost check) must count them (real Claude tool loop, 2026-12-01: the actual input of a
    // resumed turn exceeded an estimate that ignored its tool result).
    StructuredRequest plain;
    plain.turns = {{"user", "read the song", {}, {}}};
    StructuredRequest loop = plain;
    loop.turns.push_back({"assistant", "", {{"tu_1", "song_read", mg::Json::parse(R"({"include_score":true})").take()}}, {}});
    loop.turns.push_back({"user", "", {}, {{"tu_1", std::string(4000, 'x'), false}}});
    const auto a = estimateInputTokensUpperBound(plain), b = estimateInputTokensUpperBound(loop);
    QVERIFY2(b - a >= 2000 + 2 * 16, (std::to_string(a) + " -> " + std::to_string(b)).c_str());
}

void TestBudget::defaultModelPricesAdapterRequests() {
    // Adapters such as Claude take the model from their own configuration: the request carries no model id.
    StructuredRequest r = req(100);
    r.model.clear();
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1000, 2000)});
    BudgetLimits l;
    l.maxCost = 1.0;
    BudgetedProvider noDefault(inner, l, testPrices());
    QCOMPARE(QString::fromStdString(noDefault.send(r).failure.code), QString("budget.cost_unknown"));  // cannot be priced (MG-4316)
    BudgetedProvider b(inner, l, testPrices());
    b.setDefaultModel("test-model");
    QVERIFY(b.send(r).ok);
    QVERIFY(b.ledger().attempts().back().cost.known);
    QVERIFY(std::fabs(b.ledger().totals().knownCost - 0.033) < 1e-9);
    // without a default, the model reported by the provider prices later attempts
    StructuredResponse reported = okWith(1000, 2000);
    ScriptedModelProvider inner2("scripted", localCaps(), {reported});
    BudgetedProvider learn(inner2, {}, testPrices());
    QVERIFY(learn.send(r).ok);
    QVERIFY(learn.ledger().attempts().back().cost.known);  // response model "test-model" is priced
    BudgetLimits capped;
    capped.maxCost = 1.0;
    BudgetedProvider learnCapped(inner2, capped, testPrices(), [](const OverCapRequest&) { return true; });
    QVERIFY(learnCapped.send(r).ok);  // first attempt unpriced -> approved explicitly
    QVERIFY(learnCapped.send(r).ok);  // later attempts use the learned model
    QVERIFY(!learnCapped.ledger().attempts().back().approvedOverCap);
}

void TestBudget::pricesAreValidated() {
    PriceTable t;
    ModelPrice p;
    p.model = "m";
    p.inputPerMTok = -1;
    QVERIFY(!t.set(p).ok());
    QCOMPARE(QString::fromStdString(t.set(p).error().code), QString("budget.price_invalid"));
    p.inputPerMTok = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(!t.set(p).ok());
    p.inputPerMTok = std::numeric_limits<double>::infinity();
    QVERIFY(!t.set(p).ok());
    p.inputPerMTok = 1.0;
    p.model.clear();
    QVERIFY(!t.set(p).ok());
    p.model = "m";
    QVERIFY(t.set(p).ok());
    QVERIFY(t.find("m").has_value());
    QVERIFY(!t.find("M").has_value());  // exact match only
}

void TestBudget::costMatchesOracle() {
    TokenUsage u;
    u.inputTokens = 1000;
    u.outputTokens = 2000;
    u.reported = true;
    const auto c = estimateCost(u, testPrices(), "test-model");
    QVERIFY(c.known);
    const double oracle = (1000 * 3.0 + 2000 * 15.0) / 1e6;  // 0.033
    QVERIFY(std::fabs(c.amount - oracle) < 1e-9);
    QVERIFY(QString::fromStdString(formatCost(c)).contains("USD"));
    QVERIFY(QString::fromStdString(formatCost(c)).contains("estimate"));
}

void TestBudget::unknownPriceIsLabeledNeverZero() {
    TokenUsage u;
    u.inputTokens = 10;
    u.outputTokens = 10;
    const auto c = estimateCost(u, PriceTable{}, "other-model");
    QVERIFY(!c.known);
    const QString s = QString::fromStdString(formatCost(c));
    QVERIFY2(s.startsWith("unknown ("), qPrintable(s));
    QVERIFY(s.contains("other-model"));
    QVERIFY(!s.contains("0.0"));
    // through the provider: the ledger labels the attempt and counts it as unknown cost
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(10, 10)});
    BudgetedProvider b(inner, {}, PriceTable{});
    QVERIFY(b.send(req()).ok);
    QCOMPARE(b.ledger().totals().unknownCostAttempts, 1);
    QCOMPARE(b.ledger().totals().knownCost, 0.0);
    QVERIFY(QString::fromStdString(b.ledger().summary()).contains("unknown"));
}

void TestBudget::cacheTokensWithoutCachePricesAreUnknown() {
    TokenUsage u;
    u.inputTokens = 10;
    u.cacheReadInputTokens = 5;
    QVERIFY(!estimateCost(u, testPrices(), "test-model").known);
}

void TestBudget::limitsAreValidated() {
    BudgetLimits l;
    QVERIFY(validateLimits(l).ok());
    l.maxRateLimitRetries = 6;
    QVERIFY(!validateLimits(l).ok());
    l = {};
    l.maxRequests = -1;
    QVERIFY(!validateLimits(l).ok());
    l = {};
    l.maxCost = -0.5;
    QVERIFY(!validateLimits(l).ok());
    l = {};
    l.maxRetryWaitMs = 3600001;
    QVERIFY(!validateLimits(l).ok());
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits bad;
    bad.maxOutputTokens = -3;
    BudgetedProvider b(inner, bad, {});
    const auto r = b.send(req());
    QCOMPARE(r.failure.kind, FailureKind::InvalidRequest);
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.invalid_limits"));
    QCOMPARE(inner.calls(), 0);
}

void TestBudget::requestLimitFailsClosed() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxRequests = 2;
    BudgetedProvider b(inner, l, testPrices());
    QVERIFY(b.send(req()).ok);
    QVERIFY(b.send(req()).ok);
    const auto r = b.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::LimitExceeded);
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.requests"));
    QCOMPARE(inner.calls(), 2);
    QCOMPARE(b.ledger().totals().requestsSent, 2);
    QCOMPARE(b.ledger().totals().attempts, 3);
    QVERIFY(!b.ledger().attempts().back().sent);
}

void TestBudget::worstCaseOutputIsCheckedBeforeSending() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxOutputTokens = 500;
    BudgetedProvider b(inner, l, testPrices());
    const auto r = b.send(req(1000));
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.output_tokens"));
    QCOMPARE(inner.calls(), 0);
    QVERIFY(b.send(req(400)).ok);
}

void TestBudget::approvalCoversOneAttempt() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxRequests = 1;
    std::vector<OverCapRequest> asked;
    BudgetedProvider b(inner, l, testPrices(), [&](const OverCapRequest& o) { asked.push_back(o); return asked.size() == 1; });
    QVERIFY(b.send(req()).ok);
    QVERIFY(asked.empty());
    QVERIFY(b.send(req()).ok);  // approved once
    QCOMPARE(asked.size(), size_t(1));
    QCOMPARE(asked[0].dimension, BudgetDimension::Requests);
    QCOMPARE(asked[0].limit, 1.0);
    QCOMPARE(asked[0].used, 1.0);
    QCOMPARE(asked[0].worstCase, 1.0);
    QVERIFY(b.ledger().attempts().back().approvedOverCap);
    QVERIFY(!b.send(req()).ok);  // asks again; declined this time
    QCOMPARE(asked.size(), size_t(2));
    QCOMPARE(inner.calls(), 2);
}

void TestBudget::declinedApprovalSendsNothing() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxInputTokens = 1;
    BudgetedProvider b(inner, l, testPrices(), [](const OverCapRequest&) { return false; });
    const auto r = b.send(req());
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.input_tokens"));
    QCOMPARE(inner.calls(), 0);
}

void TestBudget::costLimitWithUnknownPriceNeedsApproval() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxCost = 1.0;
    std::string reason;
    BudgetedProvider b(inner, l, PriceTable{}, [&](const OverCapRequest& o) { reason = o.reason; return false; });
    const auto r = b.send(req());
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.cost_unknown"));
    QVERIFY2(QString::fromStdString(reason).contains("cost unknown"), reason.c_str());
    QCOMPARE(inner.calls(), 0);
}

// MG-4316: the first request had no price; with a price for the next one the limit still cannot be checked, and the code says why.
void TestBudget::earlierUnknownCostHasItsOwnCode() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(10, 10), okWith(10, 10)});
    BudgetLimits l;
    l.maxCost = 100;
    bool approve = true;
    BudgetedProvider b(inner, l, testPrices(), [&](const OverCapRequest&) { return approve; });
    StructuredRequest unpriced = req(10);
    unpriced.model = "another-model";
    QVERIFY(b.send(unpriced).ok);  // approved once, its cost stays unknown
    approve = false;
    const auto r = b.send(req(10));
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.cost_unknown_earlier"));
    QCOMPARE(inner.calls(), 1);
    QVERIFY(costUnknownText("budget.cost").empty());
    QVERIFY(costUnknownText(r.failure.code).find("earlier request") != std::string::npos);
    QVERIFY(costUnknownText("budget.cost_unknown").find("earlier") == std::string::npos);
}

void TestBudget::costLimitUsesWorstCase() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(10, 10)});
    BudgetLimits l;
    l.maxCost = 0.010;  // 1000 output tokens at 15/MTok = 0.015 worst case > 0.010
    BudgetedProvider b(inner, l, testPrices());
    QCOMPARE(QString::fromStdString(b.send(req(1000)).failure.code), QString("budget.cost"));
    QVERIFY(b.send(req(100)).ok);  // 100 * 15e-6 = 0.0015 plus small input
    QVERIFY(b.ledger().totals().knownCost > 0);
}

void TestBudget::unreportedUsageIsChargedAtWorstCase() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(0, 0, false)});
    BudgetedProvider b(inner, {}, testPrices());
    const auto request = req(200);
    QVERIFY(b.send(request).ok);
    const auto& a = b.ledger().attempts().back();
    QVERIFY(!a.usageReported);
    QCOMPARE(a.chargedOutput, std::int64_t(200));
    QCOMPARE(a.chargedInput, estimateInputTokensUpperBound(request));
    QVERIFY(QString::fromStdString(a.cost.reason).contains("usage not reported"));
}

void TestBudget::durationLimit() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.maxDurationMs = 1000;
    BudgetedProvider b(inner, l, testPrices(), {}, &clock);
    QVERIFY(b.send(req()).ok);
    clock.now = 1500;
    QCOMPARE(QString::fromStdString(b.send(req()).failure.code), QString("budget.duration"));
    QCOMPARE(inner.calls(), 1);
}

void TestBudget::paceDelaysThenRefuses() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetLimits l;
    l.requestsPerMinute = 2;
    BudgetedProvider b(inner, l, testPrices(), {}, &clock);
    QVERIFY(b.send(req()).ok);
    QVERIFY(b.send(req()).ok);
    QVERIFY(b.send(req()).ok);  // delayed, not refused
    QCOMPARE(clock.now, std::int64_t(60000));
    QCOMPARE(b.ledger().attempts().back().waitBeforeMs, std::int64_t(60000));
    // with a session time limit shorter than the wait: refused
    FakeClock clock2;
    ScriptedModelProvider inner2("scripted", localCaps(), {okWith(1, 1)});
    l.maxDurationMs = 30000;
    BudgetedProvider b2(inner2, l, testPrices(), {}, &clock2);
    QVERIFY(b2.send(req()).ok);
    QVERIFY(b2.send(req()).ok);
    QCOMPARE(QString::fromStdString(b2.send(req()).failure.code), QString("budget.pace"));
    QCOMPARE(inner2.calls(), 2);
}

void TestBudget::rateLimitRetriesAreBoundedAndRecorded() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 0)});
    BudgetedProvider b(inner, {}, testPrices(), {}, &clock);  // default bound 2
    const auto r = b.send(req());
    QCOMPARE(r.failure.kind, FailureKind::RateLimited);
    QCOMPARE(inner.calls(), 3);
    QCOMPARE(b.ledger().totals().attempts, 3);
    QCOMPARE(b.ledger().totals().requestsSent, 3);
    QCOMPARE(b.ledger().attempts()[2].retryIndex, 2);
    QVERIFY2(QString::fromStdString(r.failure.message).contains("rate-limit retries: 2 of max 2"), r.failure.message.c_str());
}

void TestBudget::rateLimitThenSuccess() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 2000), okWith(5, 5)});
    BudgetedProvider b(inner, {}, testPrices(), {}, &clock);
    QVERIFY(b.send(req()).ok);
    QCOMPARE(inner.calls(), 2);
    QCOMPARE(clock.sleeps, std::vector<std::int64_t>{2000});  // waited exactly retry-after
    QCOMPARE(b.ledger().attempts()[1].waitBeforeMs, std::int64_t(2000));
}

// MG-1134 FR-026: usage proves an answer, also when the failure looks like one from before the send.
void TestBudget::reportedUsageComesBeforeNotSent() {
    for (const bool reported : {true, false}) {
        auto reply = okWith(5, 7, reported);
        reply.ok = false;
        reply.failure = makeFailure(FailureKind::LimitExceeded, "test.after_answer", "planted");
        QVERIFY(failedBeforeSending(reply.failure));
        ScriptedModelProvider inner("scripted", localCaps(), {reply});
        BudgetedProvider b(inner, {}, testPrices());
        QVERIFY(!b.send(req()).ok);
        const auto& a = b.ledger().attempts().front();
        QCOMPARE(a.sent, reported);
        QCOMPARE(a.chargedOutput, std::int64_t(reported ? 7 : 0));
        QVERIFY(a.cost.known && (a.cost.amount > 0) == reported);
    }
}

void TestBudget::nonRetryableAndSpendLimitAreNotRetried() {
    FakeClock clock;
    ScriptedModelProvider a("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 0, false)});
    BudgetedProvider ba(a, {}, testPrices(), {}, &clock);
    QVERIFY(!ba.send(req()).ok);
    QCOMPARE(a.calls(), 1);
    ScriptedModelProvider s("scripted", localCaps(), {failWith(FailureKind::SpendLimit, 429, -1, false)});
    BudgetedProvider bs(s, {}, testPrices(), {}, &clock);
    QCOMPARE(bs.send(req()).failure.kind, FailureKind::SpendLimit);
    QCOMPARE(s.calls(), 1);
    ScriptedModelProvider o("scripted", localCaps(), {failWith(FailureKind::Overloaded, 529, 0)});
    BudgetedProvider bo(o, {}, testPrices(), {}, &clock);
    QVERIFY(!bo.send(req()).ok);
    QCOMPARE(o.calls(), 1);  // MG-176 retries rate limits only; broader policy is MG-177
}

void TestBudget::retryAfterAboveMaximumIsNotRetried() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 120000)});
    BudgetedProvider b(inner, {}, testPrices(), {}, &clock);
    const auto r = b.send(req());
    QCOMPARE(inner.calls(), 1);
    QVERIFY(clock.sleeps.empty());
    QVERIFY2(QString::fromStdString(r.failure.message).contains("120 s"), r.failure.message.c_str());
}

void TestBudget::retryNeedsBudget() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 0)});
    BudgetLimits l;
    l.maxRequests = 1;
    BudgetedProvider b(inner, l, testPrices(), {}, &clock);
    const auto r = b.send(req());
    QCOMPARE(inner.calls(), 1);
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.requests"));
    QCOMPARE(b.ledger().totals().attempts, 2);  // the refused retry is visible
}

void TestBudget::cancelDuringWait() {
    struct CancellingClock : FakeClock {
        BudgetedProvider* p = nullptr;
        bool sleepMs(std::int64_t, const std::atomic<bool>& cancel) override {
            p->cancel();
            return !cancel.load();
        }
    } clock;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 5000)});
    BudgetedProvider b(inner, {}, testPrices(), {}, &clock);
    clock.p = &b;
    const auto r = b.send(req());
    QCOMPARE(r.failure.kind, FailureKind::Cancelled);
    QCOMPARE(inner.calls(), 1);
    // The steady clock returns promptly when cancelled: measured from the moment the flag is set, not from thread
    // start, because a loaded host (CI runs ctest -j 4) can delay the cancelling thread well past its 30 ms sleep.
    // The clock polls every 10 ms; the bound leaves room for scheduling delays yet is far below the 5 s requested.
    std::atomic<bool> flag{false};
    std::atomic<std::int64_t> setAtNs{0};
    QElapsedTimer t;
    t.start();
    std::thread th([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        setAtNs = t.nsecsElapsed();
        flag = true;
    });
    QVERIFY(!steadyBudgetClock().sleepMs(5000, flag));
    const std::int64_t returnedNs = t.nsecsElapsed();
    th.join();
    const std::int64_t afterCancelMs = (returnedNs - setAtNs.load()) / 1000000;
    QVERIFY2(afterCancelMs < 500, qPrintable(QString("returned %1 ms after cancel").arg(afterCancelMs)));
    QVERIFY2(returnedNs / 1000000 < 5000, qPrintable(QString("returned after %1 ms").arg(returnedNs / 1000000)));
}

void TestBudget::ledgerHoldsNoPromptText() {
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(1, 1)});
    BudgetedProvider b(inner, {}, testPrices());
    QVERIFY(b.send(req()).ok);
    QVERIFY(!QString::fromStdString(b.ledger().summary()).contains(kPromptText));
    QVERIFY(b.isMock());  // a scripted inner provider stays a mock
}

// MG-4354 FR-001: without a new provider the limits of now hold, for the session and for one request.
void TestBudget::limitsAreAskedBeforeEverySend() {
    LiveLimits now;
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(10, 5)});
    BudgetedProvider b(inner, {}, testPrices());
    b.setLiveLimits([&now] { return now; });
    QVERIFY(b.send(req()).ok);
    now.session.maxRequests = 1;
    const auto refused = b.send(req());
    QCOMPARE(QString::fromStdString(refused.failure.code), QString("budget.requests"));
    QVERIFY2(refused.failure.message.find("limit 1 (used 1") != std::string::npos, refused.failure.message.c_str());
    now.session.maxRequests = 0;
    now.outputTokensPerRequest = 1000;
    QVERIFY(b.send(req(1000)).ok);
    const auto larger = b.send(req(2000));  // refused, never shortened
    QCOMPARE(QString::fromStdString(larger.failure.code), QString(kOutputLimitLoweredCode));
    QCOMPARE(QString::fromStdString(larger.failure.message),
             QString("The output limit is now 1,000 tokens; this song was planned with 2,000. Nothing more was sent. What is finished is kept."));
    QCOMPARE(inner.calls(), 2);
}

// MG-4354, edge case: the limit is lowered while a request waits, for its repeat or for the pace: it is not sent.
void TestBudget::limitLoweredDuringAWaitHolds() {
    {
        FakeClock clock;
        LiveLimits now;
        clock.onSleep = [&now] { now.session.maxRequests = 1; };
        ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 2000), okWith(5, 5)});
        BudgetedProvider b(inner, {}, testPrices(), {}, &clock);
        b.setLiveLimits([&now] { return now; });
        const auto r = b.send(req());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.requests"));
        QCOMPARE(clock.sleeps.size(), std::size_t(1));
        QCOMPARE(inner.calls(), 1);
    }
    FakeClock clock;
    LiveLimits now;
    now.session.requestsPerMinute = 1;
    clock.onSleep = [&now] { now.session.maxRequests = 1; };
    ScriptedModelProvider inner("scripted", localCaps(), {okWith(5, 5)});
    BudgetedProvider b(inner, now.session, testPrices(), {}, &clock);
    b.setLiveLimits([&now] { return now; });
    b.shareCount(std::make_shared<SpendCount>());
    QVERIFY(b.send(req()).ok);
    const auto r = b.send(req());
    QCOMPARE(QString::fromStdString(r.failure.code), QString("budget.requests"));
    QCOMPARE(clock.sleeps.size(), std::size_t(1));
    QCOMPARE(inner.calls(), 1);
}

// MG-4354: the number of automatic repeats stays what the work began with (0 in the studio).
void TestBudget::aSettingAddsNoRepeat() {
    FakeClock clock;
    BudgetLimits start;
    start.maxRateLimitRetries = 0;
    ScriptedModelProvider inner("scripted", localCaps(), {failWith(FailureKind::RateLimited, 429, 0)});
    BudgetedProvider b(inner, start, testPrices(), {}, &clock);
    b.setLiveLimits([] { return LiveLimits{}; });  // its own number of repeats is 2
    QCOMPARE(b.send(req()).failure.kind, FailureKind::RateLimited);
    QCOMPARE(inner.calls(), 1);
}

// MG-4354 FR-006: two providers with one count and a limit of 1. The second asks while the first one's request is on its way.
void TestBudget::twoProvidersOnOneCountSendOnce() {
    struct Slow : ScriptedModelProvider {
        using ScriptedModelProvider::ScriptedModelProvider;
        std::promise<void> begun;
        std::shared_future<void> go;
        StructuredResponse send(const StructuredRequest& r) override {
            begun.set_value();
            go.wait_for(std::chrono::seconds(60));
            return ScriptedModelProvider::send(r);
        }
    };
    BudgetLimits one;
    one.maxRequests = 1;
    std::promise<void> release;
    Slow slow("slow", localCaps(), {okWith(10, 5)});
    slow.go = release.get_future().share();
    ScriptedModelProvider second("second", localCaps(), {okWith(10, 5)});
    auto count = std::make_shared<SpendCount>();
    BudgetedProvider a(slow, one, testPrices()), b(second, one, testPrices());
    a.shareCount(count);
    b.shareCount(count);
    auto begun = slow.begun.get_future();
    auto first = std::async(std::launch::async, [&a] { return a.send(req()); });
    const bool sending = begun.wait_for(std::chrono::seconds(60)) == std::future_status::ready;
    const auto refused = b.send(req());
    release.set_value();
    const auto answer = first.get();
    QVERIFY(sending);
    QVERIFY(answer.ok);
    QCOMPARE(QString::fromStdString(refused.failure.code), QString("budget.requests"));
    QCOMPARE(second.calls(), 0);
    QCOMPARE(count->totals().requestsSent, 1);
    QCOMPARE(count->totals().inputTokens, std::int64_t(10));  // what was used, no longer the worst case
    QCOMPARE(count->totals().outputTokens, std::int64_t(5));
}

// MG-4354: a request that did not leave takes nothing from the rest.
void TestBudget::aRefusedRequestGivesItsReservationBack() {
    BudgetLimits two;
    two.maxRequests = 2;
    StructuredResponse notSent;
    notSent.failure = makeFailure(FailureKind::Cancelled, "test.cancelled", "cancelled before request; nothing was sent");
    ScriptedModelProvider inner("scripted", localCaps(), {notSent, okWith(10, 5)});
    auto count = std::make_shared<SpendCount>();
    BudgetedProvider b(inner, two, testPrices());
    b.shareCount(count);
    QVERIFY(!b.send(req()).ok);
    QCOMPARE(count->totals().requestsSent, 0);
    QCOMPARE(count->totals().inputTokens, std::int64_t(0));
    QCOMPARE(count->totals().knownCost, 0.0);
    QVERIFY(b.send(req()).ok);
    QVERIFY(b.send(req()).ok);
    QCOMPARE(QString::fromStdString(b.send(req()).failure.code), QString("budget.requests"));
}

MG_QTEST_GUILESS_MAIN(test_budget, TestBudget)
#include "test_budget.moc"
