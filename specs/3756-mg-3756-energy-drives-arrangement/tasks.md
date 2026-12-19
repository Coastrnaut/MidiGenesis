# Tasks: ENERGY drives the arrangement

**Input**: plan.md, spec.md, contracts/ in this folder. Tests are in scope (plan §Evidence).

## Phase 1: Foundational

- [X] T001 Add `bool arrangeEnergy` to Document in include/midigenesis/mgl/ast.h
- [X] T002 Parse `ARRANGE ENERGY` (plain word ARRANGE, keyword ENERGY, once) in src/mgl/parser.cpp; write it in src/mgl/format.cpp; JSON `"arrange": "energy"` in src/mgl/ast_json.cpp and src/mgl/schema.cpp; grammar row in src/mgl/grammar_export.cpp; coverage row in src/mgl/coverage.cpp
- [X] T003 Range check `PARAM energy_entry` 0..1 (track parameter) in src/mgl/semantic.cpp

## Phase 2: User Story 1 - bigger arrangement (P1)

- [X] T004 [US1] Rest, thin (0.4 + 1.2 e below 0.5) and strong-beat octave doubling (e >= 0.7) for ENGINE cells when arrangeEnergy, erase energy_entry from engine params, note mgl.compile.energy_arranged, in src/mgl/compiler.cpp
- [X] T005 [US1] Test mgl.arrange.energy_rest_thin_double and mgl.arrange.energy_off_unchanged in tests/core_standalone/mgl_arrange_group_check.cpp, registered in tests/mgl/CMakeLists.txt

## Phase 3: User Story 2 - contrast readout (P1)

- [X] T006 [US2] SectionContrast, sectionContrast(), contrastText(), contrastJson() in include/midigenesis/mgl/contrast.h and src/mgl/contrast.cpp
- [X] T007 [US2] `mgl contrast PLAN [--seed N] [--json]` in src/cli/mgl_cli.cpp
- [X] T008 [US2] Test mgl.arrange.contrast_pairs in tests/core_standalone/mgl_arrange_group_check.cpp; cli.mgl_contrast_text and cli.mgl_contrast_json with fixture tests/fixtures/mgl/arrange/energy.mgl in tests/mgl/CMakeLists.txt

## Phase 4: User Story 3 - readout stays a readout (P2)

- [X] T009 [US3] Guard script tests/mgl/contrast_guard.cmake and test mgl.arrange.contrast_guard in tests/mgl/CMakeLists.txt

## Phase 5: Polish

- [X] T010 Document ARRANGE ENERGY in docs/mgl/grammar.md and the schema copy docs/mgl/mgl-1.schema.json; update the coverage and schema unit cases in tests/unit/test_mgl_coverage.cpp and tests/unit/test_mgl_schema.cpp

## Dependencies

Phases run in order; the parser and AST task blocks every later task. The group shares
src/mgl/compiler.cpp, src/cli/mgl_cli.cpp and one test file, so tasks are done one at a time (no [P]).

## Strategy

MVP: the first user story phase; then the rest; one build and the group's tests at the end.
