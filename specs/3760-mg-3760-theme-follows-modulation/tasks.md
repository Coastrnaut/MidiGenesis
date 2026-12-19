# Tasks: fixed THEME follows a modulation; lint

**Input**: plan.md, spec.md, contracts/ in this folder. Tests are in scope (plan §Evidence).

## Phase 1: Foundational

- [X] T001 Add keyChange to TrackStmt in include/midigenesis/mgl/ast.h; parse `KEY_CHANGE FOLLOW|KEEP` (plain words) in src/mgl/parser.cpp; format, JSON `key_change`, schema, grammar and coverage rows in src/mgl/format.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/grammar_export.cpp, src/mgl/coverage.cpp

## Phase 2: User Story 1 - follow (P1)

- [X] T002 [US1] followKeyChanges() in include/midigenesis/mgl/theme_follow.h and src/mgl/theme_follow.cpp; call it for authored cells before FOLLOW HARMONY in src/mgl/compiler.cpp
- [X] T003 [US1] Test mgl.arrange.key_follow in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 3: User Story 2 - keep and lint (P1)

- [X] T004 [US2] Lint uses the same tonic move (keyChangeShift, shared with followKeyChanges); rule lint.theme.key_mismatch in src/mgl/lint.cpp
- [X] T005 [US2] Test mgl.arrange.key_keep_lint in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 4: User Story 3 - no modulation unchanged (P1)

- [X] T006 [US3] Test mgl.arrange.key_no_modulation in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 5: Polish

- [X] T007 Document KEY_CHANGE and the lint rule in docs/mgl/grammar.md and docs/mgl/mgl-1.schema.json; coverage and schema unit cases in tests/unit/test_mgl_coverage.cpp and tests/unit/test_mgl_schema.cpp; lintRules() and the lint reports of plans without KEEP stay unchanged

## Dependencies

Phases run in order; the parser and AST task blocks every later task. The group shares
src/mgl/compiler.cpp, src/cli/mgl_cli.cpp and one test file, so tasks are done one at a time (no [P]).

## Strategy

MVP: the first user story phase; then the rest; one build and the group's tests at the end.

## Phase 6: Convergence

- [ ] T008 Add the spec's planted case (E dorian, last chorus modulating to F# dorian, LEAD THEME in both choruses) as test mgl.arrange.key_dorian_planted in tests/core_standalone/mgl_arrange_group_check.cpp and tests/mgl/CMakeLists.txt: modulated chorus up 2 semitones with every pitch class in F# dorian, first chorus as written, and with KEY_CHANGE KEEP exactly 1 lint.theme.key_mismatch finding naming G, per SC-001/SC-002, US1/AC1-2, US2/AC1-3 (partial)
