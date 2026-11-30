# Tasks: MG-223 Motivic transformation library

**Input**: `specs/223-mg-223-motivic-transformation-library/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-223`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_motif_transforms.cpp`: hand-computed reference fixtures for all 12 transforms on degrees 0,2,1,4 / onsets 0,480,720,960 / durations 480,240,240,960 / span 1920 (SC-001); lock-aware fixtures with the third note locked (US2, FR-008); identities on 50 seeded random motifs (FR-009, SC-002); failure codes `motif.invalid`, `motif.bad_param`, `motif.inexact`, `motif.too_short`, `motif.locked` (Edge Cases); 12x18 distinctness matrix including the six existing transforms (SC-003); 12 strategies x 5 seeds x 5 contexts with the second statement equal to the transform of the seed (US3, SC-004); baseline fingerprints (FR-011)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-223/red-phase-build.log`

## Phase 3: User Story 1 - Named transforms (P1)

- [X] T004 [US1] Declare `FigureNote` (degree; onset >= 0; duration >= 1; velocity 1..127; locked), `Figure` (sorted, non-overlapping, inside span > 0), transforms and `TransformInfo` in `include/midigenesis/generators/motif_transforms.h`
- [X] T005 [US1] Implement validation, `fromMotif`, `place` and the twelve transforms with exact tick arithmetic in `src/generators/motif_transforms.cpp`

## Phase 4: User Story 2 - Locks (P1)

- [X] T006 [US2] Implement the lock guard (locked input note must reappear identically, else `motif.locked`) and skip-locked behaviour for pitch/dynamics transforms in `src/generators/motif_transforms.cpp`

## Phase 5: User Story 3 - Strategies (P2)

- [X] T007 [US3] Implement `registerMotifTransformStrategies` (12 `motif_*` strategies, bar-aligned alternating statements, `length` [4,6]) in `src/generators/motif_transforms.cpp`
- [X] T008 [US3] Append the registration call in `src/generators/catalog.cpp`

## Phase 6: User Story 4 - Distinctness and history (P1)

- [X] T009 [US4] Regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md` with `catalog_tool`; diff shows only additions and totals
- [X] T010 [US4] Update `cli.catalog` to `137 strategies` in `tests/CMakeLists.txt`

## Phase 7: Polish

- [X] T011 Debug/Release/core builds and CTest with logs in `.autonomy/evidence/MG-223/`
- [X] T012 Commit `feat(mg-223): ...`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 (serial: shared files and build).

## Implementation strategy

MVP = US1 + US2 (transform library with locks), then strategies and fixtures.

## Phase 8: Convergence

- [X] T013 CRITICAL: escalate the stale studio assertion `engineCount() == 118` (tests/gui/test_studio.cpp:316, outside write scope; actual 137) in `.autonomy/evidence/MG-223/notes.txt` and the final report per Constitution V (contradicts)
- [X] T014 Add single-note motif cases (rotations, interpolation, progressive rhythm, reinterpretation are identities; recombine with splitB >= 1 on a one-note second motif is `motif.bad_param`) to `tests/unit/test_motif_transforms.cpp` per spec Edge Cases (partial)
