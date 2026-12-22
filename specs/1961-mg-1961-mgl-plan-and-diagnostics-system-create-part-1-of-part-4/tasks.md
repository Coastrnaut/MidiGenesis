# Tasks: Staged fix of a refused plan (MG-1961)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stage-fix.md

## Phase 1: Setup

- [x] T001 Create RESUME.md in specs/1961-mg-1961-mgl-plan-and-diagnostics-system-create-part-1-of-part-4/ (done, next, commands)

## Phase 2: Foundational

- [x] T002 Declare `kLlmPlanFixStagedEvent` ("plan.llm.fix_staged"), struct `StagedPlanFix` {attempt, code, rationale (<= 300 bytes), text (<= 64 KiB), refusedHash, stagedHash, passes} and `Result<StagedPlanFix> SongSessionPlanner::stageRefusedFix(std::string_view attemptId)` in include/midigenesis/orchestration/llm_song_plan.h

## Phase 3: User Story 1 - stage the announced fix (P1)

**Independent test**: a refused attempt with a misspelled engine stages a corrected text; song head, tracks, notes and attempt status unchanged; one event.

- [x] T003 [US1] Implement stageRefusedFix in src/orchestration/llm_song_plan.cpp per contracts/stage-fix.md: checkPlan + attachFixes on the kept text, first error with a fix, applyFix on a copy, `passes` from checkLlmPlanReply against a base draft (the attempt's base is not stored: use the planner's PlanDraft argument? see T004), one transaction storing the Draft blob and the event; no revision, no status change, no send
- [x] T004 [US1] Take the base draft as a parameter (`stageRefusedFix(attemptId, base)`), as repairRefused does, so `passes` uses the same checks; update the header from T002
- [x] T005 [US1] Make sure attempt()/history() ignore the new event for status and repairs (src/orchestration/llm_song_plan.cpp)
- [x] T006 [US1] Write tests/core_standalone/refused_plan_fix_check.cpp: scripted mock replies (misspelled engine twice) → refused; stage → corrected text equals applyFix of the offered fix, event fields, attempt still refused, head revision/branch token unchanged, 0 extra provider calls; person repairRefused with the staged text → proposed; planted fault: a helper that applies the fix to the song (commits a revision) is detected by the same unchanged-song check

## Phase 4: User Story 2 - refusals (P2)

- [x] T007 [US2] In the same test: unknown attempt, proposed attempt, refused attempt without an offered fix (orch.llmplan.no_fix), read-only workspace; each stores 0 events
- [x] T008 [US2] Register `ai.refused_plan_fix_staged` in tests/refused_plan.cmake (mg_test_program in mg_core_tests, PASS_REGULAR_EXPRESSION "refused_plan_fix_check: OK", TIMEOUT 300)

## Phase 5: Polish

- [x] T009 Build mg_core_tests through the token (after the gate hold ends); run `ctest -R "refused_plan|llm_plan|fixit|song_plan|planner"`
- [x] T010 Add the dropped-list row for ai.refused_plan_fix_staged; evidence/run.md; delete RESUME.md

## Dependencies

T002 → T003/T004 → T005 → T006 → T007 → T008 → T009 → T010.

## Implementation strategy

US1 first (the acceptance), US2 in the same test program.

## Phase 6: Convergence

- [x] T011 Add the orch.llmplan.repair_text refusal case to tests/core_standalone/refused_plan_fix_check.cpp (a bare 65536-byte refused reply whose 1-byte engine fix exceeds 64 KiB; 0 events stored) per FR-005, SC-003 (partial)
