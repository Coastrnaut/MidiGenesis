// MG-1101 final turn without tools at the tool-loop limit (Qt-free). Scripted mock providers only; nothing is sent
// anywhere. Cases:
//   answered    always-tool script, limit 4: 5 sends, the 5th with 0 tools and the same model/system/schema/maxTokens;
//               a text reply is accepted with limitReached and finalTurn Answered; an early answer sends no final turn;
//               limit 1; the option off still ends with tool.loop_limit after N sends (finalTurn NotSent)
//   invalid     final reply as tool call, max tokens, schema-invalid text, refusal, provider failure: invalid with the
//               reason (or the provider code), no tool run, exactly N+1 sends; the finished turns and tool results
//               stay in the result for inspection
//   journal     beforeSend refusing iteration N+1 (reserve shortfall stub): N sends, Refused, failure = that code; an
//               accepting journal records the dispatch before the send
//   resume      journal holding dispatch N+1 without an answer: 0 sends, stops with the journal's uncertain code; a
//               journal holding answer N+1: replayed, 0 sends
//   ceiling     MG-1363 (backlog.cap_0077.ac01_ceiling_verdict): the loop runs under the budget layer, with a call
//               counter at the transport below every provider layer. Authorized final turn: limit + 1 calls by the
//               counter, a text-only answer, within the role's reservation (MG-678 precheck); not authorized: limit
//               calls and the declared stop; a tool asked on the final turn: invalid, no tool runs; a plan over the
//               role's share: refused, 0 calls. The verdict names a hidden call and a reservation too small.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/ceiling_verdict.h"
#include "midigenesis/ai/toolloop.h"

namespace {

using namespace mg;
using namespace mg::ai;
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}

// Always answers with one tool call while tools are offered; without tools it answers `finalReply`.
class ScriptProvider : public ModelProvider {
public:
    std::function<StructuredResponse(const StructuredRequest&, int)> finalReply;
    bool answerEarlyAt = false;
    int earlyAt = 0;
    std::vector<StructuredRequest> sent;
    std::string name() const override { return "scripted-final-turn-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.toolUse = true;
        c.structuredOutput = true;
        return c;
    }
    void cancel() override {}
    StructuredResponse send(const StructuredRequest& r) override {
        sent.push_back(r);
        const int n = static_cast<int>(sent.size());
        StructuredResponse out;
        out.ok = true;
        out.isMock = true;
        out.model = r.model;
        out.usage.reported = true;
        out.usage.inputTokens = 10;
        out.usage.outputTokens = 5;
        if (r.tools.empty() && finalReply) return finalReply(r, n);
        if (answerEarlyAt && n == earlyAt) {
            out.stopReason = StopReason::EndTurn;
            out.stopReasonRaw = "end_turn";
            out.text = "{\"answer\":\"early\"}";
            return out;
        }
        out.stopReason = StopReason::ToolUse;
        out.stopReasonRaw = "tool_use";
        out.toolCalls = {ToolCall{"call-" + std::to_string(n), "probe_tool", Json::object()}};
        return out;
    }
};

StructuredResponse textReply(const std::string& text, StopReason sr = StopReason::EndTurn, const std::string& raw = "end_turn") {
    StructuredResponse out;
    out.ok = true;
    out.isMock = true;
    out.stopReason = sr;
    out.stopReasonRaw = raw;
    out.text = text;
    out.usage.reported = true;
    return out;
}

Json answerSchema() {
    auto j = Json::parse(R"({"type":"object","properties":{"answer":{"type":"string"}},"required":["answer"],"additionalProperties":false})");
    return j.value();
}

StructuredRequest baseRequest() {
    StructuredRequest r;
    r.model = "mock-model";
    r.system = "mock system text";
    r.maxTokens = 777;
    r.outputSchema = answerSchema();
    r.turns = {ChatTurn{"user", "do the task", {}, {}}};
    return r;
}

int g_toolRuns = 0;
std::vector<ClientTool> tools() {
    ClientTool t;
    t.definition.name = "probe_tool";
    t.definition.description = "a probe tool";
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
    t.handler = [](const Json&) {
        ++g_toolRuns;
        return ToolOutcome{true, "probe result"};
    };
    return {t};
}

ToolLoopOptions opts(int limit, bool on, ToolLoopJournal* j = nullptr) {
    ToolLoopOptions o;
    o.maxIterations = limit;
    o.finalTurnWithoutTools = on;
    o.journal = j;
    return o;
}

void answeredCase() {
    ScriptProvider p;
    p.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"final\"}"); };
    const auto r = runToolLoop(p, baseRequest(), tools(), opts(4, true));
    expect(p.sent.size() == 5, "limit 4: 5 sends");
    expect(r.ok && r.limitReached && r.finalTurn == FinalTurn::Answered, "final text accepted");
    expect(r.text == "{\"answer\":\"final\"}", "final text returned");
    expect(r.providerCalls == 5 && r.iterations == 5, "counts");
    if (p.sent.size() == 5) {
        const auto& f = p.sent[4];
        const auto& last = p.sent[3];
        expect(f.tools.empty() && !last.tools.empty(), "final request has 0 tools");
        expect(f.model == last.model && f.system == last.system && f.maxTokens == last.maxTokens, "same model/system/maxTokens");
        expect(f.outputSchema && last.outputSchema && f.outputSchema->dump() == last.outputSchema->dump(), "same schema");
        expect(f.turns.size() == last.turns.size() + 2, "the whole conversation plus the last tool results, nothing else");
        expect(f.turns.back().role == "user" && !f.turns.back().toolResults.empty() && f.turns.back().text.empty(), "no added prompt text");
    }
    // Early answer: no final turn.
    ScriptProvider e;
    e.answerEarlyAt = true;
    e.earlyAt = 2;
    e.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"never\"}"); };
    const auto re = runToolLoop(e, baseRequest(), tools(), opts(4, true));
    expect(re.ok && !re.limitReached && re.finalTurn == FinalTurn::None && e.sent.size() == 2, "early answer: no final turn");
    // Limit 1.
    ScriptProvider one;
    one.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"one\"}"); };
    const auto r1 = runToolLoop(one, baseRequest(), tools(), opts(1, true));
    expect(r1.ok && one.sent.size() == 2 && r1.finalTurn == FinalTurn::Answered, "limit 1: 2 sends, answered");
    // Option off: unchanged (tool.loop_limit after N sends, nothing without tools).
    ScriptProvider off;
    off.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"never\"}"); };
    const auto ro = runToolLoop(off, baseRequest(), tools(), opts(4, false));
    expect(!ro.ok && ro.failure.code == "tool.loop_limit" && off.sent.size() == 4, "option off: tool.loop_limit after 4");
    expect(ro.limitReached && ro.finalTurn == FinalTurn::NotSent, "option off: NotSent");
    for (const auto& s : off.sent) expect(!s.tools.empty(), "option off: every request offers the tools");
}

// The work of the 3 finished tool turns is still in a refused result: the task turn, then per turn the call and its result.
void expectFinishedWork(const ToolLoopResult& r, const std::string& n) {
    expect(r.log.size() == 3 && r.transcript.size() == 7, n + ": three finished tool turns kept");
    if (r.log.size() != 3 || r.transcript.size() != 7) return;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& results = r.transcript[2 + 2 * i].toolResults;
        expect(r.log[i].executed && !r.log[i].isError, n + ": tool run " + std::to_string(i + 1) + " listed");
        expect(results.size() == 1 && results[0].content == "probe result", n + ": tool result " + std::to_string(i + 1) + " readable");
    }
}

void invalidCase() {
    struct C {
        const char* name;
        std::function<StructuredResponse(const StructuredRequest&, int)> reply;
        std::string reason;
    };
    const std::vector<C> cases = {
        {"tool_call",
         [](const StructuredRequest&, int n) {
             auto r = textReply("", StopReason::ToolUse, "tool_use");
             r.toolCalls = {ToolCall{"call-final-" + std::to_string(n), "probe_tool", Json::object()}};
             return r;
         },
         "tool_call"},
        {"max_tokens", [](const StructuredRequest&, int) { return textReply("{\"answer\":\"cut", StopReason::MaxTokens, "max_tokens"); }, "truncated"},
        {"schema", [](const StructuredRequest&, int) { return textReply("not json at all"); }, "malformed"},
        {"refusal", [](const StructuredRequest&, int) { return textReply("", StopReason::Refusal, "refusal"); }, "refusal"},
        {"provider_failure",
         [](const StructuredRequest&, int) {
             StructuredResponse r;
             r.failure = makeFailure(FailureKind::Overloaded, "http.529", "mock overloaded");
             return r;
         },
         "http.529"},
    };
    for (const auto& c : cases) {
        ScriptProvider p;
        p.finalReply = c.reply;
        g_toolRuns = 0;
        const auto r = runToolLoop(p, baseRequest(), tools(), opts(3, true));
        const std::string n = c.name;
        expect(!r.ok && r.limitReached && r.finalTurn == FinalTurn::Invalid, n + ": invalid");
        expect(r.finalTurnReason == c.reason, n + ": reason " + r.finalTurnReason);
        const std::string code = c.reason == "http.529" ? "http.529" : "tool.final_turn_invalid";
        expect(r.failure.code == code, n + ": code " + r.failure.code);
        expect(p.sent.size() == 4, n + ": exactly N+1 sends");
        expect(g_toolRuns == 3, n + ": no tool from the final turn runs");
        expectFinishedWork(r, n);
    }
}

// In-memory journal: optional refusal of one iteration's send, an optional saved answer, a record of the order.
class Journal : public ToolLoopJournal {
public:
    int refuseIteration = 0;
    std::string refuseCode;
    std::map<int, StructuredResponse> saved;
    std::vector<std::string> events;
    std::optional<StructuredResponse> savedResponse(int iteration) override {
        auto it = saved.find(iteration);
        if (it == saved.end()) return std::nullopt;
        events.push_back("replay " + std::to_string(iteration));
        return it->second;
    }
    std::optional<ProviderFailure> beforeSend(int iteration, const StructuredRequest&) override {
        if (iteration == refuseIteration) return makeFailure(FailureKind::LimitExceeded, refuseCode, "refused by the journal (mock)");
        events.push_back("dispatch " + std::to_string(iteration));
        return std::nullopt;
    }
    std::optional<ProviderFailure> afterResponse(int iteration, const StructuredResponse&) override {
        events.push_back("answer " + std::to_string(iteration));
        return std::nullopt;
    }
    std::optional<ToolOutcome> savedToolResult(int, const ToolCall&) override { return std::nullopt; }
    std::optional<ProviderFailure> beforeTool(int, const ToolCall&) override { return std::nullopt; }
    std::optional<ProviderFailure> afterTool(int, const ToolCall&, const ToolOutcome&) override { return std::nullopt; }
};

void journalCase() {
    ScriptProvider p;
    p.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"final\"}"); };
    Journal j;
    j.refuseIteration = 4;
    j.refuseCode = "budget.over_share";
    const auto r = runToolLoop(p, baseRequest(), tools(), opts(3, true, &j));
    expect(p.sent.size() == 3, "reserve shortfall at N+1: N sends");
    expect(!r.ok && r.finalTurn == FinalTurn::Refused && r.failure.code == "budget.over_share", "Refused with the journal's code");
    expectFinishedWork(r, "refused final send");
    ScriptProvider q;
    q.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"final\"}"); };
    Journal k;
    const auto r2 = runToolLoop(q, baseRequest(), tools(), opts(3, true, &k));
    expect(r2.ok && r2.finalTurn == FinalTurn::Answered, "accepting journal: answered");
    const std::vector<std::string> tail(k.events.end() - 2, k.events.end());
    expect(tail.size() == 2 && tail[0] == "dispatch 4" && tail[1] == "answer 4", "dispatch N+1 recorded before the send, answer after");
}

void resumeCase() {
    // The journal holds the answers of iterations 1..3 and the dispatch of 4 without an answer: it refuses the send
    // with its uncertain code; nothing is sent.
    auto toolAnswer = [](int n) {
        auto r = textReply("", StopReason::ToolUse, "tool_use");
        r.toolCalls = {ToolCall{"call-" + std::to_string(n), "probe_tool", Json::object()}};
        return r;
    };
    ScriptProvider p;
    p.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"never\"}"); };
    Journal j;
    for (int i = 1; i <= 3; ++i) j.saved[i] = toolAnswer(i);
    j.refuseIteration = 4;
    j.refuseCode = "real.uncertain";
    const auto r = runToolLoop(p, baseRequest(), tools(), opts(3, true, &j));
    expect(p.sent.empty(), "resume with an uncertain final dispatch: 0 sends");
    expect(!r.ok && r.failure.code == "real.uncertain" && r.finalTurn == FinalTurn::Refused, "stops with the journal's uncertain code");
    // The journal also holds the final answer: replayed, 0 sends.
    ScriptProvider q;
    q.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"never\"}"); };
    Journal k;
    for (int i = 1; i <= 3; ++i) k.saved[i] = toolAnswer(i);
    k.saved[4] = textReply("{\"answer\":\"saved final\"}");
    const auto r2 = runToolLoop(q, baseRequest(), tools(), opts(3, true, &k));
    expect(q.sent.empty(), "replayed final answer: 0 sends");
    expect(r2.ok && r2.finalTurn == FinalTurn::Answered && r2.text == "{\"answer\":\"saved final\"}", "replayed final answer accepted");
}

// MG-1363: counts every request that reaches the transport, below every provider layer.
class CountingTransport : public ModelProvider {
public:
    explicit CountingTransport(ModelProvider& inner) : inner_(inner) {}
    int calls = 0;
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override {}
    StructuredResponse send(const StructuredRequest& r) override {
        ++calls;
        return inner_.send(r);
    }

private:
    ModelProvider& inner_;
};

// The role's reservation for a plan of `calls` requests under a request limit of `limit` (one role): the share, or -1
// when the precheck refuses the plan.
int reservedRequests(int calls, int limit) {
    BudgetLimits l;
    l.maxRequests = limit;
    const std::vector<StructuredRequest> plan(static_cast<std::size_t>(calls), baseRequest());
    auto pc = precheckPlanBudget(plan, 1, l, BudgetTotals{}, PriceTable{}, "mock-model");
    if (!pc.ok() || !planPrecheckGate(pc.value()).ok()) return -1;
    for (const auto& line : pc.value().lines)
        if (line.dimension == BudgetDimension::Requests) return static_cast<int>(line.share);
    return -1;
}

struct CeilingRun {
    ToolLoopResult result;
    int transport = 0;
};
// PF-1 (plant): a layer under the loop that really sends every answered request a second time.
class DoublingLayer : public ModelProvider {
public:
    explicit DoublingLayer(ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override {}
    StructuredResponse send(const StructuredRequest& r) override {
        const auto first = inner_.send(r);
        if (first.ok) (void)inner_.send(r);
        return first;
    }

private:
    ModelProvider& inner_;
};
// `requests` 0: the budget covers the whole run.
CeilingRun runAtCeiling(ScriptProvider& script, int limit, bool authorized, bool doubled = false, int requests = 0) {
    CountingTransport counter(script);
    DoublingLayer twice(counter);
    BudgetLimits l;
    l.maxRequests = requests > 0 ? requests : limit + (authorized ? 1 : 0);
    BudgetedProvider budgeted(doubled ? static_cast<ModelProvider&>(twice) : counter, l, PriceTable{});
    CeilingRun out;
    out.result = runToolLoop(budgeted, baseRequest(), tools(), opts(limit, authorized));
    out.transport = counter.calls;
    return out;
}

bool hasReason(const CeilingVerdict& v, const std::string& code) {
    for (const auto& r : v.reasons)
        if (r == code) return true;
    return false;
}

void ceilingCase() {
    const int limit = 3;
    // 1. Authorized final turn: limit + 1 calls at the transport, a text-only answer, within the reservation.
    {
        ScriptProvider p;
        p.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"final\"}"); };
        const auto run = runAtCeiling(p, limit, true);
        const int reserved = reservedRequests(limit + 1, limit + 1);
        expect(reserved == limit + 1, "ceiling: the role's reservation covers limit + 1 requests");
        expect(run.transport == limit + 1, "ceiling authorized: transport count limit + 1 (got " + std::to_string(run.transport) + ")");
        expect(run.result.finalTurn == FinalTurn::Answered && run.result.ok, "ceiling authorized: text-only answer ends the run");
        const auto v = verifyCeiling(run.result, opts(limit, true), run.transport, reserved);
        expect(v.pass, "ceiling authorized: verdict passes (reasons " + std::to_string(v.reasons.size()) + (v.reasons.empty() ? "" : ": " + v.reasons[0]) + ")");
        expect(v.expectedCalls == limit + 1 && v.loopCalls == limit + 1, "ceiling authorized: expected and loop counts");
        // A reservation of only `limit` requests does not cover the final turn.
        expect(hasReason(verifyCeiling(run.result, opts(limit, true), run.transport, limit), "ceiling.over_reservation"),
               "ceiling: a reservation of limit requests is named ceiling.over_reservation");
        // A call the loop did not make (a hidden retry under the loop) is named.
        expect(hasReason(verifyCeiling(run.result, opts(limit, true), run.transport + 1, reserved + 1), "ceiling.hidden_call"),
               "ceiling: one more call at the transport than the loop made is named ceiling.hidden_call");
    }
    // PF-1: the hidden second send is seen at the transport although the loop's own count is right.
    {
        ScriptProvider p;
        p.finalReply = [](const StructuredRequest&, int) { return textReply("{\"answer\":\"final\"}"); };
        const auto run = runAtCeiling(p, limit, true, true);
        expect(run.result.providerCalls == limit + 1 && run.transport == 2 * (limit + 1), "PF-1: the layer sent every request twice");
        expect(hasReason(verifyCeiling(run.result, opts(limit, true), run.transport, 2 * (limit + 1)), "ceiling.hidden_call"),
               "PF-1: a layer that sends twice is named ceiling.hidden_call");
    }
    // The authorized final turn is refused by the budget: the loop counts a call that never reached the transport.
    {
        ScriptProvider p;
        const auto run = runAtCeiling(p, limit, true, false, limit);
        const auto v = verifyCeiling(run.result, opts(limit, true), run.transport, limit);
        expect(run.transport == limit && run.result.providerCalls == limit + 1, "ceiling: the budget refused the final turn before the transport");
        expect(!v.pass && hasReason(v, "ceiling.missing_call"), "ceiling: the call that never arrived is named ceiling.missing_call");
    }
    // The output budget is used up before the authorized final turn: it is not sent, and the verdict says so.
    {
        ScriptProvider p;
        CountingTransport counter(p);
        ToolLoopOptions o = opts(limit, true);
        o.outputBudgetTokens = 5 * limit;  // every scripted reply reports 5 output tokens
        const auto r = runToolLoop(counter, baseRequest(), tools(), o);
        expect(r.limitReached && r.finalTurn == FinalTurn::NotSent && counter.calls == limit, "ceiling: the final turn was not sent");
        const auto v = verifyCeiling(r, o, counter.calls, limit + 1);
        expect(v.reasons == std::vector<std::string>{"ceiling.final_not_answered"}, "ceiling: a final turn that was not sent is named ceiling.final_not_answered");
        ToolLoopResult refused = r;
        refused.finalTurn = FinalTurn::Refused;  // the journal's refusal (journalCase) ends the same way
        expect(hasReason(verifyCeiling(refused, o, counter.calls, limit + 1), "ceiling.final_not_answered"), "ceiling: a refused final turn is named too");
    }
    // 2. Not authorized: exactly limit calls and the declared stop.
    {
        ScriptProvider p;
        const auto run = runAtCeiling(p, limit, false);
        expect(run.transport == limit, "ceiling not authorized: transport count limit (got " + std::to_string(run.transport) + ")");
        expect(run.result.finalTurn == FinalTurn::NotSent && !run.result.ok && run.result.failure.code == "tool.loop_limit",
               "ceiling not authorized: the declared stop");
        const auto v = verifyCeiling(run.result, opts(limit, false), run.transport, reservedRequests(limit, limit));
        expect(v.pass, "ceiling not authorized: verdict passes");
    }
    // 3. The final reply asks for a tool anyway: invalid, no tool runs, limit + 1 calls.
    {
        ScriptProvider p;
        p.finalReply = [](const StructuredRequest&, int n) {
            StructuredResponse out = textReply("");
            out.stopReason = StopReason::ToolUse;
            out.toolCalls = {ToolCall{"late-" + std::to_string(n), "probe_tool", Json::object()}};
            return out;
        };
        const int toolRunsBefore = g_toolRuns;
        const auto run = runAtCeiling(p, limit, true);
        expect(run.transport == limit + 1, "ceiling tool on final turn: transport count limit + 1");
        expect(run.result.finalTurn == FinalTurn::Invalid && run.result.finalTurnReason == "tool_call", "ceiling tool on final turn: invalid");
        expect(g_toolRuns - toolRunsBefore == limit, "ceiling tool on final turn: the late tool call does not run");
        const auto v = verifyCeiling(run.result, opts(limit, true), run.transport, limit + 1);
        expect(!v.pass && hasReason(v, "ceiling.final_not_text"), "ceiling tool on final turn: verdict names ceiling.final_not_text");
    }
    // 4. A plan over the role's share is refused before anything is sent.
    expect(reservedRequests(limit + 2, limit + 1) == -1, "ceiling: a plan over the role's share is refused by the precheck");
}

}  // namespace

MG_TEST_MAIN_ARGS(final_turn_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "all") {
        answeredCase();
        invalidCase();
        journalCase();
        resumeCase();
    } else if (which == "answered") answeredCase();
    else if (which == "invalid") invalidCase();
    else if (which == "journal") journalCase();
    else if (which == "resume") resumeCase();
    else if (which == "ceiling") ceilingCase();  // MG-1363
    else {
        std::printf("usage: final_turn_check all|answered|invalid|journal|resume|ceiling\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("final_turn_check: OK (%s)\n", which.c_str());
    return 0;
}
