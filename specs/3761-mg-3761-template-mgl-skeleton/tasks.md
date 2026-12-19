# Tasks: arrangement template writes an MGL skeleton

**Input**: plan.md, spec.md, contracts/ in this folder. Tests are in scope (plan §Evidence).

## Phase 1: User Story 1 - start from a template (P1)

- [X] T001 [US1] ScaffoldOptions and scaffoldText() in include/midigenesis/mgl/scaffold.h and src/mgl/scaffold.cpp
- [X] T002 [US1] Test mgl.arrange.scaffold_all_validate in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 2: User Story 2 - the skeleton composes (P1)

- [X] T003 [US2] `mgl scaffold --template ID [--key KEY] [--out FILE]` in src/cli/mgl_cli.cpp
- [X] T004 [US2] Test mgl.arrange.scaffold_compiles_in_order in tests/core_standalone/mgl_arrange_group_check.cpp; cli.mgl_scaffold_stdout and cli.mgl_scaffold_unknown in tests/mgl/CMakeLists.txt

## Dependencies

Phases run in order; the parser and AST task blocks every later task. The group shares
src/mgl/compiler.cpp, src/cli/mgl_cli.cpp and one test file, so tasks are done one at a time (no [P]).

## Strategy

MVP: the first user story phase; then the rest; one build and the group's tests at the end.
