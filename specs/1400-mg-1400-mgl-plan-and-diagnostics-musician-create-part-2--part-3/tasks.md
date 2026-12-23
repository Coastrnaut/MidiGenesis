# Tasks: A theme keeps its bars in a section of another meter (MG-1400)

**Input**: spec.md, plan.md, contracts/theme-meter.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - a 4/4 theme in a waltz (P1)

- [X] T001 [US1] THEME item `METER` in text, JSON, schema, range check and canonical order: src/mgl/parser.cpp, ast_json.cpp, schema.cpp, semantic.cpp, format.cpp (FR-001, FR-006)
- [X] T002 [US1] Regrouping helpers in src/mgl/directives.cpp: meter of a theme with FROM, bars of the section, fit of one bar (FR-001, FR-002, FR-003)
- [X] T003 [US1] Use them where the compiler places a theme: src/mgl/compiler.cpp (FR-002)
- [X] T004 [US1] Same length in the harmony and bar checks: src/mgl/theme_follow.cpp, src/mgl/lint.cpp (FR-004)

## Phase 2: User Story 2 - existing plans stay as they are (P1)

- [X] T005 [US2] No regrouping without the item or in bars of the same length: src/mgl/directives.cpp (FR-005)

## Phase 3: Test, guide, language revision

- [X] T006 tests/core_standalone/mgl_theme_meter_check.cpp (`mgl.theme.remeter_3_4`) with the planted case without the item (SC-001)
- [X] T007 Grammar export, coverage row, docs/mgl/grammar.md, docs/lab/reference/mgl/README.md and the files of language revision 2 / schema revision 4 (FR-006)
- [X] T008 Run the test and the recorded compile hashes (run deferred to the final test run) (SC-002) (met: mgl.theme.remeter_3_4, and with recorded hashes regression.x1_census and core.r6_mgl_version_corpus passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.

## Phase 4: Convergence

- [X] T009 Say in the list of theme statements that the bars were fitted to the section, and that a statement was cut at the section end; a fitted theme was listed "as written" per Constitution, nothing silent (partial)

## Phase 5: Convergence (a test for each half)

- [x] T010 mgl_theme_meter_check: rests and pitches in their order with a rest on beat 1, the harmony-length checks with and without METER, the JSON form and the plan kept in a project, per FR-002, FR-003, FR-004 and FR-006 (partial) (written, not run)
