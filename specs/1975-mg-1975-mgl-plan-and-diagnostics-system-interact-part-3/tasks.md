# Tasks: Prompt kit lessons for register and texture (MG-1975)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/plan-lessons.md](contracts/plan-lessons.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [x] T001 Re-read the source section (`git show 4dfaf356b:docs/lab/songs2/NOTES.md`, "Lessons for teaching an AI") and check its numbers against the engines' kMinRegister and the chord table in src/theory/scales_chords.cpp

## Phase 2: Foundational

- [x] T002 Declare PlanLesson {id, text, source}, planLessons() and kPlanLessonsSource in include/midigenesis/orchestration/prompt_kit.h; add `bool lessons = false` (default off) to PlanPromptOptions in include/midigenesis/orchestration/llm_song_plan.h

## Phase 3: User Story 1 - The planning model can be shown the lessons as advice (P1)

**Independent test**: `ai.prompt_kit_lessons`

- [x] T003 [US1] Write the five lesson literals, planLessons() and kPlanLessonsV1 (advisory header, one line per lesson with its source) and the catalogue row `plan.lessons` v1 in src/orchestration/prompt_kit.cpp
- [x] T004 [US1] Append the block after a blank line to the system text when lessons is on and the version is 2 or 3 in src/orchestration/llm_song_plan.cpp
- [x] T005 [US1] Pin plan.lessons v1 in tests/core_standalone/prompt_kit_check.cpp and regenerate tests/fixtures/pins-manifest.json with cmake/goldens_update.cmake
- [x] T006 [US1] Write tests/mgl/prompt_kit_lessons_check.cpp (lists the five ids in order with their source; each text and source in the rendered request; the advisory and not-shown-to-improve wording; default and v1 requests unchanged) and register ai.prompt_kit_lessons in tests/mgl/CMakeLists.txt

## Phase 4: Polish

- [x] T007 Build mg_core_tests and run ai.prompt_kit_lessons and core.prompt_kit

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007.

Note (T005, 2026-12-20): pin added; the pins-manifest writer refused on unrelated pre-existing unclassified files and check-pins shows no drift for prompt_kit_check.cpp.
