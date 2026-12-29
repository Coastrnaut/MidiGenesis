// MG-3988: which value tempo, metre and key get where the brief and the AI plan differ: a value of the person's own is kept
// whatever was accepted, the brief's or the plan's value follows the choice, keys are compared as keys, and the adoption record
// says so. Qt-free, in-memory store, scripted planner; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "../orchestration/recheck/plan_brief_common.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
// Brief 84 BPM, 3/4, C major; plan 96 BPM, 4/4, A minor.
const std::vector<PlanDivergence> kDiffer{{kDivergenceTempo, "84", "96"}, {kDivergenceMeter, "3/4", "4/4"}, {kDivergenceKey, "C major", "A minor"}};

PlanDraft values(int bpm, int numerator, int denominator, const std::string& key) {
    PlanDraft d = r6pb::brief();
    d.brief.tempoBpm = bpm;
    d.brief.meterNumerator = numerator;
    d.brief.meterDenominator = denominator;
    d.brief.key = key;
    return d;
}

struct Used {
    PlanDraft draft;
    std::vector<PlanValueDecision> decisions;
};
Used use(const PlanDraft& reviewed, bool accept) {
    Used u;
    u.decisions = planValueDecisions(kDiffer, accept ? acceptPlanValueFields() : std::vector<std::string>{}).take();
    u.draft = applyPlanValueDecisions(reviewed, kDiffer, u.decisions);
    return u;
}
bool sameBrief(const PlanDraft& a, const PlanDraft& b) {
    return a.brief.tempoBpm == b.brief.tempoBpm && a.brief.meterNumerator == b.brief.meterNumerator &&
           a.brief.meterDenominator == b.brief.meterDenominator && a.brief.key == b.brief.key;
}
bool all(const Used& u, const char* decision) {
    for (const auto& d : u.decisions)
        if (d.decision != decision) return false;
    return u.decisions.size() == kDiffer.size();
}
}  // namespace

MG_TEST_MAIN(plan_third_value_check) {
    const PlanDraft briefs = values(84, 3, 4, "C major"), plans = values(96, 4, 4, "A minor"), own = values(110, 6, 8, "F#m");
    for (const bool accept : {false, true}) {
        const Used kept = use(own, accept);
        CHECK(sameBrief(kept.draft, own) && all(kept, kDecisionEditorValue));
        for (const auto& d : kept.decisions) CHECK(d.source == kDecisionSourceEditor);
        CHECK(kept.decisions[0].value == "110" && kept.decisions[1].value == "6/8" && kept.decisions[2].value == "F#m");
        for (const auto& reviewed : {briefs, plans}) {
            const Used u = use(reviewed, accept);
            CHECK(sameBrief(u.draft, accept ? plans : briefs));
            CHECK(all(u, accept ? kDecisionPlanAccepted : kDecisionBriefKept));
            for (const auto& d : u.decisions) CHECK(d.value.empty());
        }
        // The adoption applies the rule once more to the result.
        const Used again = use(kept.draft, accept);
        CHECK(again.decisions == kept.decisions && sameBrief(again.draft, kept.draft));
    }

    // Keys as keys.
    const auto key = [](const char* text, bool accept) { return use(values(84, 3, 4, text), accept).decisions[2].decision; };
    for (const char* text : {"Am", "A minor", "am", "a minor"}) CHECK(key(text, true) == kDecisionPlanAccepted);
    for (const char* text : {"C", "C major", "c", ""}) CHECK(key(text, false) == kDecisionBriefKept);
    for (const char* text : {"A dorian", "A", "Cm", "H sharp-ish"})
        for (const bool accept : {false, true}) CHECK(key(text, accept) == kDecisionEditorValue);
    CHECK(use(values(84, 3, 4, ""), false).draft.brief.key == "C major");  // an emptied field is no value
    CHECK(usesPlanValue(values(84, 3, 4, "Am"), kDiffer[2]) && !usesPlanValue(values(84, 3, 4, "Gm"), kDiffer[2]));

    // A plan value that can't be read: the brief's stays, unless the person wrote a value.
    {
        const std::vector<PlanDivergence> bad{{kDivergenceTempo, "84", "fast"}};
        auto decisions = planValueDecisions(bad, {"tempo"}).take();
        CHECK(applyPlanValueDecisions(briefs, bad, decisions).brief.tempoBpm == 84);
        CHECK(decisions[0].decision == kDecisionBriefKept && decisions[0].source == kDecisionSourceInvalid);
        decisions = planValueDecisions(bad, {"tempo"}).take();
        CHECK(applyPlanValueDecisions(own, bad, decisions).brief.tempoBpm == 110 && decisions[0].decision == kDecisionEditorValue);
    }

    // The record: the used value only for the person's own, and an entry without it reads as before.
    CHECK(planValueDecisionsJson(use(briefs, true).decisions).dump().find("\"value\"") == std::string::npos);
    CHECK(planValueDecisionsJson(use(briefs, false).decisions).dump().find("\"value\"") == std::string::npos);
    for (const auto& u : {use(own, false), use(plans, true), use(plans, false)})
        CHECK(planValueDecisionsFromJson(planValueDecisionsJson(u.decisions)) == u.decisions);

    // Through the planner and the adoption.
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "third-value", ids).take();
    SongSessionPlanner planner(song, ids, r6pb::StepClock{});
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {r6pb::reply("```mgl\n" + r6pb::plan("96", "4/4") + "```")});
    PlanDraft base = r6pb::brief();
    base.brief.key = "C major";
    auto out = planner.run(p, base, "brief-hash");
    CHECK(out.ok() && out.value().divergences.size() == 3);
    PlanDraft reviewed = out.value().draft;
    reviewed.brief.tempoBpm = 110;
    reviewed.brief.key = "F#m";
    SessionService sessions(song.store(), ids, r6pb::StepClock{});
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto adopted = planner.adoptAndStart(out.value().attempt, reviewed, std::vector<std::string>{"tempo"}, cfg, sessions, TaskActor::user(), false);
    CHECK(adopted.ok());
    const auto view = planner.attempt(out.value().attempt).take();
    CHECK(view && view->adoptedPlan && view->planValueDecisions.size() == 3);
    const auto& d = view->planValueDecisions;
    CHECK(d[0].decision == kDecisionEditorValue && d[0].value == "110" && d[0].brief == "84" && d[0].plan == "96");
    CHECK(d[1].decision == kDecisionBriefKept && d[1].value.empty());
    CHECK(d[2].decision == kDecisionEditorValue && d[2].value == "F#m");
    PlanEditor editor(song, ids);
    const auto stored = editor.load(*view->adoptedPlan).take();
    CHECK(stored.draft.brief.tempoBpm == 110 && stored.draft.brief.meterNumerator == 3 && stored.draft.brief.key == "F#m");
    std::printf("plan_third_value_check: OK\n");
    return 0;
}
