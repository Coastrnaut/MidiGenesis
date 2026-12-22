// MG-2984 (new capability provider-privacy: attempt.failure-class) Qt-free check, backlog.mg2984.ac01.
// Each provider response (one attempt) is classified with the served model as reported, the runtime and the visible
// byte count. Synthetic responses only: no provider is called, no key is read, and these fixtures are not evidence of
// any real run. An independent oracle recomputes every record from its fixture and rejects two planted records.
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
    std::string label;
    StructuredResponse r;
    std::string requested;
    std::int64_t elapsed = 0;
    std::string expectClass;
};

// Byte prefix that keeps whole UTF-8 code points (written apart from the product's helper).
std::string oracleClip(const std::string& s, std::size_t n) {
    if (s.size() <= n) return s;
    std::string out;
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char b = static_cast<unsigned char>(s[i]);
        const std::size_t len = b < 0x80 ? 1 : (b >> 5) == 0x6 ? 2 : (b >> 4) == 0xE ? 3 : 4;
        if (out.size() + len > n) break;
        out += s.substr(i, len);
        i += len;
    }
    return out;
}

// Independent oracle (spec FR-001..FR-006, data-model.md) over the fixture's raw fields.
bool recordOk(const Json& j, const Fixture& f) {
    const StructuredResponse& r = f.r;
    std::string cls;
    const bool kindRefusal = r.failure.kind == FailureKind::Refusal;
    const bool kindContext = r.failure.kind == FailureKind::ContextExhausted;
    if (!r.ok && !kindRefusal && !kindContext) cls = "failed";
    else if (r.stopReason == StopReason::Refusal || kindRefusal) cls = "refusal";
    else if (r.stopReason == StopReason::ContextWindowExceeded || kindContext) cls = "context_exhausted";
    else if (r.stopReason == StopReason::MaxTokens) cls = "truncated";
    else if (r.text.empty() && r.toolCalls.empty()) cls = "empty";
    else cls = "answered";
    if (j["class"].asString() != cls) return false;
    const std::string served = r.model.empty() ? "unreported" : oracleClip(r.model, 128);
    if (j["served_model"].asString() != served) return false;
    if (j["requested_model"].asString() != oracleClip(f.requested, 128)) return false;
    const bool mock = r.isMock || r.providerKind == ProviderKind::Mock;
    const Json& rt = j["runtime"];
    if (rt["mock"].asBool(!mock) != mock) return false;
    if (rt["kind"].asString() != (mock ? "mock" : providerKindName(r.providerKind))) return false;
    if (rt["provider"].asString() != oracleClip(r.providerName, 64)) return false;
    if (rt["elapsed_ms"].asInt(-2) != (f.elapsed < 0 ? -1 : f.elapsed)) return false;
    if (j["visible_bytes"].asInt(-1) != static_cast<std::int64_t>(r.text.size())) return false;
    if (j["tool_calls"].asInt(-1) != static_cast<std::int64_t>(r.toolCalls.size())) return false;
    if (j["stop_reason_raw"].asString() != oracleClip(r.stopReasonRaw, 64)) return false;
    const std::string fk = cls == "failed" ? failureKindName(r.failure.kind) : "";
    if (j["failure_kind"].asString() != (cls == "failed" && fk.empty() ? "none" : fk)) return false;
    if (j["failure_code"].asString() != (cls == "failed" ? oracleClip(r.failure.code, 64) : "")) return false;
    return true;
}

StructuredResponse base(const std::string& text, StopReason stop, const std::string& raw) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = stop;
    r.stopReasonRaw = raw;
    r.model = "synthetic-served-model";
    r.providerName = "synthetic-provider";
    r.providerKind = ProviderKind::Claude;
    return r;
}

}  // namespace

MG_TEST_MAIN(mg2984_attempt_class_check) {
    std::vector<Fixture> fx;
    // Six classes, one each.
    fx.push_back({"answered", base("an answer", StopReason::EndTurn, "end_turn"), "synthetic-requested-model", 1200, "answered"});
    {
        StructuredResponse r = base("cut", StopReason::MaxTokens, "max_tokens");
        r.toolCalls.push_back({"t1", "score_summary", Json::object()});
        fx.push_back({"truncated with a tool call", r, "synthetic-requested-model", 900, "truncated"});
    }
    fx.push_back({"context_exhausted", base("", StopReason::ContextWindowExceeded, "model_context_window_exceeded"),
                  "synthetic-requested-model", 50, "context_exhausted"});
    fx.push_back({"refusal", base("", StopReason::Refusal, "refusal"), "synthetic-requested-model", 40, "refusal"});
    fx.push_back({"empty", base("", StopReason::EndTurn, "end_turn"), "synthetic-requested-model", 30, "empty"});
    {
        StructuredResponse r = base("", StopReason::None, "");
        r.ok = false;
        r.failure.kind = FailureKind::Timeout;
        r.failure.code = "net.timeout";
        fx.push_back({"failed timeout", r, "synthetic-requested-model", 30000, "failed"});
    }
    // Served model differs from the requested one; it is recorded as reported.
    fx.push_back({"served differs", base("x", StopReason::EndTurn, "end_turn"), "another-requested-model", 10, "answered"});
    {
        StructuredResponse r = base("x", StopReason::EndTurn, "end_turn");
        r.model.clear();
        fx.push_back({"unreported model", r, "synthetic-requested-model", 10, "answered"});
    }
    // Multi-byte visible text (bytes, not characters); hidden content blocks are not counted.
    {
        StructuredResponse r = base("caf\xC3\xA9 \xE2\x99\xAA", StopReason::EndTurn, "end_turn");
        Json block = Json::object();
        block["type"] = "thinking";
        block["thinking"] = std::string(500, 'h');
        r.contentBlocks.push_back(block);
        fx.push_back({"multi-byte text", r, "synthetic-requested-model", 10, "answered"});
    }
    {
        StructuredResponse r = base("x", StopReason::EndTurn, "end_turn");
        r.model = std::string(127, 'm') + "\xC3\xA9" + std::string(40, 'm');
        fx.push_back({"over-long model", r, std::string(300, 'q'), 10, "answered"});
    }
    fx.push_back({"negative time", base("x", StopReason::EndTurn, "end_turn"), "synthetic-requested-model", -5, "answered"});
    {
        StructuredResponse r = base("x", StopReason::EndTurn, "end_turn");
        r.ok = false;
        fx.push_back({"not ok, kind none", r, "synthetic-requested-model", 10, "failed"});
    }
    // US2: a scripted response that claims kind claude but is a mock reads as mock.
    {
        StructuredResponse r = base("scripted", StopReason::EndTurn, "end_turn");
        r.isMock = true;
        fx.push_back({"mock claiming claude", r, "synthetic-requested-model", 5, "answered"});
    }
    {
        StructuredResponse r = base("tools only", StopReason::ToolUse, "tool_use");
        r.text.clear();
        r.toolCalls.push_back({"t2", "score_notes", Json::object()});
        fx.push_back({"tool calls only", r, "synthetic-requested-model", 5, "answered"});
    }

    int asExpected = 0;
    std::vector<Json> records;
    for (const Fixture& f : fx) {
        const Json j = attemptResponseClassToJson(classifyAttemptResponse(f.r, f.requested, f.elapsed));
        records.push_back(j);
        const bool ok = recordOk(j, f) && j["class"].asString() == f.expectClass;
        check(ok, "record " + f.label);
        if (ok && asExpected < 6 && &f - fx.data() < 6) ++asExpected;
    }
    check(asExpected == 6, "six classes as expected");
    std::printf("classes as expected: %d of 6\n", asExpected);
    check(records[6]["served_model"].asString() == "synthetic-served-model" &&
              records[6]["requested_model"].asString() == "another-requested-model",
          "served model recorded as reported, not the requested one");
    check(records[7]["served_model"].asString() == "unreported", "empty model reads unreported");
    check(records[8]["visible_bytes"].asInt() == 9, "multi-byte text counted in UTF-8 bytes (9)");
    check(records[9]["served_model"].asString().size() == 127, "model clipped at a code point boundary (127 bytes)");
    check(records[9]["requested_model"].asString().size() == 128, "requested model clipped to 128 bytes");
    check(records[10]["runtime"]["elapsed_ms"].asInt() == -1, "negative time recorded as -1");
    check(records[11]["failure_kind"].asString() == "none", "not-ok with kind none fails closed with kind none");
    check(records[12]["runtime"]["kind"].asString() == "mock" && records[12]["runtime"]["mock"].asBool(),
          "mock never reads as claude");
    check(records[13]["visible_bytes"].asInt() == 0 && records[13]["tool_calls"].asInt() == 1, "tool calls only");
    check(records[0]["failure_kind"].asString().empty(), "answered leaves failure kind empty");

    // Planted fault 1: the served model replaced by the requested model.
    {
        Json p = records[6];
        p["served_model"] = fx[6].requested;
        const bool caught = !recordOk(p, fx[6]);
        check(caught, "planted served model rejected");
        std::printf("planted fault (served model replaced by requested model): %s\n", caught ? "caught" : "MISSED");
    }
    // Planted fault 2: the visible byte count includes the hidden content block bytes.
    {
        Json p = records[8];
        p["visible_bytes"] = static_cast<std::int64_t>(fx[8].r.text.size() + 500);
        const bool caught = !recordOk(p, fx[8]);
        check(caught, "planted visible byte count rejected");
        std::printf("planted fault (visible bytes include hidden content blocks): %s\n", caught ? "caught" : "MISSED");
    }

    if (failures) return 1;
    std::printf("mg2984_attempt_class_check: OK\n");
    return 0;
}
