# Tasks: MG-234 Bass interaction

**Input**: `specs/234-mg-234-bass-interaction/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-234`) and create `specs/234-mg-234-bass-interaction/`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_bass_interaction.cpp`: five contexts (D minor 4/4 28-60, E major 3/4, D minor 6/8, a 15-semitone register 36-51, G major without harmony), an independent re-derivation of the guide lead (FR-003), generic checks (span, register, "notes never overlap", half-beat grid, velocity 1..127) (FR-001, SC-001), registry contracts (category `bass`, role Bass, version 1), typed errors (1 bar, span 14, empty/overlapping lead, unknown id) (FR-009, SC-004), locked chords read only, baseline fingerprints (FR-010)
- [X] T003 Add six structural properties read from notes and context (FR-003..FR-008), 6 x 5 seeds x 5 contexts with >= 2 distinct outputs, and the matrix against the other strategies and `bass_walking`, `bass_pedal`, `bass_syncopated`, `bass_root_fifth`, `tresillo_bass` (SC-002) in `tests/unit/test_bass_interaction.cpp`
- [X] T004 Add three test-written leads (scale run, zigzag, repeated notes with leaps) through `contraryBass` (SC-003) in `tests/unit/test_bass_interaction.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-234/red-phase-build.log` (exit code included)
- [X] T006 Declare constants, `guideLead`, `contraryBass`, `bassInteraction`, `registerBassInteractionStrategies` in `include/midigenesis/generators/bass_interaction.h` per contracts/bass-interaction-api.md
- [X] T007 Implement grid, chord/root lookup, validation (`bass_interaction.infeasible`, `bass_interaction.unknown_strategy`) and helpers in `src/generators/bass_interaction.cpp` (FR-001, FR-002, FR-009)

## Phase 3: User Story 1 - Harmony and pulse (P1)

- [X] T008 [US1] Implement `bi_syncopated_anticipation` and `bi_chromatic_walk` in `src/generators/bass_interaction.cpp` (FR-004, FR-005)
- [X] T009 [US1] Implement `bi_delayed_root` and `bi_pedal_to_walking` in `src/generators/bass_interaction.cpp` (FR-006, FR-007)

## Phase 4: User Story 2 - Dialogue with a lead (P1)

- [X] T010 [US2] Implement `guideLead`, `contraryBass` and `bi_contrary_to_lead` in `src/generators/bass_interaction.cpp` (FR-003)
- [X] T011 [US2] Implement `bi_call_response` in `src/generators/bass_interaction.cpp` (FR-008)

## Phase 5: User Story 3 - Failures and history (P1)

- [X] T012 [US3] Append `bassint::registerBassInteractionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `208 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T013 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `bi_*` entries and changes the count line (SC-004)

## Phase 6: Polish and evidence

- [X] T014 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-234/`
- [X] T015 Commit `feat(mg-234): ...` (no attribution lines)

## Dependencies

Serial T001 -> T015; T002-T005 before T006-T011; T012 after all strategies.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = grid + anticipation + walk, then the remaining strategies, then integration and gates.

## Phase 7: Convergence

- [X] T016 Amend FR-008 to 3..min(5, free half-beat slots after the first beat) response onsets and assert `bi_call_response` gives 2 onsets in 2/4 in `tests/unit/test_bass_interaction.cpp` per FR-008 (contradicts)
- [X] T017 Add a 2/4 check that `bi_chromatic_walk` uses a single approach tone T -/+ 1 in `tests/unit/test_bass_interaction.cpp` per FR-005 (partial)
- [X] T018 Assert anticipation fill counts 1..min(3, slots) per bar and response durations reaching the next onset or bar end in `tests/unit/test_bass_interaction.cpp` per FR-004, FR-008 (partial)
