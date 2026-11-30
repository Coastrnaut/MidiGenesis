# Tasks: MG-230 Canonic and fugal forms

**Input**: `specs/230-mg-230-canonic-and-fugal-forms/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-230`) and confirm `src/generators/*.cpp` is globbed into `mg_core` in `src/CMakeLists.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_canonic_forms.cpp`: test-side diatonic index, first-fit voice separation, union of API voices == rendered notes (FR-001), shared-rule checker (FR-002: diatonic, register, melodic intervals non-zero / no tritone / <= 7 or 12, ambitus <= 16, beat consonance classes 0,3,4,7,8,9, no same-pitch collisions at any onset, no parallel perfects between consecutive beats), registry contracts (category `canon`, version 1, provenance "original"), typed errors (register 60-80, 3 bars, unknown id) (FR-009), read-only locked chords, timing, `verifyBaselineFingerprints()` (FR-010)
- [X] T003 Add the six relationship oracles to `tests/unit/test_canonic_forms.cpp` (FR-003..FR-008), the 6 x 5 seeds x 4 contexts loop with >= 3 distinct outputs (SC-001) and the oracle matrix against the other forms and `canon_at_octave`, `mirror_canon`, `crab_canon` (SC-002)
- [X] T004 Build and record the failing build in `.autonomy/evidence/MG-230/red-phase-build.log` (exit code included)
- [X] T005 Declare `VoiceNote` (duration > 0), `CanonicScore`, constants, `canonicVoices`, `registerCanonicFormStrategies` in `include/midigenesis/generators/canonic_forms.h` per contracts/canonic-forms-api.md
- [X] T006 Implement setup (ranges, typed errors), diatonic step shift, beat rhythms, the event model (free/copy) and the bounded search with incremental FR-002 checks in `src/generators/canonic_forms.cpp`

## Phase 3: User Story 1 - Two-voice canons (P1)

- [X] T007 [US1] Implement `cnf_delayed_canon` and `cnf_interval_canon` voice plans in `src/generators/canonic_forms.cpp` (FR-003, FR-004)
- [X] T008 [US1] Implement `cnf_diminution_canon` and `cnf_augmentation_canon` voice plans in `src/generators/canonic_forms.cpp` (FR-005, FR-006)

## Phase 4: User Story 2 - Fugal textures (P1)

- [X] T009 [US2] Implement `cnf_stretto` (groups in the same voice order, entries 0/-3/-6 steps after the implementation finding recorded in spec Clarifications, free remainder, end rule) in `src/generators/canonic_forms.cpp` (FR-007)
- [X] T010 [US2] Implement `cnf_fugal_exposition` (subject, answer -3, countersubject, third entry -7 with countersubject -4, free close, end rules) in `src/generators/canonic_forms.cpp` (FR-008)

## Phase 5: User Story 3 - Errors (P2)

- [X] T011 [US3] Typed errors `canon.infeasible` (register < 24, bars < 4, exhausted bound) and `canon.unknown_strategy` in `src/generators/canonic_forms.cpp` (FR-009)

## Phase 6: Integration and polish

- [X] T012 Append `canonic::registerCanonicFormStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `183 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md` and README.md line ~75 (FR-010)
- [X] T013 Verify the catalog fixture diff is append-only (count line plus six new entries) in `docs/catalog/fixtures.json` (SC-004)
- [X] T014 Debug/Release/core builds and CTest with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-230/`
- [X] T015 Commit `feat(mg-230): ...` (no attribution lines)

## Dependencies

Serial T001 -> T015 (one source file and one test file). T002/T003 precede T004; T005-T011 follow the red phase.

## Parallel opportunities

None worth splitting: all implementation lives in one module and one test file.

## Implementation strategy

MVP = engine + delayed canon (US1), then the remaining canons, then stretto and exposition (US2), then errors, integration and gates.

## Phase 7: Convergence

- [X] T016 Assert in the exposition oracle of `tests/unit/test_canonic_forms.cpp` that voices 1 and 2 end on tonic-triad tones per Spec Clarifications (end rule) / FR-008 (partial)
