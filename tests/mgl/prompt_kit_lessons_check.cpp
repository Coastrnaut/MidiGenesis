// MG-1975: the songs2 register and texture lessons as advisory plan hints
// (specs/1975-mg-1975-mgl-plan-and-diagnostics-system-interact-part-3). Lists each lesson with its source, checks the
// opt-in block and that default and v1 requests are unchanged. Makes no claim that the lessons improve songs.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define PL_CHECK(x) do { if (!(x)) { std::printf("prompt_kit_lessons_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(prompt_kit_lessons_check) {
    // The five AC-4 lessons, in order, each citing its source.
    const std::vector<std::string> ids{"register_floor_width", "stacking_bands", "extended_chords", "steps_and_skips", "chant_contour"};
    const auto& lessons = planLessons();
    PL_CHECK(lessons.size() == ids.size());
    for (std::size_t i = 0; i < lessons.size(); ++i) {
        PL_CHECK(lessons[i].id == ids[i]);
        PL_CHECK(std::string(lessons[i].source) == "4dfaf356b:docs/lab/songs2/NOTES.md");
        PL_CHECK(std::string(lessons[i].text).size() > 40);
        std::printf("prompt_kit_lessons_check: lesson %s (source %s)\n", lessons[i].id, lessons[i].source);
    }

    // The catalogue entry renders the block; it says advisory and not shown to improve songs.
    auto block = renderPromptById("plan.lessons", 1, {});
    PL_CHECK(block.ok());
    const std::string& text = block.value();
    PL_CHECK(text.find("Advisory lessons") == 0);
    PL_CHECK(text.find("not shown to improve songs") != std::string::npos);
    PL_CHECK(text.find("nobody listened") != std::string::npos);
    for (const auto& l : lessons)
        PL_CHECK(text.find(std::string("- ") + l.id + ": " + l.text + " (source: " + l.source + ")") != std::string::npos);

    // Opt-in: the block ends the system text of v2 and v3 requests only.
    const PlanDraft base = defaultPlanDraft();
    for (int version : {kPlanPromptVersionKit, kPlanPromptVersionGuide}) {
        PlanPromptOptions off;
        off.version = version;
        PlanPromptOptions on = off;
        on.lessons = true;
        const auto a = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, off);
        const auto b = llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, on);
        PL_CHECK(b.system == a.system + "\n\n" + text);
        PL_CHECK(b.turns.size() == a.turns.size() && b.turns[0].text == a.turns[0].text);
        PL_CHECK(llmPlanRequestDigest(a) != llmPlanRequestDigest(b));
    }
    // Default requests are unchanged: the default options carry lessons = false.
    PL_CHECK(!PlanPromptOptions{}.lessons);
    {
        PlanPromptOptions v1;
        v1.version = kPlanPromptVersionMg593;
        PlanPromptOptions v1on = v1;
        v1on.lessons = true;
        PL_CHECK(llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1)) ==
                 llmPlanRequestDigest(llmPlanRequest(base, "m", kDefaultLlmPlanMaxTokens, {}, v1on)));
    }

    std::printf("prompt_kit_lessons_check: OK\n");
    return 0;
}
