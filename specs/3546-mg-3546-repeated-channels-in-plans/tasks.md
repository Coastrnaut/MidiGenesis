# Tasks: Repeated channels in song plans

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/channels-repeat.md

## Phase 1: Foundational

- [ ] T001 Field `repeatChannels` in `include/midigenesis/mgl/ast.h`; read and write it in `src/mgl/parser.cpp`, `src/mgl/format.cpp`, `src/mgl/ast_json.cpp`, `src/mgl/schema.cpp` (FR-001, FR-005)

## Phase 2: User Story 1 - Plan a song with 30 layers (P1)

**Independent test**: `core.mgl_repeat_channels`

- [ ] T002 [US1] Assignment, the one warning and the hint in `src/mgl/arrangement.cpp` (FR-002, FR-003, FR-004, FR-006)
- [ ] T003 [US1] Published description: `src/mgl/grammar_export.cpp`, `src/mgl/grammar_fuzz.cpp`, `src/mgl/coverage.cpp`, `src/mgl/examples.cpp`, the revisions in `include/midigenesis/mgl/`, the documents and schema in `docs/mgl/` (FR-008)
- [ ] T004 [US1] Recorded plan of the new revision in `tests/r6/mgl/versions/` and its recorded results (FR-008, SC-002)
- [ ] T005 [US1] Test `tests/core_standalone/mgl_repeat_channels_check.cpp`, registered as `core.mgl_repeat_channels` (SC-001, FR-001 to FR-006)

## Phase 3: User Story 2 - Build a layered song from eight bars (P2)

**Independent test**: the same test program, cases for the section plan

- [ ] T006 [US2] `channels` in the section plan: `include/midigenesis/arrange/song_from_source.h`, `src/arrange/song_from_source.cpp`, `src/cli/main.cpp` (FR-007)
- [ ] T007 [US2] Cases in `tests/core_standalone/mgl_repeat_channels_check.cpp`

## Phase 4: Polish

- [ ] T008 Describe the line in `docs/mgl/grammar.md` and `docs/lab/reference/production/lane-layouts.md`
- [ ] T009 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [ ] T010 Compile `midigenesis`, `midigenesis_mcp`, `mg_core_tests` without warnings
- [ ] T011 Run the new test and the recorded plans (left to the final test run)

## Dependencies

T001 before all others; T002 before T005; T006 before T007.
