// MG-2984 (new capability provider-privacy: attempt.failure-class) Qt-free check, backlog.mg2984.ac01: each provider response is
// classified with the served model as reported, the runtime and the visible byte count. Synthetic responses only, built in
// memory: no provider is called, no key is read, and the fixtures are not evidence of any real run.
// Planted faults: a record whose served model is replaced by the requested model, and a record whose visible byte count
// includes the hidden content block bytes.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/attempt_class.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Fixture {
    StructuredResponse r;
    std::string requested;
    std::int64_t elapsed = 0;
    std::string expectClass;
};

StructuredResponse resp(bool ok, std::string text, StopReason stop, std::string raw, std::string model = "served-model-a") {
    StructuredResponse r;
    r.ok = ok;
    r.text = std::move(text);
    r.stopReason = stop;
    r.stopReasonRaw = std::move(raw);
    r.model = std::move(model);
    r.providerName = "claude";
    r.providerKind = ProviderKind::Claude;
    return r;
}

std::string clipped(const std::string& s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

// Independent oracle (spec FR-001..FR-006): recomputes the record from the fixture's response.
bool recordOk(const Json& j, const Fixture& f) {
    const StructuredResponse& r = f.r;
    const bool mock = r.isMock || r.providerKind == ProviderKind::Mock;
    std::string kind = mock ? "mock" : r.providerKind == ProviderKind::Claude ? "claude"
                                     : r.providerKind == ProviderKind::LocalCompatible ? "local-compatible" : "offline";
    const bool failed = f.expectClass == "failed";
    std::string served = r.model.empty() ? "unreported" : clipped(r.model, 128);
    return j["class"].asString() == f.expectClass && j["served_model"].asString() == served &&
           j["requested_model"].asString() == clipped(f.requested, 128) && j["runtime"]["kind"].asString() == kind &&
           j["runtime"]["mock"].asBool(!mock) == mock && j["runtime"]["provider"].asString() == clipped(r.providerName, 64) &&
           j["runtime"]["elapsed_ms"].asInt(-2) == (f.elapsed < 0 ? -1 : f.elapsed) &&
           j["visible_bytes"].asInt(-1) == static_cast<std::int64_t>(r.text.size()) &&
           j["tool_calls"].asInt(-1) == static_cast<std::int64_t>(r.toolCalls.size()) &&
           j["stop_reason_raw"].asString() == clipped(r.stopReasonRaw, 64) &&
           j["failure_kind"].asString() == (failed ? failureKindName(r.failure.kind) : std::string()) &&
           j["failure_code"].asString() == (failed ? clipped(r.failure.code, 64) : std::string());
}
Json rec(const Fixture& f) { return attemptResponseClassToJson(classifyAttemptResponse(f.r, f.requested, f.elapsed)); }
}  // namespace

MG_TEST_MAIN(mg2984_attempt_class_check) {
    std::vector<Fixture> fx;
    // One response per class.
    fx.push_back({resp(true, "{\"notes\":[60,62]}", StopReason::EndTurn, "end_turn"), "requested-model", 1200, "answered"});
    Fixture cut{resp(true, "{\"notes\":[6", StopReason::MaxTokens, "max_tokens"), "requested-model", 900, "truncated"};
    cut.r.toolCalls.push_back(ToolCall{"t1", "score_notes", Json::object()});
    fx.push_back(cut);
    Fixture ctx{resp(false, "", StopReason::ContextWindowExceeded, "model_context_window_exceeded"), "requested-model", 50, "context_exhausted"};
    ctx.r.failure = makeFailure(FailureKind::ContextExhausted, "provider.context_exhausted", "the conversation does not fit");
    fx.push_back(ctx);
    Fixture ref{resp(false, "", StopReason::Refusal, "refusal"), "requested-model", 300, "refusal"};
    ref.r.failure = makeFailure(FailureKind::Refusal, "provider.refusal", "refused");
    fx.push_back(ref);
    fx.push_back({resp(true, "", StopReason::EndTurn, "end_turn"), "requested-model", 10, "empty"});
    Fixture to{resp(false, "", StopReason::None, ""), "requested-model", 30000, "failed"};
    to.r.failure = makeFailure(FailureKind::Timeout, "net.timeout", "timed out");
    fx.push_back(to);
    // Served model differs from the requested one; no model reported; multi-byte text; over-long model; negative time.
    Fixture diff{resp(true, "ok", StopReason::EndTurn, "end_turn", "served-model-b"), "requested-model", 5, "answered"};
    fx.push_back(diff);
    Fixture unrep{resp(true, "ok", StopReason::EndTurn, "end_turn", ""), "requested-model", -7, "answered"};
    fx.push_back(unrep);
    Fixture mb{resp(true, "\xC3\xA9t\xC3\xA9 \xE2\x99\xAA", StopReason::EndTurn, "end_turn", std::string(200, 'm')), "requested-model", 1, "answered"};
    mb.r.providerKind = ProviderKind::LocalCompatible;
    mb.r.providerName = "local";
    fx.push_back(mb);
    // Tool calls only: answered with 0 visible bytes.
    Fixture tools{resp(true, "", StopReason::ToolUse, "tool_use"), "requested-model", 2, "answered"};
    tools.r.toolCalls.push_back(ToolCall{"t2", "score_summary", Json::object()});
    fx.push_back(tools);
    // A not-ok response with failure kind none fails closed.
    fx.push_back({resp(false, "", StopReason::None, ""), "requested-model", 3, "failed"});
    // A mock that claims to be Claude is still a mock; its hidden content block is never counted.
    Fixture mock{resp(true, "mock answer", StopReason::EndTurn, "end_turn"), "requested-model", 4, "answered"};
    mock.r.isMock = true;
    Json hidden = Json::object();
    hidden["type"] = "thinking";
    hidden["thinking"] = std::string(500, 'x');
    mock.r.contentBlocks.push_back(hidden);
    fx.push_back(mock);

    for (std::size_t i = 0; i < fx.size(); ++i) check(recordOk(rec(fx[i]), fx[i]), "fixture " + std::to_string(i) + " (" + fx[i].expectClass + ")");
    const Json jd = rec(fx[6]), ju = rec(fx[7]), jm = rec(fx[8]), jk = rec(fx[11]);
    check(jd["served_model"].asString() == "served-model-b" && jd["requested_model"].asString() == "requested-model", "served model as reported");
    check(ju["served_model"].asString() == "unreported" && ju["runtime"]["elapsed_ms"].asInt() == -1, "unreported model, unknown time");
    check(jm["visible_bytes"].asInt() == 9 && jm["served_model"].asString().size() == 128 && jm["runtime"]["kind"].asString() == "local-compatible",
          "UTF-8 bytes, clipped model, local runtime");
    check(jk["runtime"]["kind"].asString() == "mock" && jk["runtime"]["mock"].asBool() && jk["visible_bytes"].asInt() == 11, "mock labelled, hidden block not counted");
    check(rec(fx[1])["class"].asString() == "truncated" && rec(fx[1])["tool_calls"].asInt() == 1, "cut answer with a tool call is truncated");
    check(rec(fx[10])["failure_kind"].asString() == "none", "failure kind none fails closed");

    // Planted faults.
    Json p1 = jd;
    p1["served_model"] = jd["requested_model"];
    Json p2 = jk;
    p2["visible_bytes"] = static_cast<std::int64_t>(fx[11].r.text.size() + hidden.dump().size());
    const bool caught1 = !recordOk(p1, fx[6]), caught2 = !recordOk(p2, fx[11]);
    check(caught1 && caught2, "planted records are rejected");
    std::printf("planted fault (served model replaced by the requested model): %s\n", caught1 ? "caught" : "MISSED");
    std::printf("planted fault (visible bytes count the hidden reasoning block): %s\n", caught2 ? "caught" : "MISSED");

    if (failures) return 1;
    std::printf("mg2984_attempt_class_check: OK\n");
    return 0;
}
