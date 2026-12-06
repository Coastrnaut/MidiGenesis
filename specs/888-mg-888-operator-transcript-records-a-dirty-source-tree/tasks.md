# Tasks: Operator transcript records a dirty source tree instead of failing (MG-888)

**Input**: specs/888-mg-888-operator-transcript-records-a-dirty-source-tree/ (spec, plan, research, data-model,
contracts/transcript-build.md, quickstart)
**Tests**: test-first (the new test is written before the wrapper and schema change and fails on today's wrapper).

## Phase 1: Setup

- [ ] T001 Confirm the failure mode: on the current wrapper a header with `source_commit` `<sha>-dirty` gives `op verify --schema` outcome `schema_invalid` (record in research.md if it differs) using scripts/experiments/studio.py

## Phase 2: Foundational

- [ ] T002 Register `dirty` in the MG-737 loop of tests/r6/operator/transcript/transcript.cmake (governance.r6_operator_transcript_dirty, same environment and timeout)

## Phase 3: User Story 1 - Record a session with a dirty build (P1)

**Goal**: the dirty state is recorded explicitly and verifies. **Independent test**: governance.r6_operator_transcript_dirty.

- [ ] T003 [US1] Write tests/r6/operator/transcript/transcript_dirty.cmake: record a session (mg_tr_session), plant `source_commit` "<sha>-dirty" and `source_dirty` true on the header's first program with the chain re-linked (mg_tr_rehash and the prev link of the next record), expect `op verify --chain --schema` verified; clean variant (`source_dirty` false) verified; `<sha>-modified` gives schema_invalid with field `build.<program>.source_commit`; a fresh header has `source_dirty` equal to `source_commit` ending in "-dirty" ("source_dirty == source_commit.endswith('-dirty')", null iff source_commit is null)
- [ ] T004 [US1] Schema: docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json build item `source_commit` pattern `^[0-9a-f]{7,64}(-dirty)?$`, optional property `source_dirty` type ["boolean", "null"] (not required)
- [ ] T005 [US1] Wrapper: scripts/experiments/studio.py `version_records` records `source_dirty` (true / false / null) and maps a `unknown` or missing commit to null; WRAPPER_VERSION names MG-888
- [ ] T006 [US1] Guide: docs/lab/engineering/rounds/round6/operator/op-cli.md header row names `source_dirty` and the `-dirty` suffix meaning

## Phase 4: User Story 2 - Tests independent of the working tree (P1)

**Independent test**: the four transcript tests on the slot build.

- [ ] T007 [US2] tests/r6/operator/replay/replay_identity.cmake plant regex accepts an optional `-dirty` suffix (MG-740 test, one line; note for slot 8)
- [ ] T008 [US2] Run `ctest -R "^governance\.r6_operator_transcript_(schema|chain|redaction|dirty)$"` and `governance.r6_operator_replay_identity` on the slot Release build; all pass

## Phase 5: Polish

- [ ] T009 Regenerate any generated doc the change touches (governance/docs ctest on the slot build) and record the result in the feature notes

## Dependencies

T001 -> T002 -> T003 (fails) -> T004, T005 (parallel, different files) -> T006 -> T007 -> T008 -> T009.

## Implementation strategy

MVP is US1 (T003-T006); US2 is the regression proof on both tree states.
