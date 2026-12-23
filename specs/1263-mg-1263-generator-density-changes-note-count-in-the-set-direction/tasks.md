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

- [X] T005 [US2] Build; run regression.x1_census, golden, discovery-lab and param tests; confirm byte-identical output with the default (run deferred to the final test run: the feature's own tests passed on 2026-12-12 before main and integ/build-1000 were merged in; not run on the merged tree) (met: regression.x1_census with its recorded hashes, regression.x1_census_negative, cli.r6_parity_golden, core.secret_scan_golden, catalog.discovery_lab, catalog.f08_params, catalog.mg3645_params, cli.r6_param_integrity, core.chord_aware_engines, cli.density_level_direction passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Phase 5: Polish

- [X] T006 Add the audit row for `cli.density_level_direction` to tests/test-audit.tsv; run `^(governance|docs)\.` (run deferred to the final test run: audit row not written (it needs the ctest listing) and checks not run) (met: tests/test-audit.tsv:2512; all 322 governance and docs tests of the gate on 2545c2dbc6 passed, judged by the independent reader 2026-12-23)

## Phase 6: Review follow-up

- [X] T007 Tell a level that is left out from an explicit 0: default -1 = off, 0 = one step per beat (src/generators/catalog.cpp, melody.cpp, generators.h); the generator browser keeps the fraction of an opt-in parameter that is not whole-numbered (src/gui/generator_browser.cpp); cases in `cli.density_level_direction` (written, not run)

## Dependencies

T002 before T003-T004; T001 can be written first (fails until T004). MVP: all phases (small feature).
