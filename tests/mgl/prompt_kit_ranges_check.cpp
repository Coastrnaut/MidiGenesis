// MG-3793: ai.prompt_kit_ranges. The opt-in plan.ranges v1 block tells planners each role's range and the measured
// minimum section bars and register span of engines that need more than 1 bar or an octave. It ends the system text of
// plan and repair requests of versions 2 and 3 only when PlanPromptOptions::ranges is on; default and v1 requests are
// byte-identical. Every engine line equals the measured limits. Qt-free; offline; no provider call.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::orch;

#define PR_CHECK(x) do { if (!(x)) { std::printf("prompt_kit_ranges_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(prompt_kit_ranges_check) {
    const std::string block = planRangesText();
    PR_CHECK(block.rfind("Ranges and engine minimums", 0) == 0);
    PR_CHECK(block.find("{{") == std::string::npos);
    PR_CHECK(findPrompt("plan.ranges", 1) != nullptr);

    // Every pitched role is listed with its default instrument's range.
    for (TrackRole r : {TrackRole::Bass, TrackRole::Piano, TrackRole::Lead, TrackRole::Pad, TrackRole::Strings, TrackRole::Guitar}) {
        const auto& d = theory::defaultInstrumentFor(r);
        std::string role = roleName(r);
        for (auto& ch : role) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        PR_CHECK(block.find("- " + role + ": ") != std::string::npos);
        PR_CHECK(block.find("(" + std::to_string(d.low) + ".." + std::to_string(d.high) + ")") != std::string::npos);
    }

    // SC-004: every engine line equals the measured limits; the filter keeps exactly the engines past 1 bar or 12 semitones.
    std::size_t expected = 0;
    for (const auto& l : gen::measureCatalogLimits(gen::GeneratorRegistry::builtin()))
        if (l.minBars > 0 && l.minSpan >= 0 && (l.minBars > 1 || l.minSpan > 12)) {
            ++expected;
            const std::string line = "- " + l.id + ": " + std::to_string(l.minBars) + (l.minBars == 1 ? " bar, " : " bars, ") +
                                     std::to_string(l.minSpan) + " semitones";
            PR_CHECK(block.find(line + "\n") != std::string::npos || block.find(line + "\r") != std::string::npos);
        }
    PR_CHECK(expected == planEngineMinimums().size() && expected > 0);
    PR_CHECK(block.find("- vl_contrary_outer: 5 bars, 18 semitones") != std::string::npos);
    PR_CHECK(block.find("- af_rondo: 5 bars, 12 semitones") != std::string::npos);

    // FR-008: opt-in, v2 and v3 only; user turns unchanged; repair requests likewise.
    const PlanDraft base = defaultPlanDraft();
    PR_CHECK(!PlanPromptOptions{}.ranges);
    for (int version : {kPlanPromptVersionKit, kPlanPromptVersionGuide}) {
        PlanPromptOptions off;
        off.version = version;
        PlanPromptOptions on = off;
        on.ranges = true;
        const auto a = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, off);
        const auto b = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, on);
        PR_CHECK(b.system == a.system + "\n\n" + block);
        PR_CHECK(b.turns.size() == a.turns.size() && b.turns[0].text == a.turns[0].text);
        PlanRepairPayload repair;
        repair.lintText = "Lint report (MG-619): 1 error, 0 warnings";
        const auto ra = llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, off);
        const auto rb = llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, on);
        PR_CHECK(rb.system == ra.system + "\n\n" + block);
        PR_CHECK(rb.turns.size() == ra.turns.size());
        for (std::size_t i = 0; i < ra.turns.size(); ++i) PR_CHECK(rb.turns[i].text == ra.turns[i].text);
        // With lessons on as well, the ranges block comes after the lessons block.
        PlanPromptOptions both = on;
        both.lessons = true;
        const auto c = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, both);
        PR_CHECK(c.system.size() > block.size() && c.system.compare(c.system.size() - block.size(), block.size(), block) == 0);
    }
    {
        PlanPromptOptions v1;
        v1.version = kPlanPromptVersionMg593;
        PlanPromptOptions v1on = v1;
        v1on.ranges = true;
        PR_CHECK(llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1)) ==
                 llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1on)));
    }
    std::printf("prompt_kit_ranges_check: engines=%zu chars=%zu\n", planEngineMinimums().size(), block.size());
    std::printf("prompt_kit_ranges_check: OK\n");
    return 0;
}
