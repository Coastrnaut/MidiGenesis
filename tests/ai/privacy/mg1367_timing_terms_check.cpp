// MG-1367 backlog.cap_0081.ac02_keep_timing_allowance_out_request (Qt-free, links only mg_core): the requests built by the
// offline-testable song paths carry no timing or allowance text. The plan request (llmPlanRequest), the long plan's outline
// request (planByOutline, recorded before its send) and the sentence brief's interpreter request (prepareBrief) are scanned
// in their system text, every turn and every tool result for the whole words "elapsed", "remaining" and "allowance".
// Also scanned: every text of the prompt catalogue; the plan repair, pairwise judge, critic diff, album bible, track list and
// role comment requests; the create request (the Claude Code route sends the same text); and every request of one tool loop:
// with tools, without them below the budget, and the final turn at the limit. The role tools: mg1367_role_tools_timing_check.
// A planted builder that appends "remaining budget: 900 tokens" to the system text must be caught at "system".
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/timing_terms.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/long_plan.h"
#include "midigenesis/orchestration/pairwise_judge.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {
void report(const char* what, const std::vector<ai::TimingMatch>& m) {
    std::printf("%s: %zu matches\n", what, m.size());
    for (const auto& x : m) std::printf("  %s at %s offset %zu\n", x.word.c_str(), x.place.c_str(), x.offset);
}
// MOCK: keeps every request of the loop and answers from a script. Never a model.
struct RecordingMock : ai::ModelProvider {
    std::vector<ai::StructuredResponse> script;
    std::vector<ai::StructuredRequest> requests;
    std::string name() const override { return "recording-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        requests.push_back(r);
        return script.at(std::min(requests.size(), script.size()) - 1);
    }
};
}  // namespace

MG_TEST_MAIN(mg1367_timing_terms_check) {
    // The scanner's own rule: whole words, any case; parts of other words do not count.
    CHECK(ai::findTimingTerms("Time ELAPSED: 3 s", "system").size() == 1);
    CHECK(ai::findTimingTerms("remaining_tokens", "system").empty());
    CHECK(ai::findTimingTerms("allowances", "system").empty());
    CHECK(ai::findTimingTerms("an allowance.", "system").size() == 1);

    // 1. The plan request.
    const orch::PlanDraft base = orch::defaultPlanDraft();
    const ai::StructuredRequest plan = orch::llmPlanRequest(base);
    CHECK(!plan.system.empty() || !plan.turns.empty());
    const auto planMatches = ai::findTimingTerms(plan);
    report("plan request", planMatches);
    CHECK(planMatches.empty());

    // 2. The long plan's outline request, recorded before it is sent.
    std::vector<ai::StructuredRequest> recorded;
    ai::StructuredResponse r;
    r.ok = true;
    r.isMock = true;
    r.text = "no plan here";
    r.stopReason = ai::StopReason::EndTurn;
    ai::ScriptedModelProvider scripted("scripted-mock", ai::claudeCapabilities(), {r, r, r});
    (void)orch::planByOutline(base, scripted, "scripted-model", orch::OutlinePlanOptions{}, [&](const ai::StructuredRequest& q) {
        recorded.push_back(q);
        return true;
    });
    CHECK(!recorded.empty());
    for (const auto& q : recorded) {
        const auto m = ai::findTimingTerms(q);
        report("long plan request", m);
        CHECK(m.empty());
    }

    // 3. The sentence brief's interpreter request (the text the run sends).
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "Timing terms");
    CHECK(svc.ok());
    auto run = orch::sentence::startRun(svc.value(), "scripted", true, ws::Actor::user());
    CHECK(run.ok());
    auto prepared = orch::sentence::prepareBrief(svc.value(), run.value(), "funk at 104 bpm in E minor with a slap bass");
    CHECK(prepared.ok());
    const auto briefMatches = ai::findTimingTerms(prepared->text, "turn 1");
    report("sentence brief request", briefMatches);
    CHECK(briefMatches.empty());

    // 4. Every catalogued prompt text and the other request builders.
    std::size_t scanned = 0;
    const auto clean = [&scanned](const std::string& what, const std::vector<ai::TimingMatch>& m) {
        ++scanned;
        if (!m.empty()) report(what.c_str(), m);
        return m.empty();
    };
    for (const auto& p : orch::promptCatalogue()) CHECK(clean(p.id + " v" + std::to_string(p.version), ai::findTimingTerms(p.text, "text")));
    const std::vector<orch::PlanReason> reasons;
    for (int version = 1; version <= 10; ++version) CHECK(clean("plan system", ai::findTimingTerms(orch::composedPlanSystemPrompt(version), "system")));
    orch::PlanRepairPayload repair;
    repair.reasons = reasons;
    repair.rejectedMgl = "SONG \"x\"";
    CHECK(clean("plan repair", ai::findTimingTerms(orch::llmPlanRepairRequest(base, "m", 1000, repair, orch::PlanPromptOptions{}))));
    orch::JudgePair pair;
    pair.id = "p1";
    pair.brief = "a funk song";
    pair.a = {"a", "range 12"};
    pair.b = {"b", "range 14"};
    CHECK(clean("judge", ai::findTimingTerms(orch::judgeRequest(pair, orch::JudgeOrder::AFirst, orch::judgeLabels("p1", orch::JudgeOrder::AFirst)))));
    CHECK(clean("critic diff", ai::findTimingTerms(orch::criticDiffRequest("SONG \"x\"", "rev_1", {{"F1", "range 40", true}}, {"TRACK bass"}, "m", 800))));
    CHECK(clean("album bible", ai::findTimingTerms(orch::albumBibleRequest("a funk album", 8, "warm", "m"))));
    CHECK(clean("track list", ai::findTimingTerms(orch::trackListRequest("{}", "verse chorus", "m"))));
    CHECK(clean("role comment", ai::findTimingTerms(orch::roleCommentarySystem("Bass specialist", "bass_specialist"), "system")));
    ai::verbs::VerbInput create;
    create.verb = ai::verbs::Verb::Create;
    create.sentence = "a funk song at 104 bpm in E minor";
    const auto created = ai::verbs::buildVerbRequest(create);
    CHECK(created.ok() && created->request);
    CHECK(clean("create", ai::findTimingTerms(created->request->text, "turn 1")));

    // 5. A tool loop: tools offered, tools withheld because the budget is low, and the final turn at the limit.
    ai::ClientTool tool;
    tool.definition = {"count_bars", "Counts the bars of a section.",
                       Json::parse(R"({"type":"object","additionalProperties":false,"required":["section"],"properties":{"section":{"type":"string"}}})").value(), true};
    tool.handler = [](const Json&) { return ai::ToolOutcome{true, "8 bars"}; };
    const auto loopRequests = [&](long long budget, int turns) {
        RecordingMock mock;
        for (int i = 0; i < 3; ++i) {
            ai::StructuredResponse a;
            a.ok = a.isMock = true;
            a.usage.reported = true;
            a.usage.inputTokens = 10;
            a.usage.outputTokens = 200;
            Json input = Json::object();
            input["section"] = Json("verse");
            if (i < 2 && !(budget > 0 && i == 1)) a.toolCalls = {{"call_" + std::to_string(i), "count_bars", input}};
            a.stopReason = a.toolCalls.empty() ? ai::StopReason::EndTurn : ai::StopReason::ToolUse;
            a.text = a.toolCalls.empty() ? "done" : "";
            mock.script.push_back(a);
        }
        ai::StructuredRequest q;
        q.model = "m";
        q.system = "You count bars.";
        q.turns = {{"user", "How long is the verse?", {}, {}}};
        q.maxTokens = 256;
        ai::ToolLoopOptions o;
        o.maxIterations = turns;
        o.finalTurnWithoutTools = true;
        o.outputBudgetTokens = budget;
        o.minToolCallTokens = budget > 0 ? 150 : 0;
        const auto result = ai::runToolLoop(mock, q, {tool}, o);
        if (!result.ok) std::printf("tool loop: %s %s\n", result.failure.code.c_str(), result.failure.message.c_str());
        return mock.requests;
    };
    const auto low = loopRequests(300, 4), limit = loopRequests(0, 2);
    CHECK(low.size() == 2 && !low[0].tools.empty() && low[1].tools.empty());     // 100 of 300 left: no tools
    CHECK(limit.size() == 3 && !limit[1].tools.empty() && limit[2].tools.empty());  // the final turn
    for (const auto& q : low) CHECK(clean("tool loop, low budget", ai::findTimingTerms(q)));
    for (const auto& q : limit) CHECK(clean("tool loop, final turn", ai::findTimingTerms(q)));
    // A planted tool description, and a planted word inside a schema, are caught at the tool.
    ai::StructuredRequest withTools = low[0];
    withTools.tools[0].description += " Calls remaining: 3.";
    const auto described = ai::findTimingTerms(withTools);
    CHECK(described.size() == 1 && described[0].place == "tool count_bars");
    withTools = low[0];
    withTools.tools[0].inputSchema["description"] = Json("the time elapsed");
    CHECK(ai::findTimingTerms(withTools).size() == 1);

    // PF-2: a planted builder that adds a remaining budget to the system text is caught, with its place.
    ai::StructuredRequest planted = plan;
    planted.system += "\nremaining budget: 900 tokens";
    const auto caught = ai::findTimingTerms(planted);
    report("planted builder", caught);
    CHECK(caught.size() == 1 && caught[0].word == "remaining" && caught[0].place == "system");
    // A tool result is scanned too.
    ai::StructuredRequest withTool = plan;
    ai::ChatTurn t;
    t.role = "user";
    t.toolResults.push_back({"call_1", "time elapsed 12 s", false});
    withTool.turns.push_back(t);
    const auto inTool = ai::findTimingTerms(withTool);
    CHECK(inTool.size() == 1 && inTool[0].place == "tool result 1");

    std::printf("mg1367_timing_terms_check: OK (3 song paths with %zu requests and %zu other texts, 0 timing words; the planted builder caught at system)\n",
                recorded.size() + 2, scanned);
    return 0;
}
