# Tasks: Engine control-response report

**Tests**: written and compiled, never run (owner 2026-12-12). T008 is the deferred run.

- [X] T001 [US1] Declare the report types and functions in `include/midigenesis/generators/control_response.h`
- [X] T002 [US1] Implement `controlResponse`, `controlResponseLines` in `src/generators/control_response.cpp` (FR-001, FR-002)
- [X] T003 [US2] Implement `chordResponsiveness` in `src/generators/control_response.cpp` (FR-004)
- [X] T004 [US2] Declare `CounterpointRuleReport`, `counterpointRules` in `include/midigenesis/theory/theory.h`; implement in `src/theory/voice_counterpoint_instruments.cpp` (FR-003)
- [X] T005 [P] Write `tests/core_standalone/control_response_check.cpp`; register the six `backlog.cap_0183.*` tests in `tests/generators/CMakeLists.txt`
- [X] T006 Post requests (CLI/GUI display, audit rows) in docs/lab/macos.md
- [X] T007 Build both macOS trees with warnings as errors; read the whole diff
- [ ] T008 Deferred to the owner's final test run: run the six tests; until then "written, not run"
