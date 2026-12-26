// Qt-free provider operations check (MG-176+): links only mg_core and runs in the core-only preset, proving the
// budget/resilience/privacy/audit layers keep the MG-009 boundary (no Qt, no network). Scripted providers only:
// protocol evidence, never a real model run. Each provider-operations feature appends a step here.
#include "mg_test_main.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <thread>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/project.h"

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
    s.model = "check-model";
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
    // A mismatched request is refused and no recorded answer is served; the record is not consumed, so the matching
    // request is still answered afterwards.
    {
        ReplayProvider strict(back.value());
        const auto refused = strict.send(other);
        CHECK(!refused.ok && refused.text.empty() && refused.toolCalls.empty() && strict.served() == 0);
        CHECK(refused.failure.message.find("request hash mismatch") != std::string::npos);
        const auto served = strict.send(request());
        CHECK(served.ok && served.text == "ok" && strict.served() == 1);
    }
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
    CHECK(std::string(kAuditRecordOptionalFields[0]) == "requested_model");
    const auto back2 = auditFromJson(j2);
    CHECK(back2.ok() && back2.value().records[0].requestedModel == "check-model");
    return 0;
}

// Fix (research audit gap 4): every record keeps the wall-clock latency of the provider call (steady clock, ms) and
// the provider's own stop reason; both survive the JSON round trip; a format 1 audit (no latency) loads as unknown.
struct SlowProvider : ModelProvider {
    std::string name() const override { return "slow"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
    StructuredResponse send(const StructuredRequest&) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        auto r = ok();
        r.stopReason = StopReason::MaxTokens;
        r.stopReasonRaw = "max_tokens";
        return r;
    }
};
int auditLatencyStep() {
    static_assert(kAuditFormatVersion == 2, "latency and raw stop reason are audit format 2");
    SlowProvider slow;
    SessionAudit audit;
    RecordingProvider rec(slow, audit, true, PrivacyPolicy{});
    CHECK(rec.send(request()).ok && audit.records.size() == 1);
    const auto& r0 = audit.records[0];
    CHECK(r0.latencyMs.has_value() && *r0.latencyMs >= 25 && *r0.latencyMs < 60000);
    CHECK(r0.stopReason == "max_tokens" && r0.stopReasonRaw == "max_tokens");
    const Json j = auditToJson(audit);
    CHECK(j["version"].asInt() == 2);
    CHECK(j["records"].asArray()[0]["latency_ms"].asInt() == *r0.latencyMs);
    CHECK(j["records"].asArray()[0]["stop_reason_raw"].asString() == "max_tokens");
    const auto back = auditFromJson(j);
    CHECK(back.ok() && back.value().records[0].latencyMs == r0.latencyMs && back.value().records[0].stopReasonRaw == "max_tokens");
    CHECK(auditToJson(back.value()).dump() == j.dump());
    // Format 1 document (written before this fix): readable, latency unknown (not 0), raw stop reason unknown.
    auto v1 = j.asObject();
    v1["version"] = Json(1);
    JsonArray recs;
    for (const auto& r : j["records"].asArray()) {
        auto o = r.asObject();
        o.erase("latency_ms");
        o.erase("stop_reason_raw");
        recs.push_back(Json(o));
    }
    v1["records"] = Json(recs);
    const auto old = auditFromJson(Json(v1));
    CHECK(old.ok() && old.value().version == 1 && !old.value().records[0].latencyMs.has_value());
    CHECK(old.value().records[0].stopReasonRaw.empty() && old.value().records[0].stopReason == "max_tokens");
    CHECK(auditToJson(old.value()).dump().find("latency_ms") == std::string::npos);  // unknown is never written as 0
    // Recorded fields (mismatch item 4): a record writes exactly kAuditRecordFields plus, only with the opt-in
    // transcript, a "transcript" object with exactly kAuditTranscriptFields.
    {
        auto keys = [](const Json& o) {
            std::set<std::string> k;
            for (const auto& kv : o.asObject()) k.insert(kv.first);
            return k;
        };
        std::set<std::string> recordFields(std::begin(kAuditRecordFields), std::end(kAuditRecordFields));
        const std::set<std::string> transcriptFields(std::begin(kAuditTranscriptFields), std::end(kAuditTranscriptFields));
        SessionAudit plain;
        RecordingProvider noText(slow, plain, false, PrivacyPolicy{});
        CHECK(noText.send(request()).ok);
        CHECK(keys(auditToJson(plain)["records"].asArray()[0]) == recordFields);
        recordFields.insert("transcript");
        CHECK(keys(j["records"].asArray()[0]) == recordFields);
        CHECK(keys(j["records"].asArray()[0]["transcript"]) == transcriptFields);
    }
    // A newer format is still refused.
    auto newer = j.asObject();
    newer["version"] = Json(kAuditFormatVersion + 1);
    CHECK(auditFromJson(Json(newer)).error().code == "audit.version");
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
int fingerprintVersionStep() {
    // MG-4170: the session audit fingerprints tool calls and tool results (version 2); version 1 stays for its other
    // users, old records read as version 1, requests without tools have the same value in both versions, and a
    // diverged replay names its cause.
    auto tool = request();
    ChatTurn call;
    call.role = "assistant";
    call.toolCalls = {{"t1", "song_read", Json::parse(R"({"include_score":false})").value()}};
    ChatTurn answer;
    answer.role = "user";
    answer.toolResults = {{"t1", R"({"revision":1})", false}};
    tool.turns.push_back(call);
    tool.turns.push_back(answer);
    // AC-3 / FR-002 / SC-005: no tools, no change.
    CHECK(requestHash(request(), 2) == requestHash(request(), 1) && requestHash(request(), 1) == requestHash(request()));
    // FR-006: the one-argument fingerprint is version 1, also for a request with tools.
    CHECK(requestHash(tool) == requestHash(tool, 1) && requestHash(tool, 1) != requestHash(tool, 2));
    // FR-001: each part of a tool result and of a tool call changes the version-2 value, never the version-1 value.
    const std::string base = requestHash(tool, 2);
    auto content = tool;
    content.turns[2].toolResults[0].content = R"({"revision":2})";
    auto error = tool;
    error.turns[2].toolResults[0].isError = true;
    auto answers = tool;
    answers.turns[2].toolResults[0].toolUseId = "t2";
    auto callId = tool;
    callId.turns[1].toolCalls[0].id = "t9";
    auto input = tool;
    input.turns[1].toolCalls[0].input = Json::parse(R"({"include_score":true})").value();
    for (const StructuredRequest* v : {&content, &error, &answers, &callId, &input}) {
        CHECK(requestHash(*v, 2) != base);
        CHECK(requestHash(*v, 1) == requestHash(tool, 1));  // what version 1 could not see
    }
    // AC-1 / FR-003 / FR-005 / FR-008: a new record carries version 2 and the version-1 value; a replay with another
    // tool result is refused and says that only a tool result differs; another text names the prompt or text.
    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {ok()});
    SessionAudit audit;
    audit.sessionId = "mg4170";
    RecordingProvider rec(inner, audit, true, PrivacyPolicy{});
    CHECK(rec.send(tool).ok && audit.records.size() == 1);
    CHECK(audit.records[0].requestHashVersion == 2 && audit.records[0].requestHash == base);
    CHECK(audit.records[0].requestHashV1 == requestHash(tool, 1));
    const Json j = auditToJson(audit);
    CHECK(j["records"].asArray()[0]["request_hash_version"].asInt() == 2);
    CHECK(j["records"].asArray()[0]["request_hash_v1"].asString() == requestHash(tool, 1));
    const auto back = auditFromJson(j);
    CHECK(back.ok() && back.value().records[0].requestHashVersion == 2 && back.value().records[0].requestHashV1 == requestHash(tool, 1));
    {
        ReplayProvider replay(back.value());
        const auto refused = replay.send(content);
        CHECK(!refused.ok && refused.failure.code == "replay.diverged" && refused.text.empty() && replay.served() == 0);
        CHECK(refused.failure.message.find("request hash mismatch, fingerprint version 2") != std::string::npos);
        CHECK(refused.failure.message.find("only in a tool call or tool result") != std::string::npos);
        CHECK(refused.failure.message.find("new id or revision") != std::string::npos);
        auto text = tool;
        text.turns[0].text = "different";
        const auto other = replay.send(text);
        CHECK(other.failure.code == "replay.diverged" && other.failure.message.find("prompt, text, model or offered tools") != std::string::npos);
        CHECK(replay.send(tool).ok && replay.served() == 1);
    }
    // AC-2 / FR-004 / SC-003: a record written before the fields (no request_hash_version or request_hash_v1, a
    // version-1 value) reads as version 1 and replays the same tool request; a different tool result is not noticed
    // there (the documented limit of version 1).
    JsonObject root = j.asObject();
    JsonArray records = root["records"].asArray();
    JsonObject old = records[0].asObject();
    old.erase("request_hash_version");
    old.erase("request_hash_v1");
    old["request_hash"] = Json(requestHash(tool, 1));
    records[0] = Json(old);
    root["records"] = Json(records);
    const auto legacy = auditFromJson(Json(root));
    CHECK(legacy.ok() && legacy.value().records[0].requestHashVersion == 1 && legacy.value().records[0].requestHashV1.empty());
    CHECK(ReplayProvider(legacy.value()).send(tool).ok);     // planted fault "absent read as 2" fails here
    CHECK(ReplayProvider(legacy.value()).send(content).ok);  // version 1 cannot see the tool result
    {
        auto text = tool;
        text.turns[0].text = "different";
        const auto other = ReplayProvider(legacy.value()).send(text);
        CHECK(other.failure.code == "replay.diverged" && other.failure.message.find("fingerprint version 1") != std::string::npos);
        CHECK(other.failure.message.find("prompt, text, model or offered tools") != std::string::npos);
    }
    // FR-004: an unknown version refuses the audit.
    for (const Json& bad : {Json(3), Json("2"), Json(0)}) {
        JsonObject r = records[0].asObject();
        r["request_hash_version"] = bad;
        JsonObject root2 = root;
        JsonArray recs2 = records;
        recs2[0] = Json(r);
        root2["records"] = Json(recs2);
        const auto refused = auditFromJson(Json(root2));
        CHECK(!refused.ok() && refused.error().code == "audit.format");
        CHECK(refused.error().message.find("request_hash_version") != std::string::npos);
    }
    return 0;
}
// MG-4362 US6: a replay that only another setting stops names that setting with the recorded and the present value.
int replaySettingsStep() {
    const auto recorded = [](const StructuredRequest& r) {
        ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {ok()});
        SessionAudit audit;
        audit.sessionId = "mg4362";
        RecordingProvider rec(inner, audit, true, PrivacyPolicy{});
        (void)rec.send(r);
        return audit;
    };
    const auto refusal = [](const SessionAudit& a, const StructuredRequest& r) {
        ReplayProvider replay(a);
        const auto out = replay.send(r);
        return !out.ok && out.failure.code == "replay.diverged" ? out.failure.message : std::string("not refused");
    };
    const auto has = [](const std::string& s, const char* part) { return s.find(part) != std::string::npos; };

    auto first = request();
    first.maxTokens = 4096;
    first.reasoning = "high";
    const SessionAudit audit = recorded(first);
    CHECK(audit.records.size() == 1 && ReplayProvider(audit).send(first).ok);
    CHECK(!auditToJson(audit)["records"].asArray()[0].contains("request_settings"));  // nothing new is stored

    auto limit = first;
    limit.maxTokens = 2048;
    std::string said = refusal(audit, limit);
    std::printf("output limit: %s\n", said.c_str());
    CHECK(has(said, "only in its output limit (4096 recorded, 2048 now) ("));
    CHECK(!has(said, "reasoning setting") && !has(said, "grammar") && !has(said, "cache mark"));

    auto thinking = first;
    thinking.reasoning.clear();
    CHECK(has(refusal(audit, thinking), "only in its reasoning setting (high recorded, none now) ("));

    auto grammar = first;
    grammar.grammar = StructuredRequest::Grammar{"check.grammar", "gbnf", "root ::= \"a\"", sha256Hex("root ::= \"a\"")};
    CHECK(has(refusal(audit, grammar), "only in its grammar (none recorded, one now) ("));

    auto mark = first;
    mark.cachePrefix = true;
    CHECK(has(refusal(audit, mark), "only in its cache mark (not set recorded, set now) ("));
    CHECK(has(refusal(recorded(mark), first), "only in its cache mark (set recorded, not set now) ("));

    auto two = limit;
    two.reasoning = "low";
    CHECK(has(refusal(audit, two), "only in its output limit (4096 recorded, 2048 now) and reasoning setting (high recorded, low now) ("));

    // Planted fault 4362-replay-hides-the-text: another text is never hidden behind the limit.
    auto text = limit;
    text.turns[0].text = "different";
    said = refusal(audit, text);
    std::printf("limit and text: %s\n", said.c_str());
    CHECK(!has(said, " only in ") && has(said, "prompt, text, model or offered tools") && has(said, "output limit (4096 recorded, 2048 now)"));

    // A setting and another tool result.
    auto tool = first;
    ChatTurn call;
    call.role = "assistant";
    call.toolCalls = {{"t1", "song_read", Json::object()}};
    ChatTurn answer;
    answer.role = "user";
    answer.toolResults = {{"t1", R"({"revision":1})", false}};
    tool.turns.push_back(call);
    tool.turns.push_back(answer);
    auto result = tool;
    result.turns[2].toolResults[0].content = R"({"revision":2})";
    result.maxTokens = 2048;
    CHECK(has(refusal(recorded(tool), result), "only in its output limit (4096 recorded, 2048 now) and in a tool call or tool result ("));

    // An audit without the run's setup holds no limit: it is never given as 0.
    SessionAudit bare = audit;
    bare.runSetup.reset();
    said = refusal(bare, limit);
    CHECK(!has(said, " only in ") && has(said, "output limit") && !has(said, "0 recorded"));

    // A record of before fingerprint version 2 names the setting too.
    SessionAudit old = audit;
    old.records[0].requestHashVersion = 1;
    old.records[0].requestHashV1.clear();
    old.records[0].requestHash = requestHash(first, 1);
    CHECK(has(refusal(old, limit), "only in its output limit (4096 recorded, 2048 now) (request hash mismatch, fingerprint version 1"));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(provider_ops_check, int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "replay_settings") {
        if (int rc = replaySettingsStep()) return rc;
        std::printf("provider_ops_check: OK replay_settings\n");
        return 0;
    }
    if (int rc = declaredCapabilityStep()) return rc;
    if (int rc = budgetStep()) return rc;
    if (int rc = resilienceStep()) return rc;
    if (int rc = privacyStep()) return rc;
    if (int rc = auditStep()) return rc;
    if (int rc = auditLatencyStep()) return rc;
    if (int rc = fingerprintVersionStep()) return rc;
    std::printf("provider_ops_check: OK\n");
    return 0;
}
