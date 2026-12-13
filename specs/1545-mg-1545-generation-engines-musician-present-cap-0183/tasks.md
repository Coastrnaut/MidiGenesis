# Tasks: Engine control-response report

**Tests**: written and compiled, never run (owner 2026-12-12). T008 is the deferred run.

- [ ] T001 [US1] Declare the report types and functions in `include/midigenesis/generators/control_response.h`
- [ ] T002 [US1] Implement `controlResponse`, `controlResponseLines` in `src/generators/control_response.cpp` (FR-001, FR-002)
- [ ] T003 [US2] Implement `chordResponsiveness` in `src/generators/control_response.cpp` (FR-004)
- [ ] T004 [US2] Declare `CounterpointRuleReport`, `counterpointRules` in `include/midigenesis/theory/theory.h`; implement in `src/theory/voice_counterpoint_instruments.cpp` (FR-003)
- [ ] T005 [P] Write `tests/core_standalone/control_response_check.cpp`; register the six `backlog.cap_0183.*` tests in `tests/generators/CMakeLists.txt`
- [ ] T006 Post requests (CLI/GUI display, audit rows) in docs/lab/macos.md
- [ ] T007 Build both macOS trees with warnings as errors; read the whole diff
- [ ] T008 Deferred to the owner's final test run: run the six tests; until then "written, not run"
