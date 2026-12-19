# Tasks: transactional fill into the next section

**Input**: plan.md, spec.md, contracts/ in this folder. Tests are in scope (plan §Evidence).

## Phase 1: User Story 1 - write a fill (P1)

- [ ] T001 [US1] FillRequest, FillWindow, fillWindow(), fillTransaction() with codes mgl.fill.unknown_section, mgl.fill.no_bar_before, mgl.fill.bars (1..4) and mgl.fill.section_override in include/midigenesis/mgl/fill.h and src/mgl/fill.cpp
- [ ] T002 [US1] `mgl fill` (--track, --before, --seed, --bars, --strategy, --dry-run | --out-plan/--out-project) in src/cli/mgl_cli.cpp
- [ ] T003 [US1] Test mgl.arrange.fill_keeps_groove in tests/core_standalone/mgl_arrange_group_check.cpp; cli.mgl_fill_dry_run and cli.mgl_fill_first_section in tests/mgl/CMakeLists.txt

## Phase 2: User Story 2 - locks refuse (P1)

- [ ] T004 [US2] Locked-note refusal mgl.fill.locked naming the bar in src/mgl/fill.cpp
- [ ] T005 [US2] Test mgl.arrange.fill_lock_refused (note, track, section) in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 3: User Story 3 - exact undo (P1)

- [ ] T006 [US3] Test mgl.arrange.fill_undo (undoTransaction gives the before revision) in tests/core_standalone/mgl_arrange_group_check.cpp

## Dependencies

Phases run in order; the parser and AST task blocks every later task. The group shares
src/mgl/compiler.cpp, src/cli/mgl_cli.cpp and one test file, so tasks are done one at a time (no [P]).

## Strategy

MVP: the first user story phase; then the rest; one build and the group's tests at the end.
