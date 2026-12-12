# Tasks: Expression strategies shape the notes of an existing part

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [ ] T001 [US1] Declare `shapeExpression` in `include/midigenesis/generators/expression_generation.h` (contract)
- [ ] T002 [US1] Implement it in `src/generators/textures/expression_generation.cpp`, leaving `expressionStrategy` and the registration untouched (FR-001..FR-006)
- [ ] T003 [P] [US1] Write `tests/core_standalone/expression_shaping_check.cpp` (quickstart) and register `backlog.cap_0180.ac02_expression_shapes_existing_notes` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [ ] T004 Post requests (command/tool, follow-up kinds, audit rows) in docs/lab/macos.md
- [ ] T005 Build both macOS trees with warnings as errors
- [ ] T006 Read the whole diff
- [ ] T007 Deferred to the owner's final test run: run the test; until then "written, not run"
