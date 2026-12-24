// MG-1954: a tool argument cut off by the output limit gets its own code (tool.arguments_truncated), distinct from
// malformed, on the shared rule, the streamed route and the tool loop; tools are withheld when the output budget left
// is too small for a call, and a used-up budget sends nothing. Scripted providers and fixed stream bytes only: no
// network, no provider call, no spend. The planted run reverts the shared rule to the malformed code and must be caught.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/stream.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/fullsong_records.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
bool g_quiet = false;  // the planted run counts its failures without printing them
#define EXPECT(cond)                                                                    \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            if (!g_quiet) std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                                   \
        }                                                                               \
    } while (0)

Json parse(const std::string& s) {
    auto j = Json::parse(s);
    return j ? j.value() : Json::object();
}

using Rule = std::function<ProviderFailure(StopReason, const std::string&, const std::string&, const std::string&, const std::string&, int)>;

// FR-001/FR-002: the shared rule. Returns the number of failed expectations (so the planted run can count them).
int checkRule(const Rule& rule) {
    const int before = g_fail;
    const auto cut = rule(StopReason::MaxTokens, "length", "response.malformed", "tool call arguments are not valid JSON", "suggest_chord", 200);
    EXPECT(cut.code == "tool.arguments_truncated");
    EXPECT(cut.kind == FailureKind::LimitExceeded);
    EXPECT(cut.message.find("output limit") != std::string::npos);
    EXPECT(cut.message.find("suggest_chord") != std::string::npos);
    EXPECT(!cut.retryable);
    const auto ctx = rule(StopReason::ContextWindowExceeded, "model_context_window_exceeded", "stream.malformed", "tool input is not a JSON object", "", 0);
    EXPECT(ctx.code == "tool.arguments_truncated");
    // SC-002: any other stop keeps the caller's malformed code and message byte for byte
    const auto normal = rule(StopReason::EndTurn, "stop", "response.malformed", "tool call arguments are not valid JSON", "suggest_chord", 200);
    EXPECT(normal.code == "response.malformed" && normal.kind == FailureKind::MalformedResponse);
    EXPECT(normal.message == "tool call arguments are not valid JSON" && normal.httpStatus == 200);
    const auto none = rule(StopReason::None, "", "stream.malformed", "tool input is not a JSON object", "x", 0);
    EXPECT(none.code == "stream.malformed" && none.message == "tool input is not a JSON object");
    return g_fail - before;
}

// Fixed stream bytes: one tool_use block whose input is cut at `stop`.
StructuredResponse streamWith(const std::string& stop, bool complete, const std::string& input) {
    MessageStreamAccumulator acc;
    std::vector<std::string> data = {
        R"({"type":"message_start","message":{"id":"msg_1","model":"m","usage":{"input_tokens":10,"output_tokens":1}}})",
        R"({"type":"content_block_start","index":0,"content_block":{"type":"tool_use","id":"toolu_1","name":"suggest_chord","input":{}}})",
        Json(Json::object()).dump(),  // replaced below
        R"({"type":"content_block_stop","index":0})",
    };
    Json delta = Json::object();
    delta["type"] = "content_block_delta";
    delta["index"] = 0;
    Json d = Json::object();
    d["type"] = "input_json_delta";
    d["partial_json"] = input;
    delta["delta"] = d;
    data[2] = delta.dump();
    if (complete) {
        data.push_back(R"({"type":"message_delta","delta":{"stop_reason":")" + stop + R"("},"usage":{"output_tokens":64}})");
        data.push_back(R"({"type":"message_stop"})");
    }
    for (const auto& s : data) acc.onEvent({"", s});
    return acc.result();
}

// A provider that records every request (no network).
class Recording : public ModelProvider {
public:
    explicit Recording(std::vector<StructuredResponse> script) : script_(std::move(script)) {}
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& req) override {
        requests.push_back(req);
        if (script_.empty()) return endTurn("done", 1);
        auto r = script_.front();
        script_.erase(script_.begin());
        return r;
    }
    static StructuredResponse endTurn(const std::string& text, long long out) {
        StructuredResponse r;
        r.ok = true;
        r.text = text;
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {10, out, 0, 0, true};
        return r;
    }
    static StructuredResponse toolUse(const std::string& id, long long out, bool reported = true) {
        StructuredResponse r;
        r.ok = true;
        r.toolCalls = {{id, "get_key", parse("{}")}};
        r.stopReason = StopReason::ToolUse;
        r.stopReasonRaw = "tool_use";
        r.usage = {10, out, 0, 0, reported};
        return r;
    }
    std::vector<StructuredRequest> requests;

private:
    std::vector<StructuredResponse> script_;
};

std::vector<ClientTool> tools(int& ran) {
    ClientTool key;
    key.definition = {"get_key", "Current key of the song", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
    key.handler = [&ran](const Json&) {
        ++ran;
        return ToolOutcome{true, "C minor"};
    };
    return {key};
}
StructuredRequest base() {
    StructuredRequest r;
    r.system = "You help with harmony.";
    r.turns = {{"user", "What key is the song in?"}};
    r.maxTokens = 512;
    return r;
}
}  // namespace

MG_TEST_MAIN(toolloop_truncated_code_check) {
    // 1. the shared rule (FR-001, FR-002)
    EXPECT(checkRule(toolArgumentsFailure) == 0);

    // 2. the streamed route (US1 scenario 2; edge: incomplete stream keeps the old code)
    const auto cut = streamWith("max_tokens", true, R"({"bar":)");
    EXPECT(!cut.ok && cut.failure.code == "tool.arguments_truncated" && cut.failure.kind == FailureKind::LimitExceeded);
    EXPECT(cut.usage.outputTokens == 64);  // spent tokens stay visible
    const auto ctxCut = streamWith("model_context_window_exceeded", true, R"({"bar":)");
    EXPECT(ctxCut.failure.code == "tool.arguments_truncated");
    const auto bad = streamWith("tool_use", true, R"({"bar":)");
    EXPECT(!bad.ok && bad.failure.code == "stream.malformed" && bad.failure.message == "tool input is not a JSON object");
    const auto early = streamWith("", false, R"({"bar":)");
    EXPECT(!early.ok && early.failure.code == "stream.malformed");
    const auto fine = streamWith("tool_use", true, R"({"bar":1})");
    EXPECT(fine.ok && fine.toolCalls.size() == 1);

    // 3. the loop: a limit stop with tool calls (US1 scenario 3, edge: arguments that still parse)
    {
        int ran = 0;
        auto atLimit = Recording::toolUse("toolu_1", 512);
        atLimit.stopReason = StopReason::MaxTokens;
        atLimit.stopReasonRaw = "max_tokens";
        Recording p({atLimit});
        const auto r = runToolLoop(p, base(), tools(ran));
        EXPECT(!r.ok && r.failure.code == "tool.arguments_truncated");
        EXPECT(ran == 0 && p.requests.size() == 1);
    }
    {  // US1 scenario 5: a limit stop without tool calls keeps tool.truncated
        int ran = 0;
        auto atLimit = Recording::endTurn("partial", 512);
        atLimit.stopReason = StopReason::MaxTokens;
        atLimit.stopReasonRaw = "max_tokens";
        Recording p({atLimit});
        const auto r = runToolLoop(p, base(), tools(ran));
        EXPECT(!r.ok && r.failure.code == "tool.truncated");
    }
    {  // a provider failure from the rule passes through the loop unchanged, nothing resent (FR-005b)
        int ran = 0;
        StructuredResponse f;
        f.failure = toolArgumentsFailure(StopReason::MaxTokens, "length", "response.malformed", "x", "get_key", 200);
        Recording p({f});
        const auto r = runToolLoop(p, base(), tools(ran));
        EXPECT(!r.ok && r.failure.code == "tool.arguments_truncated" && r.providerCalls == 1 && p.requests.size() == 1);
    }

    // 4. the output budget (US2)
    {  // scenario 4: no budget -> every request offers every tool, own limit kept
        int ran = 0;
        Recording p({Recording::toolUse("toolu_1", 400), Recording::endTurn("C minor", 5)});
        const auto r = runToolLoop(p, base(), tools(ran));
        EXPECT(r.ok && !r.toolsWithheld && p.requests.size() == 2);
        EXPECT(p.requests[1].tools.size() == 1 && p.requests[1].maxTokens == 512);
    }
    {  // scenario 1: left 1000-900 = 100 < 200 -> no tools, limit capped, one event
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 1000;
        o.minToolCallTokens = 200;
        Recording p({Recording::toolUse("toolu_1", 900), Recording::endTurn("C minor", 50)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(r.ok && r.toolsWithheld && p.requests.size() == 2);
        EXPECT(p.requests[0].tools.size() == 1 && p.requests[0].maxTokens == 512);  // scenario 2: room left
        EXPECT(p.requests[1].tools.empty() && p.requests[1].maxTokens == 100);
        int withheld = 0;
        for (const auto& e : r.log)
            if (e.note.rfind("tools withheld", 0) == 0) ++withheld;
        EXPECT(withheld == 1);
    }
    {  // a tool call in reply to a request without tools is refused as not offered
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 1000;
        o.minToolCallTokens = 200;
        Recording p({Recording::toolUse("toolu_1", 900), Recording::toolUse("toolu_2", 10)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(!r.ok && r.failure.code == "tool.unknown" && ran == 1);
    }
    {  // scenario 3: a used-up budget stops before the provider is called
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 500;
        o.minToolCallTokens = 100;
        Recording p({Recording::toolUse("toolu_1", 500)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(!r.ok && r.failure.code == "tool.budget_exhausted" && r.failure.kind == FailureKind::LimitExceeded);
        EXPECT(p.requests.size() == 1 && r.providerCalls == 1);
    }
    {  // scenario 5: unreported usage withholds tools from then on
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 10000;
        o.minToolCallTokens = 100;
        Recording p({Recording::toolUse("toolu_1", 10, false), Recording::endTurn("C minor", 5)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(r.ok && r.toolsWithheld && p.requests.size() == 2 && p.requests[1].tools.empty());
    }
    {  // MG-4554: with withholdOnUnreportedUsage off (the role path) unreported usage keeps the tools; the minimum still holds
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 10000;
        o.minToolCallTokens = 100;
        o.withholdOnUnreportedUsage = false;
        Recording p({Recording::toolUse("toolu_1", 10, false), Recording::endTurn("C minor", 5)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(r.ok && !r.toolsWithheld && p.requests.size() == 2 && p.requests[1].tools.size() == 1);
        ToolLoopOptions low = o;
        low.outputBudgetTokens = 150;  // after a reported 60: left 90 < 100, so the second request goes without tools
        Recording q({Recording::toolUse("toolu_1", 60), Recording::endTurn("C minor", 5)});
        const auto r2 = runToolLoop(q, base(), tools(ran), low);
        EXPECT(r2.ok && r2.toolsWithheld && q.requests.size() == 2 && q.requests[1].tools.empty() && q.requests[1].maxTokens == 90);
    }
    {  // edge: minimum 0 never withholds
        int ran = 0;
        ToolLoopOptions o;
        o.outputBudgetTokens = 1000;
        Recording p({Recording::toolUse("toolu_1", 999), Recording::endTurn("C minor", 1)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(r.ok && !r.toolsWithheld && p.requests[1].tools.size() == 1 && p.requests[1].maxTokens == 1);
    }
    {  // edge: the final turn without tools (MG-1101) stops on a used-up budget, outcome "not sent"
        int ran = 0;
        ToolLoopOptions o;
        o.maxIterations = 1;
        o.finalTurnWithoutTools = true;
        o.outputBudgetTokens = 300;
        Recording p({Recording::toolUse("toolu_1", 300)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(!r.ok && r.failure.code == "tool.budget_exhausted" && r.finalTurn == FinalTurn::NotSent && p.requests.size() == 1);
    }
    {  // the final turn's output limit is capped to the budget left
        int ran = 0;
        ToolLoopOptions o;
        o.maxIterations = 1;
        o.finalTurnWithoutTools = true;
        o.outputBudgetTokens = 400;
        Recording p({Recording::toolUse("toolu_1", 300), Recording::endTurn("C minor", 5)});
        const auto r = runToolLoop(p, base(), tools(ran), o);
        EXPECT(r.ok && p.requests.size() == 2 && p.requests[1].maxTokens == 100 && p.requests[1].tools.empty());
    }

    // 5. records file the new code as truncated (US3, FR-008)
    {
        orch::WindowReport w;
        w.provider = true;
        w.errorCode = "tool.arguments_truncated";
        w.attempts.push_back({});
        w.attempts.back().failureCode = "tool.arguments_truncated";
        w.attempts.back().failureKind = FailureKind::LimitExceeded;
        EXPECT(orch::windowClass(w) == "truncated");
    }

    // 6. planted: the shared rule reverted to the malformed code must be caught (SC-005)
    const Rule reverted = [](StopReason, const std::string&, const std::string& code, const std::string& msg, const std::string&, int status) {
        return makeFailure(FailureKind::MalformedResponse, code, msg, status);
    };
    const int saved = g_fail;
    g_quiet = true;
    const int caught = checkRule(reverted);
    g_quiet = false;
    g_fail = saved;  // the planted failures are expected; they do not fail the real run
    EXPECT(caught > 0);
    std::printf("planted classifier revert: %s (%d expectations failed)\n", caught > 0 ? "caught" : "NOT caught", caught);

    if (g_fail) return 1;
    std::printf("toolloop_truncated_code_check: OK\n");
    return 0;
}
