# Tasks: Pressure and MPE in an MGL plan (MG-1393)

**Input**: spec.md, plan.md, contracts/expression.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - pressure in a plan (P1)

- [X] T001 [US1] Operation `pressure` in the JSON form: src/mgl/ast_json.cpp and src/mgl/schema.cpp (FR-001)
- [X] T002 [US1] `PRESSURE [key] value AT place` in src/mgl/parser.cpp as a word known by its place, and in src/mgl/format.cpp (FR-001, FR-003, FR-006)
- [X] T003 [US1] Argument and range checks and the event itself in src/mgl/patch.cpp (FR-001, FR-002)

## Phase 2: User Stories 2 and 3 - MPE and the report

- [X] T004 [US3] Counts and zones in include/midigenesis/analysis/expression_report.h and src/analysis/expression_report.cpp (FR-005)
- [X] T005 [US3] `expression` block of `analyze` in src/cli/main.cpp, only when present (FR-005)
- [X] T006 [US2] MPE example and the statement in docs/lab/reference/mgl/README.md (FR-004)

## Phase 3: Language revision

- [X] T007 Grammar table and revision 2, coverage rows, schema revision 4: src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, include/midigenesis/mgl/schema.h, include/midigenesis/mgl/grammar_export.h
- [X] T008 Regenerate docs/mgl and docs/lab/reference/mgl with the command-line tool; frozen grammar copy and a corpus document for the new revision in tests/r6/mgl/versions

## Phase 4: Test

- [X] T009 tests/core_standalone/mgl_pressure_check.cpp (`backlog.cap_0103.ac01_express_pressure_mpe_mgl`): file events of both kinds and no controller 1, refusals, round trip of text and JSON, MPE example and report, unchanged report without events, PRESSURE as a name (SC-001, SC-002)
- [x] T010 Run the test and the MGL version, schema and corpus tests (run deferred to the final test run) (SC-003) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T007 -> T008 with MG-1396; T009 after T005.

## Phase 5: Convergence (a test for each half)

- [x] T011 mgl_pressure_check: the values 0 and 127 for the channel and for one key, 128 refused for both, the messages made from the JSON form, and the guide's MPE example compared word for word with the tested plan, per FR-001, FR-002 and FR-004 (partial) (written, not run)
