// Qt-free check of research mismatch item 11b (MG-593 LLM planning): an accepted plan's TEMPO and METER never replace
// the person's brief silently. Every provider is an ai::ScriptedModelProvider (mock): nothing is sent anywhere.
// Covers: equal values give no divergence; a different tempo and metre keep the brief's values in the draft and are
// recorded as divergences (brief and plan values) in the stored result before it is returned, read back from history
// and announced in the flow snapshot; approving the unchanged draft records both as not adopted; the person's explicit
// choice (adoptPlanValue) adopts the plan's value and the adoption record says so; malformed values change nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/orchestration/llm_song_plan.h"

using namespace mg;
using namespace mg::orch;

#define PD_CHECK(x) do { if (!(x)) { std::printf("plan_divergence_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

std::string plan(int bpm, const std::string& meter) {
    return "MGL 1\nCOMPOSITION \"Divergence study\"\nKEY A_MINOR\nTEMPO " + std::to_string(bpm) + "\nMETER " + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.model = "scripted-model";
    return r;
}

PlanDraft brief() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Brief";
    d.brief.prompt = "A slow waltz for piano and bass.";
    d.brief.tempoBpm = 84;
    d.brief.meterNumerator = 3;
    d.brief.meterDenominator = 4;
    return d;
}

const Json* adoptedEvent(ws::WorkspaceStore& store, Json& holder) {
    auto rd = std::move(store.read()).take();
    for (const auto& e : rd->events(100000).value())
        if (e.kind == kLlmPlanAdoptedEvent) holder = Json::parse(e.payload).value();
    return holder.isObject() ? &holder : nullptr;
}

}  // namespace

MG_TEST_MAIN(plan_divergence_check) {
    const PlanDraft base = brief();

    // ---- pure checks ----
    auto same = checkLlmPlanReply(plan(84, "3/4"), base);
    PD_CHECK(same.ok && same.divergences.empty());
    auto diff = checkLlmPlanReply(plan(140, "4/4"), base);
    PD_CHECK(diff.ok && diff.divergences.size() == 2);
    PD_CHECK(diff.draft.brief.tempoBpm == 84 && diff.draft.brief.meterNumerator == 3 && diff.draft.brief.meterDenominator == 4);
    PD_CHECK((diff.divergences[0] == PlanDivergence{kDivergenceTempo, "84", "140"}));
    PD_CHECK((diff.divergences[1] == PlanDivergence{kDivergenceMeter, "3/4", "4/4"}));
    PD_CHECK(divergenceText(diff.divergences[0]).find("140 BPM") != std::string::npos &&
             divergenceText(diff.divergences[0]).find("84 BPM is kept") != std::string::npos);
    PD_CHECK(divergenceText(diff.divergences[1]).find("4/4") != std::string::npos);
    const PlanDraft adoptedTempo = adoptPlanValue(diff.draft, diff.divergences[0]);
    PD_CHECK(adoptedTempo.brief.tempoBpm == 140 && adoptedTempo.brief.meterNumerator == 3);
    PD_CHECK(usesPlanValue(adoptedTempo, diff.divergences[0]) && !usesPlanValue(adoptedTempo, diff.divergences[1]));
    const PlanDraft adoptedMeter = adoptPlanValue(diff.draft, diff.divergences[1]);
    PD_CHECK(adoptedMeter.brief.meterNumerator == 4 && adoptedMeter.brief.meterDenominator == 4 && adoptedMeter.brief.tempoBpm == 84);
    PD_CHECK(adoptPlanValue(diff.draft, PlanDivergence{kDivergenceTempo, "84", "fast"}) == diff.draft);
    PD_CHECK(adoptPlanValue(diff.draft, PlanDivergence{kDivergenceMeter, "3/4", "x/4"}) == diff.draft);
    PD_CHECK(adoptPlanValue(diff.draft, PlanDivergence{"title", "A", "B"}) == diff.draft);

    // ---- durable planner: stored before return, read back, announced ----
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "divergence", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {reply("```mgl\n" + plan(140, "4/4") + "```")});
    auto out = planner.run(p, base, "brief-hash");
    PD_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed);
    PD_CHECK(out.value().divergences.size() == 2 && out.value().draft.brief.tempoBpm == 84);
    auto view = planner.attempt(out.value().attempt).take();
    PD_CHECK(view && view->divergences == out.value().divergences && view->draft && view->draft->brief.tempoBpm == 84);
    auto snap = composer::flowSnapshot(song, "main");
    PD_CHECK(snap.ok() && snap.value().step == composer::AiFlowStep::Review);
    PD_CHECK(snap.value().note.find("tempo 140 BPM") != std::string::npos && snap.value().note.find("metre 4/4") != std::string::npos);

    // A proposal without differences stores no divergence field (earlier records unchanged).
    ai::ScriptedModelProvider q("scripted-planner", ai::claudeCapabilities(), {reply("```mgl\n" + plan(84, "3/4") + "```")});
    auto plain = planner.run(q, base, "brief-hash");
    PD_CHECK(plain.ok() && plain.value().divergences.empty());
    {
        auto rd = std::move(store.read()).take();
        std::size_t withField = 0;
        for (const auto& e : rd->events(100000).value())
            if (e.kind == kLlmPlanResultEvent && e.payload.find("\"divergences\"") != std::string::npos) ++withField;
        PD_CHECK(withField == 1);
    }

    // ---- approval: unchanged draft keeps the brief; the person's choice adopts the plan's tempo ----
    SessionService sessions(song.store(), ids, StepClock{});
    DurableSessionConfig cfg;
    cfg.branch = "main";
    const PlanDraft chosen = adoptPlanValue(*view->draft, view->divergences[0]);
    auto a = planner.adoptAndStart(out.value().attempt, chosen, cfg, sessions, TaskActor::user(), true);
    PD_CHECK(a.ok() && a.value().provenance.edited);
    Json holder;
    const Json* ev = adoptedEvent(store, holder);
    PD_CHECK(ev && (*ev)["divergences"].asArray().size() == 2);
    PD_CHECK((*ev)["divergences"].asArray()[0]["field"].asString() == "tempo" && (*ev)["divergences"].asArray()[0]["adopted"].asBool());
    PD_CHECK((*ev)["divergences"].asArray()[1]["field"].asString() == "meter" && !(*ev)["divergences"].asArray()[1]["adopted"].asBool(true));
    auto after = planner.attempt(out.value().attempt).take();
    PD_CHECK(after && after->adoptedDivergences == std::vector<std::string>{"tempo"});

    std::printf("plan_divergence_check: OK\n");
    return 0;
}
