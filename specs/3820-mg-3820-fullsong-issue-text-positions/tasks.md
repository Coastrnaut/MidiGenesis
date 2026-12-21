# Tasks: Full-song validation feedback names the musical position of each issue

**Input**: Design documents from `specs/3820-mg-3820-fullsong-issue-text-positions/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

A task is ticked only after its code was built and its test ran. Code marked "written" is on the branch and has not been built.

## Phase 1: Setup

- [ ] T001 Register `fullsong.issue_text_positions`, `fullsong.issue_text_positions_limits` and `fullsong.issue_text_hash` in tests/qt/CMakeLists.txt and configure (written)

## Phase 2: Foundational

- [ ] T002 Formatter with positions and its hash in include/midigenesis/orchestration/result_ingestion.h and src/orchestration/result_ingestion.cpp; the MG-1144 formatter and hash stay (FR-002..FR-005, FR-007) (written)

## Phase 3: User Story 1 - The model is told which note is wrong (P1)

**Independent Test**: `fullsong.issue_text_positions`

- [ ] T003 [US1] The shared check in src/orchestration/full_song_workflow.cpp uses the formatter; the repair turn is unchanged (FR-001, FR-006, FR-012) (written)
- [ ] T004 [US1] `window_check_draft` in tests/tools/real_validation.cpp uses it, behaviour version 3; mock script `fsd_check_tool` (FR-001, FR-010, FR-013) (written)
- [ ] T005 [US1] Test `positions` in tests/qt/fs/fsd_same_call.cpp: both arms, a late window, text read after the privacy layer (SC-001, FR-011) (written)

## Phase 4: User Story 2 - Nothing is guessed (P1)

**Independent Test**: `fullsong.issue_text_positions_limits`

- [ ] T006 [US2] Test `positionLimits` in tests/qt/fs/fsd_same_call.cpp (SC-002, FR-004, FR-005, FR-007) (written)

## Phase 5: User Story 3 - Runs with different text are never pooled (P1)

**Independent Test**: `fullsong.issue_text_hash`

- [ ] T007 [US3] Both hashes in the `fsd` or `issue_text` block, the pin and the resume setting in tests/tools/real_validation.cpp (FR-008, FR-009) (written)
- [ ] T008 [US3] Test `textHash` in tests/qt/fs/fsd_same_call.cpp (SC-003) (written)
- [ ] T009 [US3] Take the hash from the built program's output and freeze it in tests/qt/fs/fsd_same_call.cpp and tests/core_standalone/full_song_check.cpp (the value there now is a prediction)

## Phase 6: Polish

- [ ] T010 Run `^fullsong\.`, `core.full_song_standalone`, `^gen\.` and `test_real_validation`; fix what fails
- [ ] T011 Plant each fault of SC-004 alone, build, see the named test fail, revert; record in evidence/planted.md
- [ ] T012 Converge: compare the code with spec.md and contracts/issue-text-positions.md

## Dependencies

T001, T002 -> T003, T004 -> T005; T002 -> T006; T007 -> T008; all -> T009 -> T010 -> T011 -> T012.

## Parallel Example

T005, T006 and T008 share one file, so nothing here runs in parallel.

## Implementation Strategy

User Story 1 is the smallest useful step, but all three stories land together: text without its hash must not be sent.
