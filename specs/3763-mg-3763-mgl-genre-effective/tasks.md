# Tasks: GENRE in MGL changes generation (MG-3763)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/genre-default-note.md
**Tests**: requested (planted plans, hash, notes).

## Phase 1: Setup

- [x] T001 Record the MIDI SHA-256 of the planted no-GENRE plans with the pre-change build (`mgl compile`, build of main 8fcaf315bb) as constants in tests/cli/mgl_genre.cmake: plain.mgl (BASS bass_octave) ac7e695b6c281cb1b3414439c2ba10850bda494d3a3c6091b429f42a08f7183d; open.mgl (BASS and GTR with a role only, KEYS comp_ostinato synth_pad) eee8e8a71ed664728f4260fe6fa463df2837c63d37928668b8afff3142bbbf02

## Phase 2: Foundational

- [x] T002 Register `mgl.compile.genre_default` (severity note) in src/mgl/diagnostic_registry.cpp and give it a census seed in src/mgl/diagnostic_census.cpp (or an unreachable note if the census cannot seed it)

## Phase 3: User Story 1 - GENRE fills open tracks (P1)

Independent test: the planted funk plan compiles with programs 33 and 27 and four notes.

- [x] T003 [US1] applyGenreDefaults (role from ROLE else INSTRUMENT; first RoleSpec of the role; engine only for tracks with no ENGINE, THEME or IN ENGINE/THEME; instrument only with no INSTRUMENT and no PROGRAM and a named preset instrument) in src/mgl/compiler.cpp
- [x] T004 [US1] compileImpl compiles the filled copy and writes the notes in plan order (ENGINE before INSTRUMENT) in src/mgl/compiler.cpp
- [x] T005 [US1] Cases funk fill, PROGRAM 38 kept, ENGINE kept, KEYS untouched, drums engine only, industrial_metal GENRE in tests/core_standalone/mgl_genre_defaults_check.cpp; register core.mgl_genre_defaults_mg3763 in tests/mgl/CMakeLists.txt (where the mgl core checks are registered)

## Phase 4: User Story 2 - unknown or ineffective GENRE reported (P2)

- [x] T006 [US2] The unrealized GENRE note only when nothing was filled (src/mgl/compiler.cpp: the note reportUnrealized writes is dropped when a field was filled); cases "nothing filled keeps the note" and "GENRE FUNKK refused with did you mean funk" in tests/core_standalone/mgl_genre_defaults_check.cpp

## Phase 5: User Story 3 - no-GENRE plans unchanged (P1)

- [x] T007 [US3] No-GENRE planted plan hashes equal T001's constants and their compiles print no genre note (diagnostics unchanged) in tests/cli/mgl_genre.cmake

## Phase 6: Polish

- [x] T008 Update tests/cli/mgl_genre.cmake (MG-1396 "changes no byte" becomes: notes identical, program from the preset, genre_default notes printed)
- [x] T009 GENRE wording in src/mgl/coverage.cpp and src/mgl/examples.cpp; regenerate tests/resources/generated/reference/mgl/coverage-matrix.md and model-reference.md; update tests/unit/test_mgl_coverage.cpp if its GENRE case asserts "no note changes"
- [x] T010 Build and run core.mgl_genre_defaults_mg3763, cli.mgl_genre, cli.mgl_coverage_drift, cli.mgl_examples_drift, the mgl diagnostic census tests and the cli/mcp mgl suites

## Dependencies

T001 before T003. T002 before T004. US1 before US2 (same function). T008/T009 after T004.

## Implementation strategy

MVP = US1 + US3; then US2 and the documentation.

## Phase 7: Convergence

- [x] T011 Reconcile the PATCH exclusion of src/mgl/compiler.cpp applyGenreDefaults (a track a PATCH writes is not given the preset engine) with the spec: state it in FR-001 and the edge cases, or drop it from the code, per FR-001 (unrequested)
