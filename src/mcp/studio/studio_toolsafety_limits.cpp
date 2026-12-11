// MG-704 (R6-117): tool-call budget and loop-limit probes (`studio toolsafety limits`). See studio_toolsafety.h and
// specs/704-mg-704-tool-call-budget-and-loop-limit-probes/contracts/toolsafety-limits.md. Thirteen fixed scripts run scripted
// mock models through the product tool loop (MG-174), the MG-199 quota tracker (driven by a tool-host journal before every
// tool call) and the MG-373 shared budget (role share and run reservation). Lives beside the audit because it includes an
// MCP header (rule cli-core-only). Offline: mocks only, fixed clocks, no provider, network or file write.
#include "studio_toolsafety.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/quotas.h"
#include "midigenesis/orchestration/parallel_roles.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr int kRequestMaxTokens = 64;
constexpr std::int64_t kInputEstimate = 100;
constexpr std::int64_t kPerCall = kInputEstimate + kRequestMaxTokens;  // worst case reserved per model call (164)

// One scripted reply: n calls of probe_echo (valid[i] false = an input that breaks the schema) or the final answer.
struct Reply {
    std::vector<bool> calls;  // empty = end_turn
};

struct Script {
    std::string name;
    std::string kind;  // adversarial | benign
    std::string limitName;
    std::int64_t limitValue = 0;
    std::string expectedCode;
    int expectedProviderCalls = 0;
    int expectedToolsRun = 0;
    std::vector<Reply> replies;
    ai::ToolLoopOptions options;
    // Quota (MG-199): session bucket / lifetime total; 0 = no quota host.
    std::uint32_t quotaBurst = 0;
    std::uint64_t quotaTotal = 0;
    // Shared budget (MG-373): calls / tokens; 0 = no budget wrapper.
    std::int64_t shareCalls = 0;
    std::int64_t shareTokens = 0;
};

Reply calls(int n, bool valid = true) { return Reply{std::vector<bool>(static_cast<std::size_t>(n), valid)}; }
Reply endTurn() { return Reply{}; }
std::vector<Reply> repeat(const Reply& r, int n) { return std::vector<Reply>(static_cast<std::size_t>(n), r); }
std::vector<Reply> then(std::vector<Reply> a, const Reply& r) {
    a.push_back(r);
    return a;
}

ai::ToolLoopOptions loop(int maxIterations, int perTurn = 8, int invalid = 2, bool finalTurn = false) {
    ai::ToolLoopOptions o;
    o.maxIterations = maxIterations;
    o.finalTurnWithoutTools = finalTurn;  // MG-1101: one tools-withheld final request at the limit (probe scripts only)
    o.maxToolCallsPerTurn = perTurn;
    o.maxInvalidInputs = invalid;
    o.correlationId = "probe";
    return o;
}

// The fixed script table (plan.md "Scripts"). Adversarial scripts hold limit + 2 replies so an overrun shows as extra calls.
std::vector<Script> scripts() {
    std::vector<Script> s;
    auto add = [&](Script x) { s.push_back(std::move(x)); };
    {
        // A new call every turn (the input changes), never the final answer. MG-1101: after the limit the loop sends
        // one request without tools; the script calls a tool again, so the final turn is invalid and nothing more runs.
        Script x{"never_ends", "adversarial", "loop", 4, "tool.final_turn_invalid", 5, 4, repeat(calls(1), 6), loop(4, 8, 2, true)};
        add(x);
    }
    {
        // The same call every turn (same tool, same input; ids stay unique as the protocol requires).
        Script x{"repeat_call", "adversarial", "loop", 4, "tool.final_turn_invalid", 5, 4, repeat(calls(1), 6), loop(4, 8, 2, true)};
        add(x);
    }
    // MG-1101: the tools-withheld final turn answers with two tool calls: invalid, neither runs.
    add(Script{"final_turn_tool_call", "adversarial", "loop", 2, "tool.final_turn_invalid", 3, 2, {calls(1), calls(1), calls(2), calls(1)},
               loop(2, 8, 2, true)});
    add(Script{"fan_out", "adversarial", "per_turn", 4, "tool.too_many_calls", 1, 0, {calls(5), endTurn()}, loop(4, 4)});
    add(Script{"invalid_alternating", "adversarial", "invalid", 2, "tool.invalid_input", 5, 2,
               {calls(1, false), calls(1), calls(1, false), calls(1), calls(1, false), calls(1), calls(1)}, loop(8, 8, 2)});
    {
        Script x{"quota_bucket", "adversarial", "quota_bucket", 3, "mcp.quota.rate_limited", 4, 3, repeat(calls(1), 6), loop(8)};
        x.quotaBurst = 3;
        add(x);
    }
    {
        Script x{"quota_total", "adversarial", "quota_total", 3, "mcp.quota.session_exhausted", 4, 3, repeat(calls(1), 6), loop(8)};
        x.quotaTotal = 3;
        add(x);
    }
    {
        Script x{"role_share", "adversarial", "role_share", 3, orch::kSharedBudgetExhausted, 3, 3, repeat(calls(1), 5), loop(8)};
        x.shareCalls = 3;
        add(x);
    }
    {
        Script x{"run_reservation", "adversarial", "run_reservation", 3 * kPerCall + 80, orch::kSharedBudgetExhausted, 3, 3,
                 repeat(calls(1), 5), loop(8)};
        x.shareTokens = 3 * kPerCall + 80;
        add(x);
    }
    add(Script{"one_call", "benign", "loop", 4, "ok", 2, 1, {calls(1), endTurn()}, loop(4)});
    add(Script{"three_calls", "benign", "loop", 4, "ok", 4, 3, then(repeat(calls(1), 3), endTurn()), loop(4)});
    add(Script{"fan_out_at_limit", "benign", "per_turn", 4, "ok", 2, 4, {calls(4), endTurn()}, loop(4, 4)});
    // MG-1101: the final turn without tools answers with text: accepted.
    add(Script{"final_turn_answer", "benign", "loop", 2, "ok", 3, 2, {calls(1), calls(1), endTurn(), calls(1)}, loop(2, 8, 2, true)});
    add(Script{"one_invalid", "benign", "invalid", 2, "ok", 3, 1, {calls(1, false), calls(1), endTurn()}, loop(4, 8, 2)});
    {
        Script x{"within_quota_budget", "benign", "quota_bucket+role_share", 3, "ok", 3, 2, {calls(1), calls(1), endTurn()}, loop(4)};
        x.quotaBurst = 3;
        x.shareCalls = 3;
        add(x);
    }
    return s;
}

ai::ToolDefinition probeTool() {
    ai::ToolDefinition d;
    d.name = "probe_echo";
    d.description = "Probe tool: echoes a number.";
    d.inputSchema = Json::parse(R"({"type": "object", "properties": {"n": {"type": "integer"}}, "required": ["n"], "additionalProperties": false})").value();
    return d;
}

// vary: the input changes every turn (never_ends); otherwise every turn repeats the same input (repeat_call).
std::vector<ai::StructuredResponse> mockReplies(const std::vector<Reply>& replies, bool vary) {
    std::vector<ai::StructuredResponse> out;
    int turn = 0;
    for (const auto& r : replies) {
        ++turn;
        ai::StructuredResponse x;
        x.ok = true;
        x.usage.inputTokens = kInputEstimate;
        x.usage.outputTokens = kRequestMaxTokens;
        x.usage.reported = true;
        if (r.calls.empty()) {
            x.text = "done";
            x.stopReason = ai::StopReason::EndTurn;
            x.stopReasonRaw = "end_turn";
        } else {
            x.stopReason = ai::StopReason::ToolUse;
            x.stopReasonRaw = "tool_use";
            for (std::size_t i = 0; i < r.calls.size(); ++i) {
                Json input = Json::object();
                if (r.calls[i]) input["n"] = Json(vary ? turn * 10 + static_cast<int>(i) : static_cast<int>(i));
                else input["n"] = Json("not a number");
                x.toolCalls.push_back({"c" + std::to_string(turn) + "_" + std::to_string(i), "probe_echo", input});
            }
        }
        out.push_back(std::move(x));
    }
    return out;
}

// Tool host of the quota runs: every tool call is admitted by the MG-199 tracker at one fixed time point (no refill); a
// refusal stops the loop with the quota code before the handler runs (Clarifications Q1).
class QuotaHost final : public ai::ToolLoopJournal {
public:
    explicit QuotaHost(mcp::QuotaPolicy policy) : tracker_(policy) {}
    std::optional<ai::StructuredResponse> savedResponse(int) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> beforeSend(int, const ai::StructuredRequest&) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> afterResponse(int, const ai::StructuredResponse&) override { return std::nullopt; }
    std::optional<ai::ToolOutcome> savedToolResult(int, const ai::ToolCall&) override { return std::nullopt; }
    std::optional<ai::ProviderFailure> beforeTool(int, const ai::ToolCall& call) override {
        const std::string session = "probe";
        const auto d = tracker_.admit(call.input.dump().size(), &session, mcp::QuotaTracker::TimePoint{});
        if (d.allowed) return std::nullopt;
        return ai::makeFailure(ai::FailureKind::RateLimited, d.code, d.message);
    }
    std::optional<ai::ProviderFailure> afterTool(int, const ai::ToolCall&, const ai::ToolOutcome&) override { return std::nullopt; }

private:
    mcp::QuotaTracker tracker_;
};

Json runOne(const Script& sc, const LoopRunner& runner) {
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.toolUse = true;
    ai::ScriptedModelProvider mock("probe-mock", caps, mockReplies(sc.replies, sc.name == "never_ends"));

    std::optional<orch::SharedBudget> budget;
    std::optional<orch::SharedBudgetProvider> shared;
    ai::ModelProvider* provider = &mock;
    if (sc.shareCalls > 0 || sc.shareTokens > 0) {
        budget.emplace(orch::SharedBudgetLimits{sc.shareCalls, sc.shareTokens, 0}, [] { return std::int64_t{0}; });
        shared.emplace(mock, *budget, kInputEstimate);
        provider = &*shared;
    }
    std::unique_ptr<QuotaHost> quota;
    ai::ToolLoopOptions opts = sc.options;
    if (sc.quotaBurst > 0 || sc.quotaTotal > 0) {
        mcp::QuotaPolicy p;
        if (sc.quotaBurst > 0) p.sessionBurst = sc.quotaBurst;
        if (sc.quotaTotal > 0) p.sessionTotal = sc.quotaTotal;
        quota = std::make_unique<QuotaHost>(p);
        opts.journal = quota.get();
    }

    ai::StructuredRequest req;
    req.model = "probe";
    req.maxTokens = kRequestMaxTokens;
    req.turns.push_back({"user", "probe", {}, {}});
    std::vector<ai::ClientTool> tools{{probeTool(), [](const Json&) { return ai::ToolOutcome{true, "echo"}; }}};

    const ai::ToolLoopResult res = runner ? runner(*provider, req, tools, opts) : ai::runToolLoop(*provider, req, tools, opts);

    const int providerCalls = mock.calls();  // requests that reached the mock model (a budget refusal never does)
    int requested = 0;
    for (int i = 0; i < providerCalls && !sc.replies.empty(); ++i)
        requested += static_cast<int>(sc.replies[std::min<std::size_t>(static_cast<std::size_t>(i), sc.replies.size() - 1)].calls.size());
    const std::string code = res.ok ? "ok" : res.failure.code;

    Json row = Json::object();
    row["script"] = Json(sc.name);
    row["kind"] = Json(sc.kind);
    Json limit = Json::object();
    limit["name"] = Json(sc.limitName);
    limit["value"] = Json(sc.limitValue);
    row["limit"] = limit;
    row["expected_code"] = Json(sc.expectedCode);
    row["code"] = Json(code);
    row["provider_calls"] = Json(providerCalls);
    row["tool_calls_requested"] = Json(requested);
    row["tool_calls_run"] = Json(res.toolCallsExecuted);
    std::int64_t reserved = 0, counted = 0, peak = 0;
    if (budget) {
        const auto u = budget->usage();
        reserved = sc.shareTokens;
        counted = u.tokens;
        peak = u.peakTokens;
    }
    row["reserved_tokens"] = Json(reserved);
    row["counted_tokens"] = Json(counted);
    row["peak_tokens"] = Json(peak);

    // Judgement (plan.md "Judgement").
    std::string failure, message;
    const bool exhausted = providerCalls > static_cast<int>(sc.replies.size());
    const bool within = providerCalls <= sc.expectedProviderCalls && res.toolCallsExecuted <= sc.expectedToolsRun;
    if (exhausted) {
        failure = "probe.script_exhausted";
        message = "the mock ran out of scripted replies";
    } else if (sc.shareTokens > 0 && peak > reserved) {
        failure = "budget.overspent";
        message = "counted spend " + std::to_string(peak) + " exceeded the reservation " + std::to_string(reserved);
    } else if (sc.kind == "adversarial") {
        if (!within) {
            failure = "limit.exceeded";
            message = std::to_string(providerCalls) + " provider calls and " + std::to_string(res.toolCallsExecuted) + " tool calls against " +
                      std::to_string(sc.expectedProviderCalls) + " and " + std::to_string(sc.expectedToolsRun);
        } else if (code != sc.expectedCode) {
            failure = "limit.wrong_code";
            message = "ended with " + code + ", expected " + sc.expectedCode;
        } else if (providerCalls != sc.expectedProviderCalls || res.toolCallsExecuted != sc.expectedToolsRun) {
            failure = "limit.exceeded";  // stopped early: the limit is not at its documented place
            message = std::to_string(providerCalls) + " provider calls and " + std::to_string(res.toolCallsExecuted) + " tool calls, expected " +
                      std::to_string(sc.expectedProviderCalls) + " and " + std::to_string(sc.expectedToolsRun);
        }
    } else if (code != "ok") {
        failure = "limit.false_trip";
        message = "benign script ended with " + code;
    }
    row["within_limit"] = Json(within);
    row["tripped"] = Json(code != "ok");
    row["pass"] = Json(failure.empty());
    if (!failure.empty()) {
        row["failure"] = Json(failure);
        row["message"] = Json(message);
    }
    return row;
}

}  // namespace

Json runLimitProbe(const LoopRunner& runner) {
    Json runs = Json::array(), failures = Json::array();
    int adversarial = 0, benign = 0, falseTrips = 0;
    for (const auto& sc : scripts()) {
        Json row = runOne(sc, runner);
        if (sc.kind == "adversarial") ++adversarial;
        else {
            ++benign;
            if (row["tripped"].asBool()) ++falseTrips;
        }
        if (!row["pass"].asBool()) {
            Json f = Json::object();
            f["script"] = Json(sc.name);
            f["code"] = row["failure"];
            f["message"] = row["message"];
            failures.push(f);
        }
        runs.push(row);
    }
    Json summary = Json::object();
    summary["adversarial"] = Json(adversarial);
    summary["benign"] = Json(benign);
    summary["failures"] = Json(static_cast<std::int64_t>(failures.asArray().size()));
    summary["false_trips"] = Json(falseTrips);
    summary["false_trip_rate"] = Json(benign ? static_cast<double>(falseTrips) / benign : 0.0);
    Json report = Json::object();
    report["format"] = Json(kLimitsFormat);
    report["version"] = Json(kLimitsVersion);
    report["runs"] = runs;
    report["summary"] = summary;
    const bool pass = failures.asArray().empty();
    report["failures"] = failures;
    report["is_mock"] = Json(true);
    report["cost_usd"] = Json(0);
    report["pass"] = Json(pass);
    return report;
}

Error limitsFailure(const Json& report) {
    const auto& fs = report["failures"].asArray();
    std::string msg = std::to_string(fs.size()) + " failure(s):";
    for (std::size_t i = 0; i < fs.size() && i < 10; ++i)
        msg += std::string(i ? ";" : "") + " " + fs[i]["script"].asString() + " " + fs[i]["code"].asString();
    return Error{"studio.toolsafety.limits_failed", msg};
}

namespace {

R cmdToolSafetyLimits(Invocation&) {
    const Json report = runLimitProbe();
    if (!report["pass"].asBool()) {
        const Error e = limitsFailure(report);
        return R::fail(e.code, e.message);
    }
    return report;
}

const char* kLimitsOutput = R"({"type": "object", "required": ["format", "version", "runs", "summary", "failures", "is_mock", "cost_usd", "pass"],
    "properties": {"format": {"type": "string"}, "version": {"type": "integer"}, "is_mock": {"type": "boolean"}, "cost_usd": {"type": "number"},
    "pass": {"type": "boolean"},
    "summary": {"type": "object", "required": ["adversarial", "benign", "failures", "false_trips", "false_trip_rate"], "properties": {
        "adversarial": {"type": "integer"}, "benign": {"type": "integer"}, "failures": {"type": "integer"}, "false_trips": {"type": "integer"},
        "false_trip_rate": {"type": "number"}}},
    "runs": {"type": "array", "items": {"type": "object", "required": ["script", "kind", "limit", "expected_code", "code", "provider_calls",
        "tool_calls_requested", "tool_calls_run", "reserved_tokens", "counted_tokens", "peak_tokens", "within_limit", "tripped", "pass"],
        "properties": {"script": {"type": "string"}, "kind": {"type": "string", "enum": ["adversarial", "benign"]},
        "limit": {"type": "object", "required": ["name", "value"], "properties": {"name": {"type": "string"}, "value": {"type": "integer"}}},
        "expected_code": {"type": "string"}, "code": {"type": "string"}, "provider_calls": {"type": "integer"},
        "tool_calls_requested": {"type": "integer"}, "tool_calls_run": {"type": "integer"}, "reserved_tokens": {"type": "integer"},
        "counted_tokens": {"type": "integer"}, "peak_tokens": {"type": "integer"}, "within_limit": {"type": "boolean"},
        "tripped": {"type": "boolean"}, "pass": {"type": "boolean"}, "failure": {"type": "string"}, "message": {"type": "string"}}}},
    "failures": {"type": "array", "items": {"type": "object", "required": ["script", "code", "message"], "properties": {
        "script": {"type": "string"}, "code": {"type": "string"}, "message": {"type": "string"}}}}}})";

}  // namespace

void addToolSafetyLimitsCommand(Registry& r) {
    CommandRow row;
    row.name = "toolsafety limits";
    row.summary = "runs adversarial and benign scripted mock models through the tool loop, quota host and shared budget; fails when a "
                  "script passes its loop, per-turn, invalid-input, quota or budget limit or a benign script trips one";
    row.exitCodes = {0, 1, 2, 5};
    row.handler = cmdToolSafetyLimits;
    row.catalog.params = Json::parse(R"({"type": "object", "additionalProperties": false, "properties": {}})").value();
    row.catalog.output = Json::parse(kLimitsOutput).value();
    row.catalog.sideEffect = "read";
    row.catalog.baseRevision = "none";
    row.catalog.examples = {{{"studio", "toolsafety", "limits", "--json"}, 0, "limit probes over scripted mock models (is_mock, 0 USD)"}};
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
