# Tasks: MG-277 Mutation catalog

**Input**: Design documents from `specs/277-mg-277-mutation-catalog/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (test-first, constitution Principle V)

## Phase 1: Setup

- [X] T001 Record the round-1 operator count (6) and the frozen-API decision in specs/277-mg-277-mutation-catalog/research.md (FR-008)

## Phase 2: Foundational (blocking)

- [X] T002 Declare the public API in include/midigenesis/evolution/mutation_catalog.h: MutationFamily, touch mask, MutationOpInfo, MutationTarget ("bars >= 0; 0 = whole piece", "track -1 = automatic"), MutationReport, mutationCatalog, mutationCatalogSize, findMutationOp, resolveMutationRegion, applyMutation (FR-001, FR-002)
- [X] T003 Write tests/unit/test_mutation_catalog.cpp before the implementation: fixture builder (C major, 8 bars 4/4, Lead/Piano/Bass/Drums tracks, chords incl. a dominant seventh, varied velocities, off-grid and off-beat onsets) plus the slots of US1-US4 below
- [X] T004 Build the test target against an empty-implementation stub and record the red log at .autonomy/evidence/MG-277/red-phase-build.log (Principle V)

## Phase 3: User Story 1 - Apply a named, explained mutation (P1)

**Independent test**: every operator applied twice with the same seed gives identical results; postcondition holds; result validates.

- [X] T005 [US1] Test slot `catalogCountAndFamilies`: >= 50 unique ids, each family >= 5, every info has description/changes/preserves (FR-001, SC-001) in tests/unit/test_mutation_catalog.cpp
- [X] T006 [US1] Test slot `everyOperatorDeterministicAndValid`: per operator, 5 seeds, identical composition JSON and report for equal seeds; validateComposition without errors (FR-003, FR-006)
- [X] T007 [US1] Test slot `genericTouchInvariant`: material outside editable notes/chords identical; per editable note only fields in the touch mask changed (FR-004, FR-009b)
- [X] T008 [US1] Test slot `operatorPostconditions`: independent oracle per operator (formulas of spec §Operator postconditions) (FR-009a)
- [X] T009 [US1] Implement target resolution, editable sets, allowed range, transactional apply, size bound, validation and lock audit in src/evolution/mutation_catalog.cpp (FR-002..FR-007)
- [X] T010 [US1] Implement the 19 motif operators in src/evolution/mutation_catalog.cpp
- [X] T011 [US1] Implement the 15 rhythm operators in src/evolution/mutation_catalog.cpp
- [X] T012 [US1] Implement the 11 harmony operators in src/evolution/mutation_catalog.cpp
- [X] T013 [US1] Implement the 7 arrangement operators in src/evolution/mutation_catalog.cpp
- [X] T014 [US1] Implement the 14 expression operators in src/evolution/mutation_catalog.cpp

## Phase 4: User Story 2 - Locks (P1)

- [X] T015 [US2] Test slot `fullLockRefusedUnchanged`: per operator, lock target track / all notes / all chords -> mutation.locked, composition JSON identical (FR-006, FR-009d)
- [X] T016 [US2] Test slot `partialLocksPreserved`: per operator and seed, half the notes, one chord and one section locked -> locked notes, chords and locked-section content identical, no note added inside the locked section (FR-004, FR-005)

## Phase 5: User Story 3 - Typed errors (P2)

- [X] T017 [US3] Test slot `typedErrors`: unknown_op, bad_target (track out of range, negative start, region past end), no_material (empty track, drum track for pitch ops, no chords), not_applicable (snap_to_scale on in-scale material, retrograde of a palindrome), out_of_range (octave at range edges), size_limit (doubling near 20 000 notes); composition unchanged in every case (FR-006, SC-003)

## Phase 6: User Story 4 - Catalog inspection (P3)

- [X] T018 [P] [US4] Write docs/evolution/mutation-catalog.md: count before/after, operator table per family (id, changes, preserves), error codes, lock model

## Phase 7: Polish and cross-cutting

- [X] T019 Test slot `round1OperatorsUnchanged` in tests/unit/test_mutation_catalog.cpp: round-1 Mutation enum still has 6 values with unchanged names and no catalog id collides with them; tests/unit/test_evolution.cpp and test_campaign (fixture hashes) untouched and passing (FR-008)
- [X] T020 [P] Add a Qt-free catalog smoke check (size >= 50, one applied operator) to tests/core_standalone/main.cpp (FR-010)
- [X] T021 Run the targeted tests (quickstart.md) and fix failures; tick tasks; commit `feat(mg-277): ...`
- [X] T022 Run the 8-step native gate on a clean tree and commit the evidence `chore(mg-277): native gate evidence ...`

## Dependencies

T002 -> T003 -> T004 -> T009 -> T010..T014 -> T015..T017 -> T019..T022. T018 and T020 are parallel with the implementation.

## Parallel examples

- T018 (docs) and T020 (core standalone) touch different files from T010..T014.

## Implementation strategy

MVP = US1 + US2 (catalog with postconditions and locks); US3 errors and US4 docs complete the feature in the same commit.
