// MG-177 provider resilience (core, Qt-free library code; QtTest only as the harness): failure advice, context
// exhaustion, HTTP error classification, deterministic backoff, bounded retries inside the MG-176 budget loop and
// the no-silent-remote-fallback rule. Scripted providers only: protocol evidence, never a real model run (MG-181).
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/resilience.h"

using namespace mg;
using namespace mg::ai;

namespace {
// Independent oracle for the documented backoff formula (research R2).
std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    std::uint64_t z = x;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
std::int64_t oracleDelay(int base, int cap, double jitter, std::uint64_t seed, int n) {
    const double raw = std::min<double>(cap, base * std::pow(2.0, n));
    const double u = static_cast<double>(splitmix64(seed + static_cast<std::uint64_t>(n)) >> 11) * 0x1.0p-53;
    return static_cast<std::int64_t>(std::floor(raw * (1.0 - jitter * u)));
}

struct FakeClock : BudgetClock {
    std::int64_t now = 0;
    std::vector<std::int64_t> sleeps;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        sleeps.push_back(ms);
        now += ms;
        return !cancel.load();
    }
};

StructuredRequest req() {
    StructuredRequest r;
    r.model = "m";
    r.turns = {{"user", "SECRET-PROMPT-77"}};
    r.maxTokens = 32;
    return r;
}
StructuredResponse ok() {
    StructuredResponse s;
    s.ok = true;
    s.text = "fine";
    s.stopReason = StopReason::EndTurn;
    return s;
}
StructuredResponse fail(FailureKind k, int status, int retryAfterMs = -1) {
    StructuredResponse s;
    s.failure = makeFailure(k, "http." + std::to_string(status), "HTTP " + std::to_string(status), status, retryAfterMs);
    return s;
}
ProviderCapabilities localCaps() { return localCompatibleCapabilities(false); }
ProviderCapabilities remoteCaps() { return localCompatibleCapabilities(true); }
}  // namespace

class TestResilience : public QObject {
    Q_OBJECT
private slots:
    void contextExhaustedIsATypedKind();
    void adviceForEveryKind();
    void contextExhaustionHeuristic();
    void normalizeResponseTypesContextWindowStop();
    void httpErrorClassification();
    void backoffMatchesOracle();
    void policyValidation();
    void decideRetryMatrix();
    void uncertainOutcomesAreNeverResent();
    void retriesAreBounded();
    void nonRetryableKindsAreNotRetried();
    void defaultPolicyKeepsMg176Behaviour();
    void remoteFallbackIsRefused();
    void localFallbackIsVisible();
    void cancelledPrimaryHasNoFallback();
    void cumulativeWaitIsBounded();
    void truncatedBeforeAnyAnswerIsTyped();
};

void TestResilience::truncatedBeforeAnyAnswerIsTyped() {
    StructuredResponse r = ok();
    r.text.clear();
    r.stopReason = StopReason::MaxTokens;
    r.usage.outputTokens = 64;
    r.usage.reported = true;
    const auto n = normalizeResponse(r);
    QVERIFY(!n.ok);
    QCOMPARE(n.failure.kind, FailureKind::LimitExceeded);
    QCOMPARE(n.failure.code, std::string("response.truncated"));
    QVERIFY(n.usage.reported);
    // with an answer or a tool call it stays a (truncated) success
    StructuredResponse withText = r;
    withText.text = "partial";
    QVERIFY(normalizeResponse(withText).ok);
    StructuredResponse withTool = r;
    withTool.toolCalls.push_back({"id1", "set_tempo", Json::parse("{}").value()});
    QVERIFY(normalizeResponse(withTool).ok);
}

void TestResilience::cumulativeWaitIsBounded() {
    auto p = resilientRetryPolicy();
    p.maxRetryWaitMs = 3000;
    const auto f = makeFailure(FailureKind::RateLimited, "c", "m", 429, 2000);
    QVERIFY(decideRetry(p, f, 0, 0).retry);
    const auto second = decideRetry(p, f, 1, 2000);  // 2000 + 2000 > 3000
    QVERIFY(!second.retry);
    QVERIFY2(QString::fromStdString(second.note).contains("total"), second.note.c_str());
    // through the budget loop: two 2 s retry-after answers, only the first retry is taken
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {fail(FailureKind::RateLimited, 429, 2000)});
    BudgetedProvider b(inner, {}, {}, {}, &clock);
    b.setRetryPolicy(p);
    QVERIFY(!b.send(req()).ok);
    QCOMPARE(inner.calls(), 2);
    QCOMPARE(clock.sleeps, std::vector<std::int64_t>{2000});
}

void TestResilience::contextExhaustedIsATypedKind() {
    QCOMPARE(failureKindName(FailureKind::ContextExhausted), std::string("context_exhausted"));
    QVERIFY(!isRetryable(FailureKind::ContextExhausted));
}

void TestResilience::adviceForEveryKind() {
    for (int k = static_cast<int>(FailureKind::Offline); k <= static_cast<int>(FailureKind::ContextExhausted); ++k) {
        const auto kind = static_cast<FailureKind>(k);
        auto f = makeFailure(kind, "code.x", "message");
        const auto a = adviseFailure(f);
        QVERIFY2(!a.title.empty() && !a.remediation.empty(), failureKindName(kind).c_str());
        QCOMPARE(a.retryable, f.retryable);
        QVERIFY(a.remediation.find("SECRET") == std::string::npos);
    }
    QVERIFY(QString::fromStdString(adviseFailure(makeFailure(FailureKind::Authentication, "c", "m")).remediation).contains("key"));
    QVERIFY(adviseFailure(makeFailure(FailureKind::Authentication, "c", "m")).userAction);
    QVERIFY(QString::fromStdString(adviseFailure(makeFailure(FailureKind::ContextExhausted, "c", "m")).remediation).contains("shorten"));
    QVERIFY(!adviseFailure(makeFailure(FailureKind::Overloaded, "c", "m")).userAction);
    // MG-1303: only a billing refusal and an overload add what to do; a stop of the key ring keeps its own words.
    for (int k = static_cast<int>(FailureKind::Offline); k <= static_cast<int>(FailureKind::ContextExhausted); ++k) {
        const auto kind = static_cast<FailureKind>(k);
        const bool added = messageWithRemedy(makeFailure(kind, "c", "m.")) != "m.";
        QCOMPARE(added, kind == FailureKind::SpendLimit || kind == FailureKind::Overloaded);
    }
    QCOMPARE(messageWithRemedy(makeFailure(FailureKind::SpendLimit, "keyring.cap", "m")), std::string("m"));
    // MG-4283: the studio and the commands send with no retry (maxRateLimitRetries 0), so the advice claims none.
    const auto limited = QString::fromStdString(adviseFailure(makeFailure(FailureKind::RateLimited, "c", "m")).remediation);
    QVERIFY2(!limited.contains("waits") && !limited.contains("retries") && limited.contains("Try again later"), qPrintable(limited));
}

void TestResilience::contextExhaustionHeuristic() {
    QVERIFY(looksLikeContextExhaustion("prompt is too long: 250000 tokens > 200000 maximum"));
    QVERIFY(looksLikeContextExhaustion("This model's maximum context length is 4096 tokens"));
    QVERIFY(looksLikeContextExhaustion("the request exceeds the Context Window"));
    QVERIFY(!looksLikeContextExhaustion("messages: field required"));
    QVERIFY(!looksLikeContextExhaustion(""));
}

void TestResilience::normalizeResponseTypesContextWindowStop() {
    StructuredResponse r = ok();
    r.stopReason = StopReason::ContextWindowExceeded;
    r.usage.inputTokens = 100;
    r.usage.reported = true;
    const auto n = normalizeResponse(r);
    QVERIFY(!n.ok);
    QCOMPARE(n.failure.kind, FailureKind::ContextExhausted);
    QCOMPARE(n.failure.code, std::string("context.exhausted"));
    QVERIFY(n.text.empty());
    QVERIFY(n.usage.reported);  // billed usage stays visible to the budget ledger
    QVERIFY(normalizeResponse(ok()).ok);
    // MG-5293 FR-007a: the tool calls that came are handed over with the text
    r.toolCalls = {{"t1", "set_tempo", Json::parse(R"({"bpm":90})").value()}};
    const auto words = normalizeResponse(r);
    QVERIFY(!words.ok && words.toolCalls.empty());
    QCOMPARE(words.refusedText, r.text + "\n\nset_tempo\n{\"bpm\":90}");
}

void TestResilience::httpErrorClassification() {
    struct Row { int status; const char* type; const char* code; const char* msg; FailureKind kind; bool retry; };
    const Row rows[] = {
        {400, "", "", "bad field", FailureKind::InvalidRequest, false},
        {401, "", "", "", FailureKind::Authentication, false},
        {403, "", "", "", FailureKind::Permission, false},
        {404, "", "", "", FailureKind::NotFound, false},
        {413, "", "", "", FailureKind::InvalidRequest, false},
        {418, "", "", "", FailureKind::InvalidRequest, false},
        {429, "", "", "", FailureKind::RateLimited, true},
        {500, "", "", "", FailureKind::ServerError, true},
        {502, "", "", "", FailureKind::ServerError, true},
        {503, "", "", "", FailureKind::ServerError, true},
        {504, "", "", "", FailureKind::Timeout, true},
        {529, "", "", "", FailureKind::Overloaded, true},
        {400, "invalid_request_error", "context_length_exceeded", "too big", FailureKind::ContextExhausted, false},
        {400, "", "", "This model's maximum context length is 4096 tokens", FailureKind::ContextExhausted, false},
        {400, "invalid_request_error", "", "You have reached your specified API usage limits. You will regain access soon.", FailureKind::SpendLimit, false},
        {500, "overloaded_error", "", "", FailureKind::Overloaded, true},
    };
    for (const auto& row : rows) {
        const auto f = classifyHttpError(row.status, row.type, row.code, row.msg, -1, std::nullopt);
        const QByteArray label = QByteArray::number(row.status) + " " + row.code + " " + row.msg;
        QVERIFY2(f.kind == row.kind, (label + " -> " + QByteArray::fromStdString(failureKindName(f.kind))).constData());
        QVERIFY2(f.retryable == row.retry, label.constData());
        QCOMPARE(f.httpStatus, row.status);
    }
    // MG-5240: a 400 is known to be free only when it names the context; the kind says more often "too long".
    const auto knownFree = [](int status, const char* code, const char* message) { return classifyHttpError(status, "", code, message, -1, std::nullopt).knownFree; };
    QVERIFY(knownFree(400, "context_length_exceeded", "no"));
    for (const char* words : {"This model's maximum context length is 4096 tokens", "larger than the Context Window", "exceeds context_length"}) QVERIFY2(knownFree(400, "", words), words);
    for (const char* words : {"the request took too long", "the generated answer is too long", "too many tokens", "the answer doesn't fit the schema", ""})
        QVERIFY2(!knownFree(400, "", words), words);
    for (const int status : {401, 413, 422, 429, 500}) QVERIFY(!knownFree(status, "context_length_exceeded", "maximum context length"));
    auto noRetry = classifyHttpError(500, "", "", "", -1, false);
    QVERIFY(!noRetry.retryable);
    auto ra = classifyHttpError(429, "", "", "", 3000, std::nullopt);
    QCOMPARE(ra.retryAfterMs, 3000);
    auto spend = classifyHttpError(400, "", "", "You have reached your specified workspace API usage limits", 3000, true);
    QVERIFY(!spend.retryable);
    QCOMPARE(spend.retryAfterMs, -1);
    QCOMPARE(classifyHttpError(400, "x", "context_length_exceeded", "", -1, std::nullopt).code, std::string("context.exhausted"));
    QCOMPARE(classifyHttpError(404, "not_found", "model_not_found", "", -1, std::nullopt).code, std::string("openai.model_not_found"));
    QCOMPARE(classifyHttpError(500, "", "", "", -1, std::nullopt).code, std::string("http.500"));
}

void TestResilience::backoffMatchesOracle() {
    const auto p = resilientRetryPolicy();
    QCOMPARE(p.baseDelayMs, 500);
    QCOMPARE(p.maxDelayMs, 8000);
    QCOMPARE(p.maxRetries, 2);
    QCOMPARE(p.seed, std::uint64_t(0x4D47));
    for (int n = 0; n <= 5; ++n) {
        const auto d = backoffDelayMs(p, n);
        QCOMPARE(d, oracleDelay(500, 8000, 0.2, 0x4D47, n));
        QVERIFY(d <= 8000);
        QVERIFY(d >= static_cast<std::int64_t>(std::min(8000.0, 500 * std::pow(2.0, n)) * 0.8));
    }
    RetryPolicy fixed = rateLimitOnlyPolicy(2, 60000);
    QCOMPARE(backoffDelayMs(fixed, 0), std::int64_t(1000));
    QCOMPARE(backoffDelayMs(fixed, 3), std::int64_t(1000));
}

void TestResilience::policyValidation() {
    QVERIFY(validateRetryPolicy(resilientRetryPolicy()).ok());
    auto p = resilientRetryPolicy();
    p.maxRetries = 6;
    QVERIFY(!validateRetryPolicy(p).ok());
    p = resilientRetryPolicy();
    p.jitter = 1.5;
    QVERIFY(!validateRetryPolicy(p).ok());
    p = resilientRetryPolicy();
    p.maxDelayMs = 100;
    QVERIFY(!validateRetryPolicy(p).ok());
    // Owner rule: only rate limits may be resent automatically; a policy listing any other kind is refused.
    for (auto k : {FailureKind::Overloaded, FailureKind::ServerError, FailureKind::Timeout, FailureKind::Network}) {
        p = resilientRetryPolicy();
        p.retryOn.push_back(k);
        const auto v = validateRetryPolicy(p);
        QVERIFY2(!v.ok() && v.error().code == "retry.invalid_policy", failureKindName(k).c_str());
    }
    QCOMPARE(resilientRetryPolicy().retryOn, std::vector<FailureKind>{FailureKind::RateLimited});
    // an invalid policy refuses before sending
    ScriptedModelProvider inner("scripted", localCaps(), {ok()});
    BudgetedProvider b(inner, {}, {});
    p = resilientRetryPolicy();
    p.maxRetries = -1;
    b.setRetryPolicy(p);
    QCOMPARE(b.send(req()).failure.code, std::string("retry.invalid_policy"));
    QCOMPARE(inner.calls(), 0);
}

void TestResilience::decideRetryMatrix() {
    const auto p = resilientRetryPolicy();
    QVERIFY(decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429), 0).retry);
    QCOMPARE(decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429), 1).waitMs, backoffDelayMs(p, 1));
    for (auto k : {FailureKind::Overloaded, FailureKind::ServerError, FailureKind::Timeout, FailureKind::Network})
        QVERIFY2(!decideRetry(p, makeFailure(k, "c", "m", 500), 0).retry, failureKindName(k).c_str());
    QCOMPARE(decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429, 2000), 0).waitMs, std::int64_t(2000));  // retry-after wins
    for (auto k : {FailureKind::Authentication, FailureKind::Permission, FailureKind::InvalidRequest, FailureKind::Refusal,
                   FailureKind::MalformedResponse, FailureKind::ContextExhausted, FailureKind::SpendLimit, FailureKind::NotFound})
        QVERIFY2(!decideRetry(p, makeFailure(k, "c", "m", 400), 0).retry, failureKindName(k).c_str());
    auto told = makeFailure(FailureKind::RateLimited, "c", "m", 429);
    told.retryable = false;  // x-should-retry: false
    const auto d = decideRetry(p, told, 0);
    QVERIFY(!d.retry);
    QVERIFY(QString::fromStdString(d.note).contains("said not to retry"));
    QVERIFY(!decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429), 2).retry);  // bound reached
    QVERIFY(QString::fromStdString(decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429), 2).note).contains("rate-limit retries: 2 of max 2"));
    QVERIFY(!decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429, 120000), 0).retry);  // above maximum wait
}

void TestResilience::uncertainOutcomesAreNeverResent() {
    // Owner rule: a 5xx, timeout or dropped connection after sending may have been processed (and charged); overload
    // is not a rate limit. None of them is sent again by itself: one send, the failure goes back to the caller.
    for (auto [k, status] : {std::pair{FailureKind::ServerError, 500}, std::pair{FailureKind::ServerError, 502},
                             std::pair{FailureKind::ServerError, 503}, std::pair{FailureKind::Timeout, 504},
                             std::pair{FailureKind::Timeout, 408}, std::pair{FailureKind::Network, 0},
                             std::pair{FailureKind::Overloaded, 529}}) {
        FakeClock clock;
        ScriptedModelProvider inner("scripted", localCaps(), {fail(k, status), ok()});
        BudgetedProvider b(inner, {}, {}, {}, &clock);
        b.setRetryPolicy(resilientRetryPolicy());
        const auto r = b.send(req());
        QVERIFY2(!r.ok && r.failure.kind == k, failureKindName(k).c_str());
        QCOMPARE(inner.calls(), 1);
        QVERIFY(clock.sleeps.empty());
        QCOMPARE(b.ledger().totals().attempts, 1);
    }
    // Rate limits are the one automatic resend: bounded, budget-checked and visible in the ledger.
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {fail(FailureKind::RateLimited, 429), fail(FailureKind::RateLimited, 429), ok()});
    BudgetedProvider b(inner, {}, {}, {}, &clock);
    b.setRetryPolicy(resilientRetryPolicy());
    QVERIFY(b.send(req()).ok);
    QCOMPARE(inner.calls(), 3);
    const auto p = resilientRetryPolicy();
    QCOMPARE(clock.sleeps, (std::vector<std::int64_t>{backoffDelayMs(p, 0), backoffDelayMs(p, 1)}));
    QCOMPARE(b.ledger().totals().attempts, 3);
}

void TestResilience::retriesAreBounded() {
    FakeClock clock;
    ScriptedModelProvider inner("scripted", localCaps(), {fail(FailureKind::RateLimited, 429)});
    BudgetedProvider b(inner, {}, {}, {}, &clock);
    b.setRetryPolicy(resilientRetryPolicy());
    const auto r = b.send(req());
    QCOMPARE(r.failure.kind, FailureKind::RateLimited);
    QCOMPARE(inner.calls(), 3);
    QVERIFY(QString::fromStdString(r.failure.message).contains("rate-limit retries: 2 of max 2"));
}

void TestResilience::nonRetryableKindsAreNotRetried() {
    for (auto k : {FailureKind::Authentication, FailureKind::Permission, FailureKind::Refusal, FailureKind::MalformedResponse,
                   FailureKind::ContextExhausted, FailureKind::InvalidRequest}) {
        FakeClock clock;
        ScriptedModelProvider inner("scripted", localCaps(), {fail(k, 400), ok()});
        BudgetedProvider b(inner, {}, {}, {}, &clock);
        b.setRetryPolicy(resilientRetryPolicy());
        QVERIFY(!b.send(req()).ok);
        QVERIFY2(inner.calls() == 1, failureKindName(k).c_str());
        QVERIFY(clock.sleeps.empty());
    }
}

void TestResilience::defaultPolicyKeepsMg176Behaviour() {
    FakeClock clock;
    ScriptedModelProvider over("scripted", localCaps(), {fail(FailureKind::Overloaded, 529), ok()});
    BudgetedProvider b(over, {}, {}, {}, &clock);
    QVERIFY(!b.send(req()).ok);
    QCOMPARE(over.calls(), 1);
    ScriptedModelProvider rl("scripted", localCaps(), {fail(FailureKind::RateLimited, 429)});
    BudgetedProvider b2(rl, {}, {}, {}, &clock);
    QVERIFY(QString::fromStdString(b2.send(req()).failure.message).contains("rate-limit retries: 2 of max 2"));
    QCOMPARE(rl.calls(), 3);
}

void TestResilience::remoteFallbackIsRefused() {
    ScriptedModelProvider primary("local", localCaps(), {fail(FailureKind::Overloaded, 529)});
    ScriptedModelProvider remote("remote-shaped", remoteCaps(), {ok()});
    FallbackNotice notice;
    const auto r = sendWithVisibleFallback(primary, &remote, req(), &notice);
    QCOMPARE(r.failure.kind, FailureKind::RemoteFallbackRefused);
    QCOMPARE(remote.calls(), 0);
    QVERIFY(!notice.usedFallback);
    QVERIFY(QString::fromStdString(notice.text).contains("remote"));
}

void TestResilience::localFallbackIsVisible() {
    ScriptedModelProvider primary("primary-local", localCaps(), {fail(FailureKind::Overloaded, 529)});
    ScriptedModelProvider local("fallback-local", localCaps(), {ok()});
    FallbackNotice notice;
    const auto r = sendWithVisibleFallback(primary, &local, req(), &notice);
    QVERIFY(r.ok);
    QVERIFY(notice.usedFallback);
    QCOMPARE(notice.primaryFailure.kind, FailureKind::Overloaded);
    QCOMPARE(notice.fallbackProvider, std::string("fallback-local"));
    QVERIFY2(QString::fromStdString(notice.text).contains("primary-local failed (overloaded"), notice.text.c_str());
    QVERIFY(QString::fromStdString(notice.text).contains("answered by fallback-local"));
    // no fallback when the primary succeeds
    ScriptedModelProvider good("primary-local", localCaps(), {ok()});
    FallbackNotice n2;
    QVERIFY(sendWithVisibleFallback(good, &local, req(), &n2).ok);
    QVERIFY(!n2.usedFallback);
}

void TestResilience::cancelledPrimaryHasNoFallback() {
    ScriptedModelProvider primary("primary-local", localCaps(), {fail(FailureKind::Cancelled, 0)});
    ScriptedModelProvider local("fallback-local", localCaps(), {ok()});
    FallbackNotice notice;
    const auto r = sendWithVisibleFallback(primary, &local, req(), &notice);
    QCOMPARE(r.failure.kind, FailureKind::Cancelled);
    QCOMPARE(local.calls(), 0);
    QVERIFY(!notice.usedFallback);
}

MG_QTEST_GUILESS_MAIN(test_resilience, TestResilience)
#include "test_resilience.moc"
