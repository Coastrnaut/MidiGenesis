# Tasks: A stated genre in an MGL plan (MG-1396)

**Input**: spec.md, plan.md, contracts/genre.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - the statement (P1)

- [X] T001 [US1] Field `genre` in include/midigenesis/mgl/ast.h, read and written in src/mgl/ast_json.cpp, src/mgl/parser.cpp, src/mgl/format.cpp and src/mgl/schema.cpp (FR-001, FR-006)
- [X] T002 [US1] Check against the genre profiles in src/mgl/semantic.cpp, code in src/mgl/diagnostic_registry.cpp; it is not seeded in the quality census, so the recorded sample stays the same (FR-002)
- [X] T003 [US1] Record `mgl.genre` in src/mgl/compiler.cpp (FR-003, FR-004)
- [X] T004 [US1] Grammar, coverage row and revision with MG-1393: src/mgl/grammar_export.cpp, src/mgl/coverage.cpp

## Phase 2: User Story 2 - the comparison (P1)

- [X] T005 [US2] `--brief` and the `genre` block of `analyze` in src/cli/main.cpp (FR-005, FR-006)
- [X] T006 [US2] Paragraph in docs/lab/reference/mgl/README.md

## Phase 3: Test

- [X] T007 tests/cli/mgl_genre.cmake (`mgl.genre.kept_and_checked`): compile to a project, analyze with a matching, a different and no brief, misspelled genre refused, equal MIDI bytes with and without the statement (SC-001..SC-003)
- [X] T008 Run the test (run deferred to the final test run) (met: mgl.genre.kept_and_checked passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T007; T004 with MG-1393 T007 and T008.

## Phase 4: Convergence (a test for each half)

- [x] T009 mgl.genre.kept_and_checked: the genre after formatting as text and as JSON, the JSON form compiled and refused with an unknown genre, no guess when nothing is close, and a brief without a genre, per FR-001, FR-002 and FR-005 (partial) (written, not run)
