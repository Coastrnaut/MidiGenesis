# Tasks: MG-235 Accompaniment textures

**Input**: `specs/235-mg-235-accompaniment-textures/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-235`) and create `specs/235-mg-235-accompaniment-textures/`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_accompaniment_textures.cpp`: five contexts (D minor 4/4 48-84, E major 3/4, D minor 6/8, a 24-semitone register 48-72, G major without harmony), independent pulse/zone helpers, generic checks (span, register, chord tone at onset, half-pulse grid, "simultaneous notes have distinct pitches", velocity 1..127) (FR-001, SC-001), registry contracts (category `accompaniment`, roles Piano first), typed errors (1 bar, span 23, unknown id) (FR-009), locked chords read only, baseline fingerprints (FR-010)
- [X] T003 Add six stroke-layout properties (FR-003..FR-008), 6 x 5 seeds x 5 contexts with >= 2 distinct outputs, and the matrix against the other strategies and `comp_block`, `comp_broken`, `comp_ostinato`, `comp_comping`, `comp_alberti` (SC-002) in `tests/unit/test_accompaniment_textures.cpp`
- [X] T004 Build and record the failing build in `.autonomy/evidence/MG-235/red-phase-build.log` (exit code included)
- [X] T005 Declare constants, `accompanimentTexture`, `registerAccompanimentTextureStrategies` in `include/midigenesis/generators/accompaniment_textures.h` per contracts/accompaniment-textures-api.md
- [X] T006 Implement pulse grid, zones ("low zone [low, mid), high zone [mid, high]"), voicing windows, validation and errors in `src/generators/accompaniment_textures.cpp` (FR-001, FR-002, FR-009)

## Phase 3: User Story 1 - Idiomatic patterns (P1)

- [X] T007 [US1] Implement `at_stride` and `at_ragtime_alternating` in `src/generators/accompaniment_textures.cpp` (FR-003, FR-004)
- [X] T008 [US1] Implement `at_waltz` in `src/generators/accompaniment_textures.cpp` (FR-005)

## Phase 4: User Story 2 - Developing and responsive textures (P1)

- [X] T009 [US2] Implement `at_ostinato_development` in `src/generators/accompaniment_textures.cpp` (FR-006)
- [X] T010 [US2] Implement `at_broken_contrary` and `at_sparse_comping_response` in `src/generators/accompaniment_textures.cpp` (FR-007, FR-008)

## Phase 5: User Story 3 - Failures, repertoire, history (P1)

- [X] T011 [US3] Append `accomp::registerAccompanimentTextureStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `214 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `at_*` entries and the count line, and that `specs/235-mg-235-accompaniment-textures/research.md` names no piece or performer (SC-003)

## Phase 6: Polish and evidence

- [X] T013 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-235/`
- [X] T014 Commit `feat(mg-235): ...` (no attribution lines)

## Dependencies

Serial T001 -> T014; T002-T004 before T005-T010; T011 after all strategies.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = grid + zones + stride, then the other textures, then integration and gates.

## Phase 7: Convergence

- [X] T015 Assert chord strokes are consecutive high-zone chord tones and later stride bass strokes are root or fifth in `tests/unit/test_accompaniment_textures.cpp` per FR-002, FR-003 (partial)
- [X] T016 Assert each ostinato slot keeps its chord-tone index (same pitch for the same slot under the same chord) in `tests/unit/test_accompaniment_textures.cpp` per FR-006 (partial)
- [X] T017 Assert the broken-chord upper line moves up first in every bar (per-bar restart) in `tests/unit/test_accompaniment_textures.cpp` per FR-007 (partial)
