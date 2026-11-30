# Tasks: MG-244 Algorithmic form

**Input**: `specs/244-mg-244-algorithmic-form/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-244`) and create `specs/244-mg-244-algorithmic-form/`

## Phase 2: Foundational (tests first)

- [X] T002 Write hand-computed oracles in `tests/unit/test_algorithmic_form.cpp`: transpose, invert (r -> 2 b0 + 3 - r), retrograde, ornament, firstHalfTwice, divide(0) and divide(2) on an 8-half-beat example; involutions; `bandBase` for P = 8 and 19; plans for K = 8 ("ABACABAA", "T123412T", "ABCDDCBA", "PSDDDDPt", "abcdefga", "01233330") and K = 7 / 5; opening returns for K = 5..40 (FR-001, SC-001)
- [X] T003 Add contexts, generic checks (span, register, diatonic, velocity, no duplicate, ends at the span end) (FR-008), six form rules via independent bar decoding and transformations per spec US1, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, K in {5, 6, 7, 13}, matrix vs the other five and `phrase_rounded`, `motif_repetition`, `motif_sequence_down`, `call_response`, `bass_pedal`, `gc_spanning_tree_form` (FR-002..FR-007, FR-010, SC-002) in `tests/unit/test_algorithmic_form.cpp`
- [X] T004 Add registry contracts (category `form`, version 1, Lead / Bass for `af_ground_bass`), typed errors (4 bars, span 11, > 8192 steps, seven scale pitches 61..73, unknown id) (FR-009), locked chords read only, baseline (FR-011) in `tests/unit/test_algorithmic_form.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-244/red-phase-build.log` (exit code included)
- [X] T006 Declare lines, transformations, plans and strategy entry points in `include/midigenesis/generators/algorithmic_form.h` per contracts/algorithmic-form-api.md

## Phase 3: User Story 2 - Transformations and plans (P1)

- [X] T007 [US2] Implement `bandBase`, `transpose`, `invert`, `retrograde`, `ornament`, `firstHalfTwice`, `divide`, `formPlan` in `src/generators/algorithmic_form.cpp` (FR-001)

## Phase 4: User Story 1 - Six forms (P1)

- [X] T008 [US1] Implement validation ("bars >= 5", "P >= 8", budget), seeded line generation and `af_rondo`, `af_variation_set`, `af_arch` in `src/generators/algorithmic_form.cpp` (FR-002..FR-004, FR-008, FR-009)
- [X] T009 [US1] Implement `af_sonata`, `af_passacaglia`, `af_ground_bass` in `src/generators/algorithmic_form.cpp` (FR-005..FR-007)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T010 [US3] Append `af::registerAlgorithmicFormStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `255 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-011)
- [X] T011 [US3] Add the MG-244 entry (existing S017, S011, S053 context) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-011)
- [X] T012 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `af_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T013 Commit `feat(mg-244): ...` (no attribution lines)
- [X] T014 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-244/`

## Dependencies

Serial T001 -> T014; T002-T005 before T006-T009; T010 after all strategies; T014 after T013.

## Parallel opportunities

T011 (research docs) is independent of T007-T009.

## Implementation strategy

MVP = transformations and plans with hand oracles (US2), then the six forms (US1), then integration and gates (US3).

## Phase 7: Convergence

- [X] T015 Assert in `tests/unit/test_algorithmic_form.cpp` that `af_ground_bass` satisfies its rule, exact duration and the generic checks on `catalogFixtureInput` for its registered Bass role over 5 seeds per FR-008 (partial)
