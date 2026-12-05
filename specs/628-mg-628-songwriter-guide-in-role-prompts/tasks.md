# Tasks: Songwriter guide in role prompts (MG-628)

**Input**: Design documents from `specs/628-mg-628-songwriter-guide-in-role-prompts/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: Required (constitution V test-first; acceptance "versioned and hashed in tests").

## Phase 1: Setup

- [X] T001 Register the new Qt-free test program and docs checks in tests/round5_songwriter_guide.cmake and include it from tests/CMakeLists.txt (core.songwriter_guide, docs.songwriter_guide_ab_mg628, docs.songwriter_guide_ab_negative)

## Phase 2: Foundational (red phase)

- [X] T002 Write tests/core_standalone/songwriter_guide_check.cpp pinning SHA-256 of composed planner system prompts v1 and v2 (oracle from main ee966d21, via `llmPlanRequest(...).system`), the historical commentary system text for a fixed title, and `mgl::kModelReferenceSha256`; then the not-yet-existing v3/role-prompt/excerpt scenarios (FR-004..FR-008, NFR-002/003)
- [X] T003 Build Release, run `ctest -R core.songwriter_guide` before any source change; save the failing log and the captured v1/v2 hashes to .autonomy/evidence/MG-628/red-phase.log

## Phase 3: User Story 2 - Prompt versions are reproducible and pinned (P1)

**Goal**: new entries exist, every entry pinned, old pins unchanged. **Independent test**: `core.prompt_kit`, `core.songwriter_guide` pin scenarios.

- [X] T004 [US2] Add texts `songwriter.guide` v1, `mgl.reference.songwriting` v1, `songwriter.role.{form_specialist,melody_specialist,bass_specialist,rhythm_specialist,orchestrator}` v1, `role.commentary.system` v1 (MG-206 text byte for byte, placeholder ROLE_TITLE) and v2 (ROLE_TITLE, ROLE_GUIDE), `plan.system` v3 in src/orchestration/prompt_kit.cpp; excerpts "<= 700 bytes"; source docs/lab/songwriter-guide.md
- [X] T005 [US2] Declare `kRolePromptVersionHistorical`, `kRolePromptVersionGuide`, `songwriterGuideRoles()`, `songwriterRoleExcerpt()`, `roleCommentarySystem()`, `composedPlanSystemPrompt()` in include/midigenesis/orchestration/prompt_kit.h and implement them in src/orchestration/prompt_kit.cpp (unknown plan version -> v2; render failure -> v1)
- [X] T006 [US2] Add the 10 new pins to tests/core_standalone/prompt_kit_check.cpp (old 19 pins untouched) and a content exception for fragment entries (`songwriter.role.*`, `mgl.reference.songwriting`) and the historical `role.commentary.system` v1
- [X] T007 [US2] Fill the v3 and new-entry pins in tests/core_standalone/songwriter_guide_check.cpp; assert avoid list agreement with `planAvoidEngines()`/`planUnrealisedConstructs()` (FR-008), composed v3 "<= 12,000 bytes" (NFR-002), no `{{` in rendered prompts, no URLs/paths/keys/imitation wording

## Phase 4: User Story 1 - Specialists receive the guide for their part (P1)

**Goal**: five specialists use role prompt v2; others v1. **Independent test**: recording mock provider over the specialist stage.

- [X] T008 [US1] Add `std::string_view guideRole = {}` to `detail::providerCommentary` in src/orchestration/specialist_util.h/.cpp and build `req.system` with `roleCommentarySystem(roleTitle, guideRole)`
- [X] T009 [US1] Pass the specialist role as guideRole in src/orchestration/specialist_stage.cpp
- [X] T010 [US1] Scenario in tests/core_standalone/songwriter_guide_check.cpp: run the specialist stage for each of the five roles with a recording mock provider; each system text equals `roleCommentarySystem(title, role)` and contains its excerpt; a direct (non-stage) specialist call and a review role keep v1 bytes

## Phase 5: User Story 3 - Guide plan prompt as a defined A/B arm (P2)

**Goal**: v3 opt-in, default v2, protocol defined. **Independent test**: planner request scenario and protocol checker.

- [X] T011 [US3] Add `kPlanPromptVersionGuide = 3` to include/midigenesis/orchestration/llm_song_plan.h; make `llmPlanRequest` in src/orchestration/llm_song_plan.cpp use `composedPlanSystemPrompt` and accept version 3 (repair v2, kit checks as v2)
- [X] T012 [US3] Scenario in tests/core_standalone/songwriter_guide_check.cpp: default options -> unchanged v2 request digest; version 3 -> system == composed v3, user turn identical to arm A (only the system prompt differs); version 3 repair turn uses plan.repair v2; versions 0/4/-1 -> v2
- [X] T013 [US3] Fill the pinned prompt table in specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/ab-protocol.md from the test pins
- [X] T014 [US3] Write scripts/songwriter_guide_ab_check.py (status, 6 briefs, arms v2/v3, providers, seeds, metrics incl. guide guards, stop rules, no-claim, no results, owner-capped runs section with every row "not approved", pins equal to test pins) with `--self-test` mutations

## Phase 6: Polish & verification

- [X] T015 Configure and build Release and core Release (-j 16); run targeted and regression tests (prompt_kit, llm_song_plan, refused_plan, specialist, role, orchestration, provider, audit, ai_song) and `^(governance|docs)\.`; logs in .autonomy/evidence/MG-628/
- [X] T016 Write .autonomy/evidence/MG-628/README.md: source revision, every new hash and the unchanged old hashes, test counts, limitations (no real run, no listening), divergence note (MG-627)
- [X] T017 Scoped commits on feat/mg-628-songwriter-guide-prompts (no push, no ledger)

## Optional real validation (not in this feature; owner-capped)

- R1..R4 of contracts/ab-protocol.md (Claude and local Qwen plan A/B, optional role prompt comparison, owner blind listening). Needs an owner cap; not approved.

## Dependencies

- T001 -> T002 -> T003 -> US2 (T004-T007) -> US1 (T008-T010) and US3 (T011-T014) -> T015-T017.
- US1 and US3 touch disjoint source files after US2 ([P] possible between T008-T010 and T011-T014).

## Requirement map

| requirement | tasks / tests |
|---|---|
| FR-001..FR-004 | T004, T005, T006, T007 |
| FR-005 | T008-T010 |
| FR-006 | T011, T012 |
| FR-007 | T002, T003, T006, T007 |
| FR-008 | T007 |
| FR-009, FR-010 | T013, T014 |
| FR-011, NFR-007 | T003, T016 |
| NFR-001, NFR-005, NFR-006 | T015 |
| NFR-002, NFR-003 | T004, T007 |
| NFR-004 | T014 |

## Implementation strategy

MVP = US2 + US1 (pinned entries and specialists using them); US3 adds the opt-in arm and the protocol.

## Phase 7: Convergence

- [X] T018 Add a scenario to tests/core_standalone/songwriter_guide_check.cpp: a direct `analyseBass` call with a recording mock provider sends the historical v1 commentary text byte for byte per FR-005 (partial)
- [X] T019 Finish the Qt-free core Release build and `ctest --preset windows-msvc-core-release` run, store the logs in .autonomy/evidence/MG-628/ and commit the evidence per NFR-007 (partial)
