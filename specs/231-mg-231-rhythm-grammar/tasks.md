# Tasks: MG-231 Rhythm grammar

**Input**: `specs/231-mg-231-rhythm-grammar/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-231`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_rhythm_grammar.cpp`: note reader (layer by register half, accent by velocity >= 100 / 80-99 / < 80), exact rational fixture comparison (onset x den == num x bar + barStart x den), figure == notes (FR-001), shared checks (pulse grid FR-002, diatonic, register, no overlap within a layer), registry contracts (category `rhythm`, `variant` [0, 2]), typed errors (1 bar, register 60-80, unknown id, variant 3 rejected) (FR-010), read-only locked chords, baseline fingerprints (FR-011)
- [X] T003 Add hand-written rational onset/accent fixtures for variants 1 and 2 of all seven strategies in 4/4, 3/4 and 6/8 (SC-001), the seven grammar properties on rendered notes over 5 seeds x 4 contexts with >= 2 distinct outputs (SC-002) and the matrix against the other strategies and `additive_meter_riff`, `motif_metric_displacement`, `hocket`, `polyrhythm_layers`, `motif_metric_reinterpretation` (SC-003) in `tests/unit/test_rhythm_grammar.cpp`
- [X] T004 Build and record the failing build in `.autonomy/evidence/MG-231/red-phase-build.log` (exit code included)
- [X] T005 Declare `RhythmEvent` (duration > 0, layer 0/1, accent 0..2), `RhythmFigure`, constants, `rhythmFigure`, `registerRhythmGrammarStrategies` in `include/midigenesis/generators/rhythm_grammar.h` per contracts/rhythm-grammar-api.md
- [X] T006 Implement setup (pulse grid, errors), pitch choice per layer and rendering (velocities 68/92/112) in `src/generators/rhythm_grammar.cpp`

## Phase 3: User Story 1 - Grouping and metre play (P1)

- [X] T007 [US1] Implement `rg_additive_grouping` and `rg_metric_displacement` in `src/generators/rhythm_grammar.cpp` (FR-003, FR-004)
- [X] T008 [US1] Implement `rg_hemiola` and `rg_cross_rhythm` in `src/generators/rhythm_grammar.cpp` (FR-007, FR-008)

## Phase 4: User Story 2 - Interlocking and density (P1)

- [X] T009 [US2] Implement `rg_complementary`, `rg_hocket` and `rg_alternating_density` in `src/generators/rhythm_grammar.cpp` (FR-005, FR-006, FR-009)

## Phase 5: User Story 3 - Errors (P2)

- [X] T010 [US3] Typed errors `rhythm.infeasible` / `rhythm.unknown_strategy` and bounded redraw fallback in `src/generators/rhythm_grammar.cpp` (FR-010)

## Phase 6: Integration and polish

- [X] T011 Append `rgram::registerRhythmGrammarStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `190 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-011)
- [X] T012 Verify the catalog fixture diff is append-only in `docs/catalog/fixtures.json` (SC-004)
- [X] T013 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-231/`
- [X] T014 Commit `feat(mg-231): ...` (no attribution lines)

## Dependencies

Serial T001 -> T014; T002-T004 before T005-T010.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = additive grouping with fixtures, then the other strategies story by story, then integration and gates.
## Phase 7: Convergence

- [X] T015 Assert exact velocities 68/92/112 per accent level in `tests/unit/test_rhythm_grammar.cpp` per FR-001 (partial)
- [X] T016 Add the 3N/8..5N/8 layer-0 size bound to the complementary property in `tests/unit/test_rhythm_grammar.cpp` per FR-005 (partial)
