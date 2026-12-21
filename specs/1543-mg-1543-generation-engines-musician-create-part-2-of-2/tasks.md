# Tasks: Seed notes, verse theme reuse and an independent bass line

**Tests**: written and compiled, never run (owner 2026-12-12). T011 is the deferred run.

## Phase 1: User Story 1 (P1) seed notes

- [X] T001 [US1] Declare `isPitchedEngine`, `seedIndependenceNote` in `include/midigenesis/generators/math.h`; implement in `src/generators/catalog.cpp`
- [X] T002 [P] [US1] Write `tests/core_standalone/seed_note_check.cpp`; register `backlog.cap_0181.ac01_engine_seed_sensitivity_reported` (timeout 900)

## Phase 2: User Story 2 (P1) verse theme reuse

- [X] T003 [US2] Add `reuseTheme` to `ComposeRequest` in `include/midigenesis/generators/song.h`; post-step in `src/generators/song.cpp`
- [X] T004 [P] [US2] Write `tests/core_standalone/verse_theme_reuse_check.cpp`; register `backlog.cap_0181.ac02_verse_theme_restated_and_refit`

## Phase 3: User Story 3 (P2) independent bass

- [X] T005 [US3] Declare and implement `bassint::independentBassLine` in `include/midigenesis/generators/bass_interaction.h` and `src/generators/textures/bass_interaction.cpp`
- [X] T006 [P] [US3] Write `tests/core_standalone/independent_bass_check.cpp`; register `backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only`

## Phase 4: Requests and polish

- [X] T007 Post requests (seed note display, theme-reuse switch, bass request, audit rows) in docs/lab/macos.md
- [X] T008 Build both macOS trees with warnings as errors
- [X] T009 Read the whole diff (default compose route untouched)
- [X] T010 Record MG-1538 as merged here in the report
- [x] T011 Deferred to the owner's final test run: run the three tests; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T012 `midigenesis generate --reuse-theme --independent-bass` (`src/cli/main.cpp`), opt-in `ComposeRequest::independentBass` in the song engine, package request fields `reuseTheme`/`independentBass` written only when on (`src/export/package.cpp`); seed note in `midigenesis catalog <id>` and MCP `generator.describe`; `docs/cli/README.md`
- [X] T013 Spec amendment: AC-2 as built (strong beats re-fitted, off-beats kept, with the reason); `restateSection` factored out of `composeSong` (same notes) and tested on chords that really differ
- [X] T014 Tests (written and compiled, not run): `cli.generate_song_switches` (`tests/cli/generate_song_switches.cmake`), slot `describeSeedNote` in `test_mcp_generators`, parts 6-7 of `backlog.cap_0181.ac02_verse_theme_restated_and_refit`
