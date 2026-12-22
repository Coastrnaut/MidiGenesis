# Tasks: Unstated tempo and metre marked as changeable defaults (MG-1965)

**Input**: `specs/1965-mg-1965-mgl-plan-and-diagnostics-system-create-part-2-of-part-4/`
**Tests**: requested (`ai.prompt_defaults_marked`).

## Phase 1: Setup

- [ ] T001 Register `prompt_defaults_check` (mg_test_program on mg_core_tests, linked to mg_studio_cli and mg_core) and the test `ai.prompt_defaults_marked` (PASS_REGULAR_EXPRESSION "prompt_defaults_check: OK", work dir argument) in tests/core/CMakeLists.txt beside studio_song_accept_plan_value_check

## Phase 2: Foundational

- [ ] T002 Add `bool markDefaults = false;` to PlanPromptOptions and declare `std::string planRequestBriefText(const PlanDraft&, const PlanPromptOptions&)` in include/midigenesis/orchestration/llm_song_plan.h ("Ignored for prompt version 1")

## Phase 3: User Story 1 - The model sees which values are defaults (P1)

- [ ] T003 [US1] Implement planRequestBriefText in src/orchestration/llm_song_plan.cpp: equal to planBriefText when the option is off or version 1; otherwise each unstated tempo/metre line is "Tempo: <bpm> BPM (a default: the person did not choose it, so the plan may set another)" / "Metre: <n>/<d> (a default: ...)" in planBriefText's line order; use it in llmPlanRepairRequest for the first request and repair turns
- [ ] T004 [US1] Record `defaultsMarked: true` in the plan.llm.request payload when the request's options have markDefaults on (recordRequest in src/orchestration/llm_song_plan.cpp, first and repair requests; continuation requests carry the same options)
- [ ] T005 [US1] tests/cli/studio/song/prompt_defaults_check.cpp: unstated brief with the option: 2 marked lines and no plain "Tempo: 120 BPM" / "Metre: 4/4" line in the first request and in a repair turn; planted fault: the same check on the registered rule without the option must report the plain "Tempo: 120 BPM" line

## Phase 4: User Story 2 - Stated values plain and kept (P1)

- [ ] T006 [US2] Extend prompt_defaults_check.cpp: stated 90 BPM 3/4: plain lines, no mark; one-stated brief: one plain, one marked; checkLlmPlanReply with TEMPO 140 keeps 90 and records a tempo divergence; option off: llmPlanRequestDigest equals the digest of the same request without the field set (SC-003)

## Phase 5: User Story 3 - Old songs keep their requests (P2)

- [ ] T007 [US3] In src/cli/studio/studio_song.cpp write `plan_defaults: "marked"` into a new flow record and set promptOptions.markDefaults = (record's `plan_defaults` == "marked") before the planner is made
- [ ] T008 [US3] Extend prompt_defaults_check.cpp (in-process studio, scripted mock provider, consent and budget recorded): a new flow to `--until plan` has `plan_defaults` "marked" and a request event with `defaultsMarked` true; a flow made to `--until brief`, its stored record stripped of `plan_defaults` (ws::latestDrafts / ws::saveDraft on key "studio.song"), resumed to plan has no `defaultsMarked`

## Phase 6: Polish

- [ ] T009 Build mg_core_tests and midigenesis; run `ai.prompt_defaults_marked` and the prompt, plan and studio song regressions (`prompt_kit|plan_unstated|accept_plan_value|repair_turn|song_create|songwriter|r6_studio|studio_song`); tests/fixtures/pins-manifest.json unchanged
- [ ] T010 Add the core-step dropped-list row if the core filter drops the test (tests/governance/gate_core_step/core-step-dropped-tests.tsv); write evidence/run.md

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. Same test file for T005/T006/T008: sequential.

## Implementation Strategy

US1+US2 (library) first; US3 (studio flow record) second.
