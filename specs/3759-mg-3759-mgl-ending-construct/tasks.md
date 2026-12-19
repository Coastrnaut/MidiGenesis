# Tasks: MGL ENDING construct

**Input**: plan.md, spec.md, contracts/ in this folder. Tests are in scope (plan §Evidence).

## Phase 1: Foundational

- [X] T001 Add ending, endingBeat, endingBars to SectionStmt in include/midigenesis/mgl/ast.h
- [X] T002 Parse `ENDING HIT [AT BEAT b]` / `ENDING FADE [n BARS]` (plain words) in src/mgl/parser.cpp; format in src/mgl/format.cpp; JSON ending, ending_beat, ending_bars in src/mgl/ast_json.cpp and src/mgl/schema.cpp; rows in src/mgl/grammar_export.cpp and src/mgl/coverage.cpp
- [X] T003 Checks mgl.sem.ending_not_last, mgl.sem.range (beat, bars 1..section bars), mgl.sem.contradiction in src/mgl/semantic.cpp

## Phase 2: User Story 1 - hit (P1)

- [X] T004 [US1] applyEndingHit() in include/midigenesis/mgl/directives.h and src/mgl/directives.cpp; compiler step 5d and note mgl.compile.ending in src/mgl/compiler.cpp
- [X] T005 [US1] Test mgl.arrange.ending_hit in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 3: User Story 2 - fade (P1)

- [X] T006 [US2] applyEndingFade() (v (1 - 0.8 t)) in src/mgl/directives.cpp, called from step 5d
- [X] T007 [US2] Test mgl.arrange.ending_fade in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 4: User Story 3 - unchanged without ENDING (P1)

- [X] T008 [US3] Test mgl.arrange.ending_checks (not last, ranges, format round trip) in tests/core_standalone/mgl_arrange_group_check.cpp

## Phase 5: Polish

- [X] T009 Document ENDING in docs/mgl/grammar.md and docs/mgl/mgl-1.schema.json; coverage and schema unit cases in tests/unit/test_mgl_coverage.cpp and tests/unit/test_mgl_schema.cpp

## Dependencies

Phases run in order; the parser and AST task blocks every later task. The group shares
src/mgl/compiler.cpp, src/cli/mgl_cli.cpp and one test file, so tasks are done one at a time (no [P]).

## Strategy

MVP: the first user story phase; then the rest; one build and the group's tests at the end.
