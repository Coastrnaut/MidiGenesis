# Tasks: Repeated channels in song plans

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/channels-repeat.md

## Phase 1: Foundational

- [x] T001 Field `repeatChannels` in `include/midigenesis/mgl/ast.h`; read and write it in `src/mgl/parser.cpp`, `src/mgl/format.cpp`, `src/mgl/ast_json.cpp`, `src/mgl/schema.cpp` (FR-001, FR-005)

## Phase 2: User Story 1 - Plan a song with 30 layers (P1)

**Independent test**: `core.mgl_repeat_channels`

- [x] T002 [US1] Assignment, the one warning and the hint in `src/mgl/arrangement.cpp` (FR-002, FR-003, FR-004, FR-006)
- [x] T003 [US1] Published description: `src/mgl/grammar_export.cpp`, `src/mgl/grammar_fuzz.cpp`, `src/mgl/coverage.cpp`, `src/mgl/examples.cpp`, the revisions in `include/midigenesis/mgl/`, the documents and schema in `docs/mgl/` (FR-008)
- [x] T004 [US1] Recorded plan of the new revision in `tests/r6/mgl/versions/` and its recorded results (FR-008, SC-002)
- [x] T005 [US1] Test `tests/core_standalone/mgl_repeat_channels_check.cpp`, registered as `core.mgl_repeat_channels` (SC-001, FR-001 to FR-006)

## Phase 3: User Story 2 - Build a layered song from eight bars (P2)

**Independent test**: the same test program, cases for the section plan

- [x] T006 [US2] `channels` in the section plan: `include/midigenesis/arrange/song_from_source.h`, `src/arrange/song_from_source.cpp`, `src/cli/main.cpp` (FR-007)
- [x] T007 [US2] Cases in `tests/core_standalone/mgl_repeat_channels_check.cpp`

## Phase 4: Polish

- [x] T008 Describe the line in `docs/mgl/grammar.md` and `docs/lab/reference/mgl/README.md` (the lane layout page is on the branch of MG-3539)
- [x] T009 Add the row to `tests/test-audit.tsv` (a `core.` test stays in the core step, so it needs no row in the list of dropped tests)
- [x] T010 Compile `midigenesis`, `mg_mcp` and the objects of the changed tests without warnings
- [x] T011 Run the new test and the recorded plans (left to the final test run) _[ran: core.mgl_repeat_channels, core.r6_mgl_version_corpus Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T001 before all others; T002 before T005; T006 before T007.

## Phase 5: Convergence (2026-12-12)

The code was compared with spec.md, plan.md and the contract. Found and done:

- [x] T012 The plan prompt for more than 15 chosen layers asks for the line (`plan.channels`, with MG-3538), and the lint hint `lint.channels.budget` names it as the compiler hint does.
- [x] T013 The report of "song from source" says when channels are shared.
- [x] T014 The quick reference given to models keeps its rules unchanged: only the schema revision and its hash differ. The line is needed for large songs only, and the prompt and the hints name it there.
