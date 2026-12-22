# Tasks: Generator density changes note count in the set direction (MG-1263)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/density-level.md, quickstart.md

## Phase 1: Setup

- [X] T001 Write the CLI test tests/cli/density_level.cmake (preview seed 1, 8 bars, each of the six contour strategies at density_level 0.2/0.4/0.6/0.8; 0.6 > 0.4 strictly, non-decreasing over the sweep; MGL contour_arch at 0.4 and 0.6; pass line `density_level_direction: OK 6 strategies`) and register `cli.density_level_direction` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `double densityLevel = 0` to PhraseSpec in include/midigenesis/generators/generators.h (0 = off; range 0..1)

## Phase 3: User Story 1 - A density level moves the note count (P1)

**Independent test**: `cli.density_level_direction` passes.

- [X] T003 [US1] In src/generators/melody.cpp generatePhrase: when densityLevel > 0, n = 1 + 3L, k = floor(n), f = n - k; beat j plays k+1 steps when floor((j+1)f) > floor(jf), else k; capped at 4; otherwise the existing notesPerBeat path unchanged
- [X] T004 [US1] Add opt-in ParamSpec kDensityLevel {"density_level", 0, 1, 0, ..., integer false, optIn true} to the six contour strategies and pass it into PhraseSpec in src/generators/catalog.cpp

## Phase 4: User Story 2 - Existing songs do not change (P1)

**Independent test**: X1 census, golden tests, MG-653/MG-621 tests pass unchanged.

- [X] T005 [US2] Build; run regression.x1_census, golden, discovery-lab and param tests; confirm byte-identical output with the default (passed on the merged tree in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped): `regression.x1_census`, `cli.r6_parity_golden`, `catalog.discovery_lab`, `cli.r6_param_integrity`, `gen.census_digests`)

## Phase 5: Polish

- [X] T006 Add the audit row for `cli.density_level_direction` to tests/test-audit.tsv; run `^(governance|docs)\.` (the row is AUDIT-02508; the checks passed in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped); only `governance.r6_corpus_census` was skipped, because its input is not there)

## Phase 6: Review follow-up

- [X] T007 Tell a level that is left out from an explicit 0: default -1 = off, 0 = one step per beat (src/generators/catalog.cpp, melody.cpp, generators.h); the generator browser keeps the fraction of an opt-in parameter that is not whole-numbered (src/gui/generator_browser.cpp); cases in `cli.density_level_direction` (written, not run)

## Dependencies

T002 before T003-T004; T001 can be written first (fails until T004). MVP: all phases (small feature).
