# Tasks: Engine control-response report

**Tests**: written and compiled, never run (owner 2026-12-12). T008 is the deferred run.

- [X] T001 [US1] Declare the report types and functions in `include/midigenesis/generators/control_response.h`
- [X] T002 [US1] Implement `controlResponse`, `controlResponseLines` in `src/generators/control_response.cpp` (FR-001, FR-002)
- [X] T003 [US2] Implement `chordResponsiveness` in `src/generators/control_response.cpp` (FR-004)
- [X] T004 [US2] Declare `CounterpointRuleReport`, `counterpointRules` in `include/midigenesis/theory/theory.h`; implement in `src/theory/voice_counterpoint_instruments.cpp` (FR-003)
- [X] T005 [P] Write `tests/core_standalone/control_response_check.cpp`; register the six `backlog.cap_0183.*` tests in `tests/generators/CMakeLists.txt`
- [X] T006 Post requests (CLI/GUI display, audit rows) in docs/lab/macos.md
- [X] T007 Build both macOS trees with warnings as errors; read the whole diff
- [x] T008 Deferred to the owner's final test run: run the six tests; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T009 `controlResponseJson`, `chordResponsivenessJson`, `controlEffectNames` (`include/midigenesis/generators/control_response.h`, `src/generators/control_response.cpp`)
- [X] T010 `midigenesis catalog <id> --control/--values/--declares/--chord-response/--chord-shift` (`src/cli/main.cpp`, `docs/cli/README.md`); MCP `generator.describe` control and chord inputs, `melody.counterpoint` `show_rules` (`src/mcp/tools/`); catalog rows and boundary rows
- [X] T011 Tests (written and compiled, not run): `cli.catalog_control_response` (`tests/cli/catalog_control_response.cmake`), slots `describeControlAndChordResponse` (`test_mcp_generators`) and `counterpointShowRules` (`test_mcp_melody`)
