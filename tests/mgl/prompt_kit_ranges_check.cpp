// MG-3793: ai.prompt_kit_ranges. Plan prompt version 4 tells planners each role's range and the measured minimum section bars and
// register span of engines that need more than 1 bar or an octave (plan.ranges v1), with the lint-clean model reference (MG-3792).
// Plan and repair requests of version 4 carry both; versions 1 to 3 and the default carry neither. Every engine line equals the
// measured limits. The way from the command line to the request: core.studio_song_plan_prompt. Qt-free; offline; no provider call.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/examples.h"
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

    // FR-008: version 4 carries the block and the lint-clean reference; versions 1 to 3 and the default carry neither.
    const PlanDraft base = defaultPlanDraft();
    PR_CHECK(PlanPromptOptions{}.version == kPlanPromptVersionKit);
    const std::string fixedRef = mgl::modelReferenceLintClean();
    PR_CHECK(fixedRef != mgl::modelReference());
    const auto request = [&](int version, bool lessons = false) {
        PlanPromptOptions o;
        o.version = version;
        o.lessons = lessons;
        return llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, o);
    };
    const auto v4 = request(kPlanPromptVersionRanges);
    PR_CHECK(v4.system == findPrompt("plan.system", 2)->text + "\n\n" + fixedRef + "\n\n" + block);
    PR_CHECK(request(kPlanPromptVersionRanges, true).system.rfind(v4.system + "\n\n", 0) == 0);  // the lessons block follows
    for (int version : {kPlanPromptVersionMg593, kPlanPromptVersionKit, kPlanPromptVersionGuide}) {
        const auto r = request(version);
        PR_CHECK(r.system.find("Ranges and engine minimums") == std::string::npos && r.system.find(fixedRef) == std::string::npos);
    }
    PR_CHECK(v4.turns.size() == 1 && v4.turns[0].text == request(kPlanPromptVersionKit).turns[0].text);
    PlanPromptOptions four;
    four.version = kPlanPromptVersionRanges;
    PlanRepairPayload repair;
    repair.reasons = {PlanReason{"plan.kit.no_bass", "plan", "no BASS track", "add a BASS track"}};
    repair.lintText = "Lint report (MG-619): 1 error, 0 warnings";
    const auto again = llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, four);
    const auto kitAgain = llmPlanRepairRequest(base, "m", kDefaultLlmPlanMaxTokens, repair, PlanPromptOptions{});
    PR_CHECK(again.system == v4.system && again.turns[0].text == kitAgain.turns[0].text);
    std::printf("prompt_kit_ranges_check: engines=%zu chars=%zu\n", planEngineMinimums().size(), block.size());
    std::printf("prompt_kit_ranges_check: OK\n");
    return 0;
}
