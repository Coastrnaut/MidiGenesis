# Tasks: MG-229 Counterpoint expansion

**Input**: `specs/229-mg-229-counterpoint-expansion/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-229`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_counterpoint_expansion.cpp` with an independent rule checker over the API voices: union == rendered notes (FR-001); playable range (FR-002: diatonic, voice ranges, ambitus <= 16, melodic intervals non-zero, no tritone, <= 8 or 12); independence (FR-003: no crossing except statement ends, <= 19 apart, no parallel perfects at structural sonorities, similar run <= 3); cadence frame (FR-004); the seven style rules FR-005..FR-011 including passing/neighbour dissonance and suspension resolution; 7 x 5 seeds x 4 contexts with seed variety (SC-001); rule matrix (SC-002); typed errors (60-80 register, 3 bars, 5-bar invertible, unknown id) (SC-003); context chords unchanged; registry contracts; timing; baseline fingerprints (SC-004)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-229/red-phase-build.log`

## Phase 3: User Story 1 - Species (P1)

- [X] T004 [US1] Declare `VoiceNote` ("duration > 0"), `TwoVoices`, constants, `counterpointVoices`, `registerCounterpointExpansionStrategies` in `include/midigenesis/generators/counterpoint_expansion.h` per contracts/counterpoint-expansion-api.md
- [X] T005 [US1] Implement setup (ranges, tonic), the lower-line search, rhythm events and the upper-voice search with shared rules in `src/generators/counterpoint_expansion.cpp`
- [X] T006 [US1] Implement second, third, fourth species and florid in `src/generators/counterpoint_expansion.cpp`

## Phase 4: User Story 2 - Techniques (P1)

- [X] T007 [US2] Implement invertible at the octave, strict contrary motion and rhythmic imitation in `src/generators/counterpoint_expansion.cpp`

## Phase 5: User Story 3 - Errors (P2)

- [X] T008 [US3] Typed errors `counterpoint.infeasible` (register, bars, invertible length, search bound) and `counterpoint.unknown_strategy` in `src/generators/counterpoint_expansion.cpp`

## Phase 6: Integration and polish

- [X] T009 Append `cpx::registerCounterpointExpansionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `177 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md` and `docs/guides/tutorial.md`
- [X] T010 Debug/Release/core builds and CTest with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-229/`
- [X] T011 Commit `feat(mg-229): ...` (no attribution lines)

## Dependencies

Serial T001 -> T011 (one source file).

## Implementation strategy

MVP = shared rules + second species, then the other species, then the techniques, then errors.
