# Tasks: Prompt kit in the product (MG-625)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/prompt-kit.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register new tests in tests/round5_prompt_kit.cmake (core `prompt_kit_check`, `prompt_kit_plan_check`, Python `docs.prompt_kit_ab_mg625`) and include it from tests/CMakeLists.txt; add src/orchestration/prompt_kit.cpp to the mg_core source list
- [X] T002 Create header stubs include/midigenesis/orchestration/prompt_kit.h (contract signatures) and src/orchestration/prompt_kit.cpp returning empty catalogue, so the tests compile and fail (red phase)

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write tests/core_standalone/prompt_kit_check.cpp: catalogue ids/versions/lab sources, pinned hashes for every entry, render errors `orch.prompt.missing_value`/`orch.prompt.unknown_value`, literal insertion of `{{` values, no artist/URL/path text, album/track list/judge builders (judge run 2 swapped with fresh labels), critic diff checker accept/reject cases, chord slot formatting
- [X] T004 [P] Write tests/core_standalone/prompt_kit_plan_check.cpp: default request uses `plan.system` v2 + model reference; v1 option reproduces the MG-593 request and digest; mocked lint-error reply -> repair request containing `code | where | message | required: hint` and the lint report; parse failure -> full message and "no lint report"; kit advisories with enforcement off (proposed) and on (repair); reasoning in request and digest only when set; person repair and offline path unchanged
- [X] T005 [P] Write tests/qt/test_prompt_kit_local_body.cpp: `reasoning_effort` low, `chat_template_kwargs.enable_thinking=false` for off, absent when unset, Claude body without either, invalid value refused
- [X] T006 Run the build and targeted tests; save the failing output as .autonomy/evidence/MG-625/red-phase.log

## Phase 3: US2 Versioned catalogue (P1)

- [X] T007 [US2] Implement catalogue, `hash()`, `promptCatalogueJson`, `promptPlaceholders`, `renderPrompt` in src/orchestration/prompt_kit.cpp with all entries of contracts/prompt-kit.md (lab attribution comment per entry; v1 texts copied byte for byte from MG-593 and melody_specialist.cpp)

## Phase 4: US1 Plan prompt and repair turn (P1) — MVP

- [X] T008 [US1] Add `PlanReason::hint` (serialized only when non-empty), `PlanPromptOptions`, `PlanCheckOptions`, `LlmPlanCheck::lint/advisories`, `planLintText` to include/midigenesis/orchestration/llm_song_plan.h
- [X] T009 [US1] Implement kit checks (`plan.kit.*`), lint attachment, lint-error refusal option and the v2 request/repair in src/orchestration/llm_song_plan.cpp; keep the old `llmPlanRequest` signature = v1; planner options setter; receive() passes lint text to the repair request
- [X] T010 [US6] Add `StructuredRequest::reasoning` in include/midigenesis/ai/provider.h; include it in `llmPlanRequestDigest` and src/ai/audit.cpp `requestHash` only when non-empty
- [X] T011 [US6] Map reasoning in src/qt/llm.cpp `buildChatCompletionsBody` and refuse invalid values (`compatible.reasoning_invalid`) at send

## Phase 5: US3 Melody chords per beat (P2)

- [X] T012 [US3] Add `MelodyChordSlot` and `MelodyRequest::chords` (include/midigenesis/orchestration/melody_specialist.h); v2 hook prompt with chord slots and strong-beat guard (>= 0.9) in src/orchestration/melody_specialist.cpp
- [X] T013 [US3] Add chords per beat of the window to the melody specialist brief in src/orchestration/specialist_stage.cpp

## Phase 6: US4 Critic MGL diff (P2)

- [X] T014 [US4] Add `CriticOptions::planMgl/planRevision/locks` and `CriticReport::diff` (include/midigenesis/orchestration/independent_critic.h); request + check via prompt_kit in src/orchestration/independent_critic.cpp; without planMgl unchanged

## Phase 7: US5 Album and judge builders (P3)

- [X] T015 [US5] Implement `albumBibleRequest`, `trackListRequest`, `pairwiseJudgeRequests` in src/orchestration/prompt_kit.cpp

## Phase 8: US7 A/B protocol (P1)

- [X] T016 [US7] Write specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md (6 briefs, arms, seeds, metrics, stop rules, pinned plan prompt hashes, no-claim statement)
- [X] T017 [US7] Write scripts/prompt_kit_ab_check.py (structure checker + `--self-test` negative mutations) and register `docs.prompt_kit_ab_mg625` / `_negative`

## Phase 9: Polish

- [ ] T018 Build Release and core-release; run targeted ctest (quickstart) plus prior suites `core.llm_song_plan`, `core.refused_plan`, `core.ai_song_flow`, specialist and critic tests; save logs to .autonomy/evidence/MG-625/
- [ ] T019 Write .autonomy/evidence/MG-625/README.md: acceptance mapping, prompt versions and hashes, changed request hashes (FR-015), limitations (LM Studio forwarding unverified; A/B not run)
- [ ] T020 Merge main, rebuild, rerun targeted tests, commit

## Optional real validation (blocked: owner cap)

- R1 Run the ab-protocol with Claude and local Qwen within an owner-approved cap (MG-642 scope). Not part of this feature.

## Dependencies

T001-T002 -> T003-T005 (parallel) -> T006 -> T007 -> T008-T011 -> T012-T015 (parallel, different files) -> T016-T017 -> T018-T020.
MVP: US2 + US1 (T007-T009).
