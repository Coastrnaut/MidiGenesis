# Tasks: Harmonize tool for AI sessions

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/melody-harmonize.md](contracts/melody-harmonize.md)

## Phase 1: Foundation

- [x] T001 Move the steps of the command into one shared function in `include/midigenesis/generators/harmonize.h` and `src/generators/harmonize.cpp`; the command in `src/cli/main.cpp` calls it with unchanged output (FR-002, FR-005, FR-007)

## Phase 2: User Story 1 (P1), ask an assistant for chords

**Goal**: the tool proposes what the command writes. **Independent test**: `mcp.melody_harmonize`.

- [x] T002 [US1] Write the test in `tests/core_standalone/mcp_melody_harmonize_check.cpp` and register it as `mcp.melody_harmonize` in `tests/cli/CMakeLists.txt`: same song, tool against the real command, three option sets, open song unchanged, planted "writes at once" and planted "other chords" (FR-002, FR-003, FR-006, SC-001, SC-002)
- [x] T003 [US1] Add the tool in `src/mcp/tools/melody_tools.cpp` and name it in `src/mcp/write_class.cpp` (FR-001, FR-003, FR-004, FR-006, FR-008, FR-009)

## Phase 3: User Story 2 (P2), refusals

**Goal**: a wrong request says why and stores nothing. **Independent test**: the refusal cases of the same test.

- [x] T004 [US2] Refusal cases in `tests/core_standalone/mcp_melody_harmonize_check.cpp`: unknown and ambiguous track, drum track, empty track, taken name, no channel, stale revision, missing permission; the number of candidates stays the same (FR-004, FR-005, SC-003)

## Phase 4: Records and proof

- [x] T005 Text and count (101 to 102) in `docs/mcp/README.md` and `README.md`
- [x] T006 Hand-kept lists: `tests/ai/boundary/free-text-fields.tsv`, `tests/governance/gate_core_step/core-step-dropped-tests.tsv`, lists of tools in tests
- [x] T007 Build; regenerate `tests/resources/generated/mcp/tool-catalog.md`, `tests/fixtures/mcp/interop/tools.catalog.txt`, `tests/cli/studio/toolsafety/census.golden.json` and the interface index, and list every changed value Done 2026-12-21: `melody.harmonize` added to each; tool contracts 101 to 102; no older value changed.
- [x] T008 Run `mcp.melody_harmonize`, `cli.harmonize` and the CLI, MCP and studio suites; record results Done 2026-12-21: both pass; the CLI, MCP, studio, catalogue, engine and replay tests pass (629 tests, one skipped: mcp.export_musicxml_xsd).

## Dependencies

T001 before T003. T002 before T003. T004 after T002. T005 and T006 after T003. T007 and T008 last, with a build token.

## Implementation strategy

User Story 1 is the smallest useful part. User Story 2 uses the same test program.
