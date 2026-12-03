// Qt-free provider operations check (MG-176+): links only mg_core and runs in the core-only preset, proving the
// budget/resilience/privacy/audit layers keep the MG-009 boundary (no Qt, no network). Scripted providers only:
// protocol evidence, never a real model run. Each provider-operations feature appends a step here.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
StructuredRequest request() {
    StructuredRequest r;
    r.model = "check-model";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 50;
    return r;
}
StructuredResponse ok() {
    StructuredResponse s;
    s.ok = true;
    s.text = "ok";
    s.usage.inputTokens = 1000;
    s.usage.outputTokens = 2000;
    s.usage.reported = true;
    return s;
}
struct NoSleepClock : BudgetClock {
    std::int64_t now = 0;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override { now += ms; return !cancel.load(); }
};

int budgetStep() {
    // MG-176: cost oracle, unknown price label, fail-closed request limit, bounded rate-limit retry.
    PriceTable prices;
    ModelPrice p;
    p.model = "check-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    CHECK(prices.set(p).ok());
    TokenUsage u;
    u.inputTokens = 1000;
    u.outputTokens = 2000;
    const auto c = estimateCost(u, prices, "check-model");
    CHECK(c.known && std::fabs(c.amount - 0.033) < 1e-9);
    CHECK(formatCost(estimateCost(u, prices, "nope")).rfind("unknown (", 0) == 0);

    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {ok()});
    BudgetLimits l;
    l.maxRequests = 1;
    BudgetedProvider b(inner, l, prices);
    CHECK(b.send(request()).ok);
    const auto refused = b.send(request());
    CHECK(!refused.ok && refused.failure.code == "budget.requests" && inner.calls() == 1);

    StructuredResponse limited;
    limited.failure = makeFailure(FailureKind::RateLimited, "http.429", "HTTP 429", 429, 0);
    ScriptedModelProvider rl("scripted", localCompatibleCapabilities(false), {limited});
    NoSleepClock clock;
    BudgetedProvider br(rl, {}, prices, {}, &clock);
    CHECK(!br.send(request()).ok);
    CHECK(rl.calls() == 3 && br.ledger().totals().attempts == 3);
    return 0;
}

int resilienceStep() {
    // MG-177: bounded backoff, no retry of authentication, remote fallback refused before sending.
    const auto p = resilientRetryPolicy();
    for (int n = 0; n <= 5; ++n) CHECK(backoffDelayMs(p, n) <= p.maxDelayMs);
    CHECK(!decideRetry(p, makeFailure(FailureKind::Authentication, "c", "m", 401), 0).retry);
    // Owner rule: only rate limits are resent automatically; uncertain outcomes (5xx, timeouts, dropped connections)
    // and overload are held for the person, even when a policy lists them.
    CHECK(decideRetry(p, makeFailure(FailureKind::RateLimited, "c", "m", 429), 0).retry);
    for (auto k : {FailureKind::Overloaded, FailureKind::ServerError, FailureKind::Timeout, FailureKind::Network}) {
        CHECK(!decideRetry(p, makeFailure(k, "c", "m", 500), 0).retry);
        CHECK(!isAutoResendable(k));
        RetryPolicy wide = p;
        wide.retryOn.push_back(k);
        CHECK(!validateRetryPolicy(wide).ok());
        CHECK(!decideRetry(wide, makeFailure(k, "c", "m", 500), 0).retry);
    }
    CHECK(isAutoResendable(FailureKind::RateLimited));
    ScriptedModelProvider primary("local", localCompatibleCapabilities(false), {ok()});
    ScriptedModelProvider remote("remote", localCompatibleCapabilities(true), {ok()});
    const auto r = sendWithVisibleFallback(primary, &remote, request());
    CHECK(r.failure.kind == FailureKind::RemoteFallbackRefused && remote.calls() == 0 && primary.calls() == 0);
    return 0;
}

int privacyStep() {
    // MG-179: redaction counts and a minimal score context without title, track names or metadata.
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra"};
    RedactionReport r;
    const auto out = redactText(R"(Alexandra at C:\)" R"(Users\x\a.mid, alexandra@example.com, C/G in 4/4)", p, &r);
    CHECK(r.paths == 1 && r.emails == 1 && r.personal == 1);
    CHECK(out.find("C/G in 4/4") != std::string::npos);
    Composition c;
    c.title = "Alexandra song";
    c.metadata["source"] = R"(C:\)" R"(Users\x\a.mid)";
    Track t;
    t.name = "Alexandra lead";
    t.role = TrackRole::Lead;
    c.tracks.push_back(t);
    const auto ctx = minimalScoreContext(c, p);
    CHECK(ctx.find("Alexandra") == std::string::npos && ctx.find("Users") == std::string::npos && ctx.find("tempo:") != std::string::npos);
    return 0;
}
int auditStep() {
    // MG-180: record with transcript, JSON round trip, offline replay of the same answer, divergence refused.
    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {ok()});
    SessionAudit audit;
    audit.sessionId = "check";
    RecordingProvider rec(inner, audit, true, PrivacyPolicy{});
    CHECK(rec.send(request()).ok && audit.records.size() == 1 && audit.records[0].responseHash.size() == 64);
    const auto back = auditFromJson(auditToJson(audit));
    CHECK(back.ok());
    ReplayProvider replay(back.value());
    const auto r = replay.send(request());
    CHECK(r.ok && r.text == "ok" && replay.isMock());
    auto other = request();
    other.turns[0].text = "different";
    CHECK(ReplayProvider(back.value()).send(other).failure.code == "replay.diverged");
    // Fix 2026-12-03 (paper item 3): the record keeps the model id the provider actually served; when it differs from
    // the requested (pinned) id, the requested id is kept beside it so the mismatch is visible.
    CHECK(audit.records[0].model == "check-model" && audit.records[0].requestedModel.empty());
    CHECK(!auditToJson(audit)["records"].asArray()[0].contains("requested_model"));
    auto served = ok();
    served.model = "check-model-20261201";
    ScriptedModelProvider aliased("scripted", localCompatibleCapabilities(false), {served});
    SessionAudit a2;
    RecordingProvider rec2(aliased, a2, false, PrivacyPolicy{});
    CHECK(rec2.send(request()).ok && a2.records.size() == 1);
    CHECK(a2.records[0].model == "check-model-20261201" && a2.records[0].requestedModel == "check-model");
    const auto j2 = auditToJson(a2);
    CHECK(j2["records"].asArray()[0]["requested_model"].asString() == "check-model");
    const auto back2 = auditFromJson(j2);
    CHECK(back2.ok() && back2.value().records[0].requestedModel == "check-model");
    return 0;
}
int declaredCapabilityStep() {
    // Fix 2026-12-03 (paper item 19): capability checks use what the adapter declares (no probe); the refusal says so.
    auto caps = localCompatibleCapabilities(false);
    caps.toolUse = false;
    caps.structuredOutput = false;
    auto req = request();
    req.tools.push_back({"set_tempo", "d", Json::parse(R"({"type":"object"})").value(), true});
    const auto f = validateRequest(req, caps);
    CHECK(f && f->kind == FailureKind::Unsupported && f->message.find("does not declare tool use") != std::string::npos);
    auto schema = request();
    schema.outputSchema = Json::parse(R"({"type":"object"})").value();
    const auto g = validateRequest(schema, caps);
    CHECK(g && g->message.find("does not declare structured output") != std::string::npos);
    return 0;
}
}  // namespace

MG_TEST_MAIN(provider_ops_check) {
    if (int rc = declaredCapabilityStep()) return rc;
    if (int rc = budgetStep()) return rc;
    if (int rc = resilienceStep()) return rc;
    if (int rc = privacyStep()) return rc;
    if (int rc = auditStep()) return rc;
    std::printf("provider_ops_check: OK\n");
    return 0;
}
