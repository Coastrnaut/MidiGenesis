// MG-1367 backlog.cap_0081.ac02_keep_timing_allowance_out_request (Qt-free, links only mg_core): the requests built by the
// offline-testable song paths carry no timing or allowance text. The plan request (llmPlanRequest), the long plan's outline
// request (planByOutline, recorded before its send) and the sentence brief's interpreter request (prepareBrief) are scanned
// in their system text, every turn and every tool result for the whole words "elapsed", "remaining" and "allowance".
// A planted builder that appends "remaining budget: 900 tokens" to the system text must be caught at "system".
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/timing_terms.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/long_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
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

    std::printf("mg1367_timing_terms_check: OK (3 song paths, %zu requests, 0 timing words; the planted builder caught at system)\n",
                recorded.size() + 2);
    return 0;
}
