// MG-1371 (CAP-0085, backlog.cap_0085.ac01_tell_model_remaining_budget_turn) Qt-free check: with a budget notice set,
// every follow-up request of a tool conversation carries the counts of that request (calls left within the limit,
// output tokens left from the reported usage) on its newest user turn, after the tool results; they count down; the
// first request, the final turn without tools and the system prompt never carry it, and a request that answers a pause
// carries no new counts (nothing may be added to it). Unset (the default), the requests are those of the loop before the
// feature: their hashes are pinned from that code, and equal requests written out by hand here. The notice wording here is the test's own
// (the product has none: it waits for the owner). Scripted providers only: no network, no spend.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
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
    std::size_t before = 0;  // answers already given by a journal
    std::string name() const override { return "scripted-budget-notice-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.toolUse = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest& r) override {
        sent.push_back(r);
        const std::size_t n = before + sent.size();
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

const char* const kWant[] = {"Budget: 3 of 4 calls left; about 2500 output tokens left.", "Budget: 2 of 4 calls left; about 1800 output tokens left.",
                             "Budget: 1 of 4 calls left; about 1400 output tokens left."};
// Requests `from`.. of a conversation with the notice on, in every field.
bool sameRequests(const std::vector<StructuredRequest>& whole, std::size_t from, const std::vector<StructuredRequest>& rest) {
    if (whole.size() != from + rest.size()) return false;
    for (std::size_t i = 0; i < rest.size(); ++i)
        if (requestHash(whole[from + i], 2) != requestHash(rest[i], 2) || lastText(whole[from + i]) != lastText(rest[i])) return false;
    return true;
}
// SC-001/SC-003: the three follow-up requests state 3, 2 and 1 calls and 2500, 1800 and 1400 tokens left.
bool statesCountdown(const std::vector<StructuredRequest>& sent) {
    if (sent.size() != 4) return false;
    for (std::size_t i = 1; i < 4; ++i)
        if (lastText(sent[i]) != kWant[i - 1]) return false;
    return true;
}

// The notice stands on the newest user turn only: the system text and the song-context turn are those of the first request.
bool fixedPartsStay(const std::vector<StructuredRequest>& sent) {
    return !sent.empty() && std::all_of(sent.begin(), sent.end(), [&](const StructuredRequest& r) {
        return r.system == sent[0].system && !r.turns.empty() && r.turns[0].text == sent[0].turns[0].text && r.system.find("Budget:") == std::string::npos;
    });
}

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
    expect(statesCountdown(p.sent), "the counts go down from request to request");
    {
        Script fixed;  // planted (SC-003): the starting figures on every turn
        ToolLoopOptions f = o;
        f.budgetNotice = [](const BudgetNoticeCounts& n) { return line(BudgetNoticeCounts{n.callLimit, n.callLimit, 3000}); };
        (void)runToolLoop(fixed, request(), tools(), f);
        expect(fixed.sent.size() == 4 && !statesCountdown(fixed.sent), "planted: a fixed starting figure is rejected");
    }
    expect(fixedPartsStay(p.sent), "the system text and the song-context turn never change");
    {
        auto moved = p.sent;  // planted (PF-2): the notice in the system text
        for (std::size_t i = 1; i < moved.size(); ++i) {
            moved[i].system += moved[i].turns.back().text;
            moved[i].turns.back().text.clear();
        }
        expect(!fixedPartsStay(moved), "planted: a notice in the system text is rejected");
    }
    for (int i = 1; i < 4; ++i) {
        expect(lastText(p.sent[i]) == kWant[i - 1], "request " + std::to_string(i + 1) + " states '" + kWant[i - 1] + "' (got '" + lastText(p.sent[i]) + "')");
        expect(!p.sent[i].turns.back().toolResults.empty(), "the notice is on the turn with the tool results");
        for (const char* word : {"remaining", "elapsed", "allowance"})
            expect(lastText(p.sent[i]).find(word) == std::string::npos, std::string("the notice does not say ") + word);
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
    o3.outputBudgetTokens = 10000;  // MG-4950: a reply without a count counts its whole 4,000, so a second request needs room for it
    (void)runToolLoop(u, request(), tools(), o3);
    expect(u.sent.size() >= 2 && lastText(u.sent[1]) == "Budget: 3 of 4 calls left; output tokens left unknown.", "unreported usage: unknown");
    // The budget left is below the least a tool call needs: the request goes without tools and still states its counts.
    Script w;
    ToolLoopOptions o4 = o;
    o4.minToolCallTokens = 2000;
    const auto withheld = runToolLoop(w, request(), tools(), o4);
    expect(withheld.toolsWithheld && w.sent.size() == 3 && w.sent[2].tools.empty() && lastText(w.sent[2]) == kWant[1], "tools withheld: the counts stay");
}

// A pause is answered with the assistant's content alone, so that request states nothing new; the paused call still counts.
void afterAPause() {
    class Pausing : public Script {
    public:
        StructuredResponse send(const StructuredRequest& r) override {
            StructuredResponse out = Script::send(r);
            if (sent.size() == 2) {
                out.stopReason = StopReason::PauseTurn;
                out.toolCalls.clear();
                out.text = "pausing";
            }
            return out;
        }
    } p;
    ToolLoopOptions o;
    o.maxIterations = 5;
    o.outputBudgetTokens = 3000;
    o.budgetNotice = line;
    (void)runToolLoop(p, request(), tools(), o);
    expect(p.sent.size() == 4, "pause: 4 calls (got " + std::to_string(p.sent.size()) + ")");
    if (p.sent.size() != 4) return;
    expect(lastText(p.sent[1]) == "Budget: 4 of 5 calls left; about 2500 output tokens left.", "pause: request 2 states 4 of 5");
    expect(p.sent[2].turns.size() == p.sent[1].turns.size() + 1 && p.sent[2].turns.back().role == "assistant" && lastText(p.sent[2]) == "pausing",
           "pause: request 3 adds only the paused content");
    expect(lastText(p.sent[3]) == "Budget: 2 of 5 calls left; about 1400 output tokens left.", "pause: request 4 counts the paused call too (got '" + lastText(p.sent[3]) + "')");
}

// Saved answers and tool results of the first calls of a conversation (the journal of an interrupted run).
class Saved : public ToolLoopJournal {
public:
    std::map<int, StructuredResponse> answers;
    std::map<std::string, ToolOutcome> results;
    std::optional<StructuredResponse> savedResponse(int i) override { return answers.count(i) ? std::optional(answers.at(i)) : std::nullopt; }
    std::optional<ProviderFailure> beforeSend(int, const StructuredRequest&) override { return std::nullopt; }
    std::optional<ProviderFailure> afterResponse(int i, const StructuredResponse& r) override {
        answers[i] = r;
        return std::nullopt;
    }
    std::optional<ToolOutcome> savedToolResult(int, const ToolCall& c) override { return results.count(c.id) ? std::optional(results.at(c.id)) : std::nullopt; }
    std::optional<ProviderFailure> beforeTool(int, const ToolCall&) override { return std::nullopt; }
    std::optional<ProviderFailure> afterTool(int, const ToolCall& c, const ToolOutcome& o) override {
        results[c.id] = o;
        return std::nullopt;
    }
};

// FR-006: a run with the notice on that was stopped after two calls goes on with the requests of the run that wasn't stopped.
void resumedWithNotice() {
    ToolLoopOptions o;
    o.maxIterations = 4;
    o.outputBudgetTokens = 3000;
    o.budgetNotice = line;
    Saved journal;
    o.journal = &journal;
    Script whole;
    (void)runToolLoop(whole, request(), tools(), o);
    expect(statesCountdown(whole.sent), "notice on with a journal: the counts go down");
    const auto stopAfterTwo = [&] {
        journal.answers.erase(3);
        journal.answers.erase(4);
        journal.results.erase("call-3");
    };
    stopAfterTwo();
    Script rest;
    rest.before = 2;
    const auto resumed = runToolLoop(rest, request(), tools(), o);
    expect(resumed.ok && resumed.replayedTurns == 2 && rest.sent.size() == 2 && sameRequests(whole.sent, 2, rest.sent),
           "notice on: a saved run goes on with the same counts");
    // Planted: a resumed run that counts from its own start.
    stopAfterTwo();
    Script again;
    again.before = 2;
    o.budgetNotice = [](const BudgetNoticeCounts& n) { return line(BudgetNoticeCounts{n.callsLeft + 2, n.callLimit, n.tokensLeft}); };
    (void)runToolLoop(again, request(), tools(), o);
    expect(!sameRequests(whole.sent, 2, again.sent), "planted: a resumed run that counts anew is rejected");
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
    // SC-002: the four requests hash as those of the code before the feature (printed by a program that was built from
    // the revision before it, 1933b85f96^ = efaa2689de, with this script; mg_core and that program only, 2026-12-27), and as the same requests written out by hand.
    static const char* const kBefore[4] = {
        "1b3321df43fc8991c3029db25a37427b8546305cae5c06275b221c1adf21553b", "38756359c036fca32c4c157f90d7a28eef9ceedb7ad4038123569202e93c723a",
        "64f8d0262f97dbc7338f88c5be1e85d2779bc7af5f18ae1fc11a5204a777fcc4", "df60c592444a9c2d6807a3a13d8081f5825d6506851d9fcaaa5643452b370eba"};
    const auto unchanged = [](const std::vector<StructuredRequest>& sent, std::size_t from) {
        StructuredRequest e = toolLoopRequest(request(), tools());
        const int caps[4] = {3000, 2500, 1800, 1400};
        for (std::size_t i = 0; i < 4; ++i) {
            if (i > 0) {
                const std::string id = "call-" + std::to_string(i);
                e.turns.push_back(ChatTurn{"assistant", "", {ToolCall{id, "probe_tool", Json::object()}}, {}});
                e.turns.push_back(ChatTurn{"user", "", {}, {ToolResult{id, "probe result", false}}});
            }
            e.maxTokens = caps[i];
            if (i < from) continue;
            if (i - from >= sent.size()) return false;
            const std::string got = requestHash(sent[i - from], 2);
            if (got != requestHash(e, 2) || got != kBefore[i]) return false;
        }
        return sent.size() == 4 - from;
    };
    expect(unchanged(p.sent, 0), "notice off: the four requests are those of the code before the feature");
    if (!unchanged(p.sent, 0))
        for (const auto& r : p.sent) std::printf("  request hash %s\n", requestHash(r, 2).c_str());
    // FR-006: a run that was stopped after two calls goes on from its journal with the same requests 3 and 4.
    Saved journal;
    {
        Script first;
        ToolLoopOptions j = o;
        j.journal = &journal;
        (void)runToolLoop(first, request(), tools(), j);
    }
    journal.answers.erase(3);
    journal.answers.erase(4);
    journal.results.erase("call-3");
    Script rest;
    rest.before = 2;
    ToolLoopOptions j = o;
    j.journal = &journal;
    const auto resumed = runToolLoop(rest, request(), tools(), j);
    expect(resumed.ok && resumed.replayedTurns == 2 && unchanged(rest.sent, 2), "notice off: a saved run goes on with the same requests");
    // Planted: the notice on is not "unchanged", neither in a fresh run nor in the resumed one.
    Script on;
    ToolLoopOptions n = o;
    n.budgetNotice = line;
    (void)runToolLoop(on, request(), tools(), n);
    expect(!unchanged(on.sent, 0), "planted: a notice in an off run is rejected");
}
}  // namespace

MG_TEST_MAIN(mg1371_budget_notice_check) {
    countsDown();
    finalTurnHasNone();
    afterAPause();
    resumedWithNotice();
    offIsUnchanged();
    if (g_fail) {
        std::printf("mg1371_budget_notice_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("mg1371_budget_notice_check: OK\n");
    return 0;
}
