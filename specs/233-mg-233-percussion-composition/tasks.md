# Tasks: MG-233 Percussion composition

**Input**: `specs/233-mg-233-percussion-composition/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-233`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_percussion_composition.cpp`: independent GM table (17 names -> keys) compared with `kitMap()` and with `gm::` constants for shared keys (FR-001, SC-003); per-strategy key sets, keys in 35..81, onsets on the step grid, durations step / 2, velocity 1..127, one hit per key per step (FR-002, SC-001); Drums-role track -> `assignChannels` -> channel index 9; registry contracts (category `drums`, roles Drums first); typed errors (1 bar, register 60-91, unknown id) (FR-009); baseline fingerprints (FR-010)
- [X] T003 Add the six structural properties read from notes, 6 x 5 seeds x 4 contexts with >= 2 distinct outputs, and the matrix against the other strategies and `drums_breakbeat`, `drums_rock`, `euclid_drum_layers` (SC-002) in `tests/unit/test_percussion_composition.cpp`
- [X] T004 Build and record the failing build in `.autonomy/evidence/MG-233/red-phase-build.log` (exit code included)
- [X] T005 Declare `KitEntry`, `kitMap`, constants, `percussionHits`, `registerPercussionCompositionStrategies` in `include/midigenesis/generators/percussion_composition.h` per contracts/percussion-composition-api.md
- [X] T006 Implement the kit map, step grid, hit set and rendering ("duration step / 2", "at most one hit per key per step") and errors in `src/generators/percussion_composition.cpp`

## Phase 3: User Story 1 - Phrase-level drum writing (P1)

- [X] T007 [US1] Implement `pc_call_response` and `pc_tom_fill` in `src/generators/percussion_composition.cpp` (FR-003, FR-004)
- [X] T008 [US1] Implement `pc_breakbeat_variation`, `pc_ostinato_development` and `pc_phrase_boundary_fills` in `src/generators/percussion_composition.cpp` (FR-006..FR-008)

## Phase 4: User Story 2 - Brush-inspired texture (P2)

- [X] T009 [US2] Implement `pc_brush_accents` in `src/generators/percussion_composition.cpp` (FR-005)

## Phase 5: User Story 3 - Failures and GM mapping (P1)

- [X] T010 [US3] Typed errors `percussion.infeasible` / `percussion.unknown_strategy` and the exposed kit map in `src/generators/percussion_composition.cpp` (FR-001, FR-009)

## Phase 6: Integration and polish

- [X] T011 Append `perc::registerPercussionCompositionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `202 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 Verify the catalog fixture diff is append-only in `docs/catalog/fixtures.json` (SC-004)
- [X] T013 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-233/`
- [X] T014 Commit `feat(mg-233): ...` (no attribution lines)

## Dependencies

Serial T001 -> T014; T002-T004 before T005-T010.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = kit map + step grid + call-response, then the other strategies, then integration and gates.
## Phase 7: Convergence

- [X] T015 Assert non-decreasing fill velocities in phrase-final bars in `tests/unit/test_percussion_composition.cpp` per FR-008 (partial)
- [X] T016 Assert ghost-snare velocities 30-40 on odd steps of varied breakbeat bars in `tests/unit/test_percussion_composition.cpp` per FR-006 (partial)
