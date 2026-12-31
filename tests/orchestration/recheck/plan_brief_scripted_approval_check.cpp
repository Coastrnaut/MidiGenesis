// MG-674 (R6-017): core.r6_plan_brief_scripted_approval. A scripted approver (acceptPlanValue = {tempo}; the studio song
// commands map `--accept-plan-value tempo` onto it) adopts a mock plan's tempo while the metre conflict keeps the brief;
// the decisions and their source are recorded in the `plan.llm.adopted` event, read back from history and equal the
// manifest list. Nothing waits for a person. In-memory workspace, scripted mock provider; Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>

#include "plan_brief_common.h"

using namespace mg;
using namespace mg::orch;

#define PS_CHECK(x) do { if (!(x)) { std::printf("r6_plan_brief_scripted_approval_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(r6_plan_brief_scripted_approval_check) {
    const PlanDraft base = r6pb::brief();
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "scripted-approval", ids).take();
    SongSessionPlanner planner(song, ids, r6pb::StepClock{});
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {r6pb::reply("```mgl\n" + r6pb::plan("140", "4/4") + "```")});
    auto out = planner.run(p, base, "brief-hash");
    PS_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed && out.value().divergences.size() == 2);

    // Unknown approval names are refused before anything is adopted.
    SessionService sessions(song.store(), ids, r6pb::StepClock{});
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto refused = planner.adoptAndStart(out.value().attempt, out.value().draft, std::vector<std::string>{"keys"} /* MG-1966: key is a field */, cfg, sessions, TaskActor::user(), true);
    PS_CHECK(!refused.ok() && refused.error().code == kAcceptPlanValueFieldCode);
    PS_CHECK(!planner.attempt(out.value().attempt).take()->adoptedPlan);

    // The scripted approval: tempo from the plan, metre from the brief.
    auto adopted = planner.adoptAndStart(out.value().attempt, out.value().draft, std::vector<std::string>{"tempo"}, cfg, sessions, TaskActor::user(), true);
    PS_CHECK(adopted.ok());
    auto view = planner.attempt(out.value().attempt).take();
    PS_CHECK(view && view->adoptedPlan);
    PS_CHECK(view->adoptedDivergences == std::vector<std::string>{"tempo"});
    const std::vector<PlanValueDecision> expected{{"tempo", "84", "140", kDecisionPlanAccepted, kDecisionSourceAccept},
                                                  {"meter", "3/4", "4/4", kDecisionBriefKept, kDecisionSourceDefault}};
    PS_CHECK(view->planValueDecisions == expected);
    const Json manifest = planValueDecisionsJson(view->planValueDecisions);
    std::printf("recorded decisions: %s\n", manifest.dump().c_str());

    // The adoption event carries the same list as the manifest.
    std::string recorded;
    {
        auto rd = std::move(store.read()).take();
        for (const auto& e : rd->events(100000).value())
            if (e.kind == kLlmPlanAdoptedEvent) recorded = Json::parse(e.payload).value()["decisions"].dump();
    }
    PS_CHECK(recorded == manifest.dump());

    // The adopted plan uses 140 BPM in 3/4.
    PS_CHECK(adopted.value().start.record.id == *view->adoptedPlan);
    std::printf("adopted plan %s with tempo from the plan and metre from the brief\n", view->adoptedPlan->c_str());
    std::printf("r6_plan_brief_scripted_approval_check: OK\n");
    return 0;
}
