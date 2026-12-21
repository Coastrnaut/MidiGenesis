# Tasks: Pad and bass degeneracy guard

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

- [X] T001 [US1] Declare `PadBassFinding`, `padBassFindings`, `guardPadBassLine`, `ComposeRequest::guardPadBass` in `include/midigenesis/generators/song.h`
- [X] T002 [US1] Implement them and the opt-in step in `composeSong` in `src/generators/song.cpp` (FR-001..FR-005)
- [X] T003 [P] [US1] Write `tests/core_standalone/pad_bass_guard_check.cpp`; register `backlog.cap_0182.ac02_pad_bass_degeneracy_guard` in `tests/generators/CMakeLists.txt`
- [X] T004 Post requests (AC-1 to the GUI lane, default decision, switch, audit rows) in docs/lab/macos.md
- [X] T005 Build both macOS trees with warnings as errors
- [X] T006 Read the whole diff (default route untouched)
- [x] T007 Deferred to the owner's final test run: run the test; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T008 `midigenesis generate --guard-pad-bass` (`src/cli/main.cpp`) sets `ComposeRequest::guardPadBass`; the package request stores `guardPadBass` when on (`src/export/package.cpp`); `docs/cli/README.md` (landed with MG-1543's wiring commit 7d7383de4)
- [X] T009 Test `cli.generate_song_switches` covers `--guard-pad-bass` (exit 0, stored in the project); written and compiled, not run

## Phase: Default on (lead decision 2026-12-12 20:48 EST)

- [X] T010 `generate` on by default, `--no-guard-pad-bass` (`src/cli/main.cpp`, `docs/cli/README.md`); other composeSong callers keep the request default (off)
- [X] T011 MCP `generator.run` and the run tools: `guard_pad_bass` (default true), Pad and Bass roles, pedal/drone exempt, provenance `pad_bass_guard` (`src/mcp/tools/generator_tools.cpp`); catalog and boundary rows
- [X] T012 Tests (written and compiled, not run): `cli.generate_song_switches` part 4; slot `TestMcpGenerators::padBassGuardByDefault`

## Phase: Second read (lead 2026-12-12 21:23 EST: off by default again, seven points)

- [X] T013 Defaults off again in `generate` and MCP, help and field text (`src/cli/main.cpp`, `src/mcp/tools/generator_tools.cpp`, `docs/cli/README.md`)
- [X] T014 `StrategyInfo::sustained` with `GeneratorRegistry::declareSustained` (`include/midigenesis/generators/math.h`, `src/generators/engines/math_engines.cpp`, `src/generators/catalog.cpp`); the guard checks the engine that played (`src/generators/song.cpp`)
- [X] T015 Pads judged by their whole chord (`padBassFindings`/`guardPadBassLine` `wholeChord`)
- [X] T016 Intended one-note parts: `ComposeRequest::oneNoteRiff`, `--one-note-riff`, MCP `one_note_riff`, packages (`src/export/package.cpp`)
- [X] T017 Repairs named: `ComposeReport::padBassRepairs`, `pad_bass_repair:` lines, MCP `pad_bass_repairs`
- [X] T018 Tests (written and compiled, not run): `pad_bass_guard_check` parts 7-10, `cli.generate_song_switches` part 4, `TestMcpGenerators::padBassGuardByDefault`
- [X] T019 Spec: the routes "never" does not cover yet

## Phase: Every route (amendment 004, 2026-12-21)

- [X] T020 Setting stored with the song and the track repair by spans (`include/midigenesis/generators/song.h`, `src/generators/song.cpp`)
- [X] T021 MGL compile, load, transaction and replay (`src/mgl/compiler.cpp`, `src/mgl/transaction.cpp`, `src/mgl/replay.cpp`, `src/orchestration/workbench.cpp`)
- [X] T022 Regenerate, scoped writes, new parts, pipeline, recipes, song from a source (`src/generators/edit.cpp`, `src/generators/pipeline.cpp`, `src/generators/recipes.cpp`, `src/arrange/`)
- [X] T023 Switches: command line (`src/cli/`), MCP `generator.apply` (`src/mcp/tools/generator_tools.cpp`), window (`src/gui/mainwindow.cpp`)
- [X] T024 Tests: `tests/core_standalone/pad_bass_routes_check.cpp`, `tests/cli/pad_bass_guard_routes.cmake`, `tests/unit/test_mcp_generators.cpp`, `tests/gui/test_pad_bass_guard_window.cpp`; planted failure on every route (R-001 to R-005)
- [X] T025 Help, `docs/cli/README.md`, spec, plan and contract

## Phase: On for new songs (amendment 005, 2026-12-21)

- [ ] T026 What a new song is, and the setting outside the revision id (`src/generators/song.cpp`, `src/mgl/transaction.cpp`)
- [ ] T027 Command line, workspace commands and loops (`src/cli/`, `src/cli_ws/ws_cli.cpp`, `src/orchestration/autonomy/`)
- [ ] T028 MCP `mgl.compile_candidate` and `workspace.create_song` (`src/mcp/`)
- [ ] T029 The window: menu switch, documents, brief, album and saved compose jobs (`src/gui/`)
- [ ] T030 Tests `backlog.cap_0182.ac02_new_songs_guarded`, `cli.pad_bass_guard_new_songs`, the changed routes, switches and window tests; planted failure per route
- [ ] T031 Old songs made by the build before the change replay with the same bytes; every changed golden listed with its reason
- [ ] T032 Help, `docs/cli/README.md`, spec and generated references
