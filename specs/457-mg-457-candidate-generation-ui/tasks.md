# Tasks: MG-457 Candidate generation UI

**Input**: Design documents from `specs/457-mg-457-candidate-generation-ui/` (plan, spec, research, data-model,
contracts/variant-jobs.md, quickstart). Tests are required (constitution V: test-first).

## Phase 1: Setup

- [X] T001 Create `tests/composer_controls.cmake` (Qt-free composer control checks, every preset) and include it from tests/CMakeLists.txt before performance.cmake
- [X] T002 Register `core.variant_jobs` (executable `variant_jobs_check`, mg_core only, PASS_REGULAR_EXPRESSION "variant_jobs_check: OK") in tests/composer_controls.cmake

## Phase 2: Foundational (tests first)

- [X] T003 Write the header `include/midigenesis/orchestration/variant_jobs.h` exactly as contracts/variant-jobs.md (declarations only) so tests compile against the contract
- [X] T004 [P] Write `tests/core_standalone/variant_jobs_check.cpp` scenarios over the MG-367 session fixture (tests/core_standalone/session_mode_fixture.h): validation refusals ("count 1..8", "seed 0..2^53-1", "tracks 1..8, existing, unlocked, inside the task scope", agent actor, final task, paused session, read-only store)
- [X] T005 [P] Write `tests/gui/test_variant_generation_panel.cpp` (QtTest offscreen, SQLite project file in a QTemporaryDir) against the planned panel API
- [X] T006 Build Release and record the red phase (link/compile failure of both tests) in .autonomy/evidence/MG-457/red-phase.log

## Phase 3: User Story 1 - Ask for several alternatives (P1)

**Goal**: request N variants; job saved first; accepted variants stored as candidates; main unchanged.
**Independent test**: `core.variant_jobs` scenario "three offline variants".

- [X] T007 [US1] Implement spec validation, job/start/result event JSON (schemas mg.variant.job/1, mg.variant.start/1, mg.variant.result/1) and `request` in src/orchestration/variant_jobs.cpp
- [X] T008 [US1] Implement `next`, `finish` (MG-362 `ingestRoleResultJson` against `ingestScopeOf(assignment)`, MG-363 `storeIngestedCandidate` with requireTaskRow, same-as detection) and `run`
- [X] T009 [US1] Implement `nativeVariantGenerator()` with MG-113 `regenerateRegion` + `patchBetween` + `roleResultDocument` in src/orchestration/variant_jobs.cpp
- [X] T010 [US1] Scenario checks: job event before the first start event, seeds base + i, stored rows load with verified hashes (`loadCandidate`), refused row with ingest code, identical results "same as", main head unchanged, task state and transition count unchanged

## Phase 4: User Story 2 - Limits visible and respected (P1)

**Independent test**: scenario "provider-like generator with request limit 2".

- [X] T011 [US2] Implement cumulative usage, limit stops in order cancelled, time, requests (provider-backed only), tokens (unknown counted at tokensPerVariant) and `variantLimitsText` for spec and view
- [X] T012 [US2] Scenario checks: 2 calls then 2 rows "not run (limit.requests)", token limit with unknown usage, native text says no provider request is made, `cancelRemaining`

## Phase 5: User Story 3 - Jobs survive reopening (P1)

**Independent test**: interrupted job over memory store and SQLite reopen.

- [X] T013 [US3] Implement `load`/`list` from events only (row state not_run_yet / interrupted / outcome; job state requested / interrupted / complete / stopped) with record validation (orch.variant.record)
- [X] T014 [US3] Scenario checks: start without result reads interrupted; reload makes zero generator calls; native continue reruns only missing rows; provider continue skips interrupted rows without acknowledgement and reruns them with it
- [X] T015 [US3] Implement `src/gui/variant_generation_panel.{h,cpp}`: controls, limits label, Generate/Continue/Cancel, per-variant QtConcurrent generator with QFutureWatcher, job selector, results table, status line, read-only mode
- [X] T016 [US3] GUI test: generate over SQLite, close, reopen in a new store instance, same rows and no generator call; Continue runs missing variants

## Phase 6: User Story 4 - Keyboard and screen reader (P2)

- [X] T017 [US4] Accessible names/descriptions, buddy labels, tab order and text state cues in the panel; GUI test walks the tab chain and reads names

## Phase 7: Polish

- [X] T018 [P] Research note docs/round3/research/mg-457-candidate-generation-ui.md; register S820 in docs/research/sources.json and docs/research/source-register.md (feature map row); run `python -I scripts/research_check.py`
- [X] T019 Release build (-j 16), `ctest -R "core\.variant_jobs|test_variant_generation_panel|governance\.|docs\."`, core-only configure/build/test; logs in .autonomy/evidence/MG-457/
- [X] T020 Scoped commit `feat(mg-457): ...` (no attribution trailers)

Optional real validation (not in this feature): a provider-backed job with a real Claude or Qwen profile (owner-approved
budget) - not run.

## Dependencies

T001-T006 before stories; US1 -> US2 -> US3 (same source file); US4 after T015; polish last.
Parallel: T004/T005; T018 with any implementation task.

## Implementation strategy

MVP = US1 (core job + native engine). Then limits, persistence and panel, then accessibility polish.

## Phase 8: Convergence

- [X] T021 Add a core.variant_jobs scenario where storing a variant fails (read-only store after `next`): no result recorded, the row stays interrupted, the error is returned per Spec Edge Cases / FR-004 (partial)
- [X] T022 Add a core.variant_jobs scenario for the cumulative time limit (elapsed time summed over runs stops the job with limit.time) per FR-006 / FR-008a (partial)
- [X] T023 Add a core.variant_jobs check that variants use the task's assigned base revision after the branch head moved per Spec Edge Cases (partial)
