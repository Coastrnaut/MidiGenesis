# Tasks: E44 engine-family factor (MG-897)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/engine-family-cli.md
**Tests**: required (SC-001..SC-005).

## Phase 1: Setup

- [x] T001 Register CTest `core.r6_engine_family` in tests/core/CMakeLists.txt and `cli.r6_engine_family` in tests/cli/CMakeLists.txt; reconfigure the slot

## Phase 2: Foundational (blocking)

- [x] T002 Add `EngineFamily`, `engineFamilyName`, `engineFamilyFromName`, `familyEngine()` per the contract rule in include/midigenesis/generators/engine_limits.h and src/generators/engine_limits.cpp
- [x] T003 Add `CompileOptions.engineFamily` (default declared) and `FamilyCounts` in include/midigenesis/mgl/compiler.h; substitute in the ENGINE cell branch with parameter filtering, fallback and counts in src/mgl/compiler.cpp (FR-001..FR-005)

## Phase 3: User Story 1 - Realise a song with a named family (P1)

- [x] T004 [US1] Thread the family through replayPlan (include/midigenesis/mgl/replay.h, src/mgl/replay.cpp) and readLegacy (include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp) (FR-006, FR-009)
- [x] T005 [US1] Map `--engine-family` to params and the input import in src/cli/studio_core.h and src/cli/studio_core.cpp
- [x] T006 [US1] `studio validity matrix`: refusal without MGL input, engine_family block, schema and example in src/cli/studio_validity.cpp (FR-006..FR-008)
- [x] T007 [US1] `studio reproduce`: param, refusal, engine_family block, schema and examples in src/cli/studio_reproduce.cpp (FR-006..FR-008)
- [x] T008 [US1] CLI test tests/r6/engine_family/engine_family_cli.cmake (C1 pinned default, C2 declared, C3 distinct and repeatable, C4 unknown, C5 MIDI refusal) (SC-001, SC-002 one song)

## Phase 4: User Story 2 - Families follow the contract (P1)

- [x] T009 [US2] Core check tests/r6/engine_family/engine_family_check.cpp: T1 derived table for 13 roles, T2 names, T3 declared equals no option, T4 distinct and repeatable, T5 counts and authored notes unchanged on tests/fixtures/album (FR-001..FR-003, SC-002, SC-003)

## Phase 5: User Story 3 - E44 480 realisations (P1)

- [x] T010 [US3] scripts/experiments/e44/analysis.py: songs x seeds x families loop, rows with family and counts, `secondary.families` report, DEVIATIONS note 1 rewritten; recorded-plan stratum unchanged (FR-010, FR-011)
- [x] T011 [US3] tests/r6/e44/test_e44.py: simulated 480 calls/rows, 120 distinct per family, crash cases, bounded dry run on development songs (24 rows, 6 distinct per family) (SC-004)

## Phase 6: Polish and cross-cutting

- [ ] T012 Regenerate the command catalog, CLI reference, parity map and studio client API (FR-012)
- [x] T013 Confirm no seam code-map file changed and no test reads an R6-004 song or out/r6-holdout (FR-013, FR-014)
- [ ] T014 Build the slot; run `^(core\.r6_engine_family|cli\.r6_engine_family|research\.r6_e44)$` and `^(governance|docs)\.`
- [ ] T015 Merge main, build, run the full Release ctest once, rerun any failure alone

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> (T006, T007) -> T008; T003 -> T009; T006 -> T010 -> T011; all -> T012 -> T013 -> T014 -> T015.

## Analysis (speckit-analyze, 2026-12-06)

Coverage after the fix: every FR-001..FR-014 and SC-001..SC-005 maps to at least one task. Findings: 1 low (task
references missing for FR-002..FR-004, FR-006..FR-011 and SC-002..SC-004; added). No constitution conflict, no
duplication, no ambiguity left; terminology (family, kept-declared, authored cell, distinct realisation) is the same
in spec, data model, contract and tasks.
