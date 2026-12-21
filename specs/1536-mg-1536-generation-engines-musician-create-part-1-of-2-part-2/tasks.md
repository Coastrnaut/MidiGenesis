# Tasks: Expression strategies shape the notes of an existing part

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [X] T001 [US1] Declare `shapeExpression` in `include/midigenesis/generators/expression_generation.h` (contract)
- [X] T002 [US1] Implement it in `src/generators/textures/expression_generation.cpp`, leaving `expressionStrategy` and the registration untouched (FR-001..FR-006)
- [X] T003 [P] [US1] Write `tests/core_standalone/expression_shaping_check.cpp` (quickstart) and register `backlog.cap_0180.ac02_expression_shapes_existing_notes` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [X] T004 Post requests (command/tool, follow-up kinds, audit rows) in docs/lab/macos.md
- [X] T005 Build both macOS trees with warnings as errors
- [X] T006 Read the whole diff
- [x] T007 Deferred to the owner's final test run: run the test; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring and controls (lead 2026-12-12 19:43 EST)

- [X] T008 `ex::expressionControls` (tempo map, CC64 sustain pedal, CC11 expression; opt-in) in `include/midigenesis/generators/expression_generation.h` / `src/generators/textures/expression_generation.cpp`
- [X] T009 `midigenesis shape` (`src/cli/main.cpp`, `docs/cli/README.md`); MCP `generator.run` `shape_notes` and `controls`, outputs `tempo_map`/`control_changes` (`src/mcp/tools/generator_tools.cpp`; catalog row updated)
- [X] T010 Tests (written and compiled, not run): part 5 of `backlog.cap_0180.ac02_expression_shapes_existing_notes`, `cli.shape_expression` (`tests/cli/shape_expression.cmake`), slot `shapeNotesWithControls` in `test_mcp_generators`

## Phase 3: Convergence

- [X] T011 CRITICAL: in `src/cli/main.cpp` `cmdShape`, refuse a locked track (`shape.locked`, exit 5, nothing written), keep every locked note exactly as given, and refuse `--tempo-map` when the song has a locked section (`shape.locked_section`, exit 5), per Constitution (locks before every mutation) and amendment 001 FR-008 (missing)
- [X] T012 Add the three lock cases to `tests/cli/shape_expression.cmake` (locked track exits 5 with no file; a locked note keeps velocity, start and duration; --tempo-map with a locked section exits 5), written, not run, per amendment 001 FR-008 (missing)
- [X] T013 Print a note on standard error when controls are asked for on a MIDI input ("a MIDI file keeps no record of this run; shape the project to guard against a second run"), per amendment 001 MIDI files (missing)
