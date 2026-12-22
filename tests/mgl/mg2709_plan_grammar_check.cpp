// MG-2709 (specs/2709-mg-2709-plan-prompt-mgl-grammar): the plan system prompt can end with the MGL grammar as an
// optional reference. Off by default; on, plan and repair requests of versions 2..7 end their system text with
// "\n\n" + plan.grammar v1 + the EBNF text `midigenesis mgl grammar` prints; version 1 never changes.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define PG_CHECK(x) do { if (!(x)) { std::printf("mg2709_plan_grammar_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(mg2709_plan_grammar_check) {
    auto header = renderPromptById("plan.grammar", 1, {});
    PG_CHECK(header.ok());
    PG_CHECK(header.value().find("adds no rule") != std::string::npos);
    const std::string grammar = mgl::mglGrammarEbnf();
    PG_CHECK(grammar.size() > 100);
    const std::string block = "\n\n" + header.value() + grammar;
    PG_CHECK(!PlanPromptOptions{}.grammar);

    const PlanDraft base = defaultPlanDraft();
    PlanRepairPayload repair;
    repair.reasons.push_back({"plan.llm.no_mgl", "", "the reply held no MGL plan", ""});
    int checked = 0;
    for (int version = kPlanPromptVersionKit; version <= kPlanPromptVersionLast; ++version) {
        PlanPromptOptions off;
        off.version = version;
        PlanPromptOptions on = off;
        on.grammar = true;
        for (const bool isRepair : {false, true}) {
            const auto a = isRepair ? llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, off)
                                    : llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, off);
            const auto b = isRepair ? llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, on)
                                    : llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, on);
            PG_CHECK(b.system == a.system + block);
            PG_CHECK(b.maxTokens == a.maxTokens && b.turns.size() == a.turns.size());
            for (std::size_t i = 0; i < a.turns.size(); ++i) PG_CHECK(b.turns[i].text == a.turns[i].text);
            PG_CHECK(llmPlanRequestDigest(a) != llmPlanRequestDigest(b));
            ++checked;
        }
        // With lessons too: lessons first, the grammar last.
        PlanPromptOptions both = on;
        both.lessons = true;
        PlanPromptOptions lessonsOnly = off;
        lessonsOnly.lessons = true;
        PG_CHECK(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, both).system ==
                 llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, lessonsOnly).system + block);
    }
    PG_CHECK(checked == 2 * (kPlanPromptVersionLast - kPlanPromptVersionKit + 1));

    // Defaults keep their bytes: default options equal explicit grammar = false.
    {
        PlanPromptOptions d;
        PlanPromptOptions explicitOff = d;
        explicitOff.grammar = false;
        PG_CHECK(llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, d)) ==
                 llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, explicitOff)));
    }
    // Version 1 never changes.
    {
        PlanPromptOptions v1;
        v1.version = kPlanPromptVersionMg593;
        PlanPromptOptions v1on = v1;
        v1on.grammar = true;
        PG_CHECK(llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1)) ==
                 llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1on)));
        PG_CHECK(llmPlanRequestDigest(llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, v1)) ==
                 llmPlanRequestDigest(llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, v1on)));
    }
    std::printf("mg2709_plan_grammar_check: %d requests carry the grammar (%zu bytes)\n", checked, grammar.size());
    std::printf("mg2709_plan_grammar_check: OK\n");
    return 0;
}
