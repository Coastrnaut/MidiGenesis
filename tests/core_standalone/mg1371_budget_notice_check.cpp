// MG-1371 (CAP-0085, backlog.cap_0085.ac01_tell_model_remaining_budget_turn) Qt-free check: with a budget notice set,
// every follow-up request of a tool conversation carries the counts of that request (calls left within the limit,
// output tokens left from the reported usage) on its newest user turn, after the tool results; they count down; the
// first request, the final turn without tools and the system prompt never carry it. Unset (the default), the requests
// are those of the loop before the feature: results turns without text. The notice wording here is the test's own
// (the product has none: it waits for the owner). Scripted providers only: no network, no spend.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/toolloop.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}

// Answers with one tool call and the scripted output tokens per call, then ends; with no tools it answers text.
class Script : public ModelProvider {
public:
    std::vector<long long> outputs{500, 700, 400, 100};
    bool reportUsage = true;
    std::vector<StructuredRequest> sent;
    std::string name() const override { return "scripted-budget-notice-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.toolUse = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest& r) override {
        sent.push_back(r);
        const std::size_t n = sent.size();
        StructuredResponse out;
        out.ok = true;
        out.isMock = true;
        out.model = r.model;
        out.usage.reported = reportUsage;
        out.usage.inputTokens = 10;
        out.usage.outputTokens = outputs[std::min(n - 1, outputs.size() - 1)];
        if (r.tools.empty() || n >= 4) {
            out.stopReason = StopReason::EndTurn;
            out.text = "done";
            return out;
        }
        out.stopReason = StopReason::ToolUse;
        out.toolCalls = {ToolCall{"call-" + std::to_string(n), "probe_tool", Json::object()}};
        return out;
    }
};

StructuredRequest request() {
    StructuredRequest r;
    r.model = "mock-model";
    r.system = "mock system text";
    r.maxTokens = 4000;
    r.turns = {ChatTurn{"user", "song context and task", {}, {}}};
    return r;
}
std::vector<ClientTool> tools() {
    ClientTool t;
    t.definition.name = "probe_tool";
    t.definition.description = "a probe tool";
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
    t.handler = [](const Json&) { return ToolOutcome{true, "probe result"}; };
    return {t};
}
// The test's own wording, built only from the counts.
std::string line(const BudgetNoticeCounts& n) {
    std::string s = "Budget: " + std::to_string(n.callsLeft) + " of " + std::to_string(n.callLimit) + " calls left";
    if (n.tokensLeft && *n.tokensLeft == -1) s += "; output tokens left unknown";
    else if (n.tokensLeft && *n.tokensLeft > 0) s += "; about " + std::to_string(*n.tokensLeft) + " output tokens left";
    return s + ".";
}
std::string lastText(const StructuredRequest& r) { return r.turns.empty() ? std::string() : r.turns.back().text; }

void countsDown() {
    Script p;
    ToolLoopOptions o;
    o.maxIterations = 4;
    o.outputBudgetTokens = 3000;
    o.budgetNotice = line;
    const auto res = runToolLoop(p, request(), tools(), o);
    expect(res.ok, "notice on: the conversation ends");
    expect(p.sent.size() == 4, "notice on: 4 calls (got " + std::to_string(p.sent.size()) + ")");
    if (p.sent.size() != 4) return;
    expect(lastText(p.sent[0]) == "song context and task", "the first request carries no notice");
    const char* want[] = {"Budget: 3 of 4 calls left; about 2500 output tokens left.", "Budget: 2 of 4 calls left; about 1800 output tokens left.",
                          "Budget: 1 of 4 calls left; about 1400 output tokens left."};
    for (int i = 1; i < 4; ++i) {
        expect(lastText(p.sent[i]) == want[i - 1], "request " + std::to_string(i + 1) + " states '" + want[i - 1] + "' (got '" + lastText(p.sent[i]) + "')");
        expect(!p.sent[i].turns.back().toolResults.empty(), "the notice is on the turn with the tool results");
        expect(p.sent[i].system == p.sent[0].system, "the system text never changes");
        expect(p.sent[i].turns[0].text == p.sent[0].turns[0].text, "the song-context turn never changes");
        int withText = 0;
        for (std::size_t t = 1; t < p.sent[i].turns.size(); ++t)
            if (p.sent[i].turns[t].role == "user" && !p.sent[i].turns[t].text.empty()) ++withText;
        expect(withText == i, "each results turn keeps the notice it was sent with");
    }
    // Calls part only without an output budget; "unknown" after an unreported usage.
    Script q;
    ToolLoopOptions o2;
    o2.maxIterations = 4;
    o2.budgetNotice = line;
    (void)runToolLoop(q, request(), tools(), o2);
    expect(q.sent.size() >= 2 && lastText(q.sent[1]) == "Budget: 3 of 4 calls left.", "no output budget: calls only");
    Script u;
    u.reportUsage = false;
    ToolLoopOptions o3 = o;
    o3.withholdOnUnreportedUsage = false;
    (void)runToolLoop(u, request(), tools(), o3);
    expect(u.sent.size() >= 2 && lastText(u.sent[1]) == "Budget: 3 of 4 calls left; output tokens left unknown.", "unreported usage: unknown");
}

void finalTurnHasNone() {
    ToolLoopOptions o;
    o.maxIterations = 2;
    o.finalTurnWithoutTools = true;
    o.budgetNotice = line;
    // Always ask for a tool while tools are offered: the limit is reached and the final turn is sent.
    class Always : public Script {
    public:
        StructuredResponse send(const StructuredRequest& r) override {
            sent.push_back(r);
            StructuredResponse out;
            out.ok = true;
            out.isMock = true;
            out.usage.reported = true;
            if (r.tools.empty()) {
                out.stopReason = StopReason::EndTurn;
                out.text = "final";
                return out;
            }
            out.stopReason = StopReason::ToolUse;
            out.toolCalls = {ToolCall{"c" + std::to_string(sent.size()), "probe_tool", Json::object()}};
            return out;
        }
    } a;
    const auto res = runToolLoop(a, request(), tools(), o);
    expect(a.sent.size() == 3 && res.finalTurn == FinalTurn::Answered, "final turn: limit 2 plus the final request");
    if (a.sent.size() == 3) {
        expect(lastText(a.sent[1]) == "Budget: 1 of 2 calls left.", "request 2 states 1 of 2");
        expect(lastText(a.sent[2]).empty() && a.sent[2].turns.size() == a.sent[1].turns.size() + 2,
               "the final turn without tools carries no notice (got '" + lastText(a.sent[2]) + "')");
    }
}

void offIsUnchanged() {
    Script p;
    ToolLoopOptions o;
    o.maxIterations = 4;
    o.outputBudgetTokens = 3000;
    (void)runToolLoop(p, request(), tools(), o);
    expect(p.sent.size() == 4, "notice off: 4 calls");
    for (const auto& r : p.sent) {
        for (std::size_t t = 1; t < r.turns.size(); ++t)
            if (r.turns[t].role == "user") expect(r.turns[t].text.empty(), "notice off: results turns carry no text, as before");
        expect(r.system.find("Budget:") == std::string::npos, "notice off: nothing in the system text");
    }
    // The same requests as a run with default options in every other respect, so the same request hashes.
    Script q;
    ToolLoopOptions d;
    d.maxIterations = 4;
    d.outputBudgetTokens = 3000;
    d.budgetNotice = nullptr;
    (void)runToolLoop(q, request(), tools(), d);
    expect(q.sent.size() == p.sent.size(), "notice off: same call count");
    for (std::size_t i = 0; i < std::min(p.sent.size(), q.sent.size()); ++i)
        expect(requestHash(p.sent[i], 2) == requestHash(q.sent[i], 2), "notice off: request hash " + std::to_string(i + 1) + " unchanged");
}
}  // namespace

MG_TEST_MAIN(mg1371_budget_notice_check) {
    countsDown();
    finalTurnHasNone();
    offIsUnchanged();
    if (g_fail) {
        std::printf("mg1371_budget_notice_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("mg1371_budget_notice_check: OK\n");
    return 0;
}
