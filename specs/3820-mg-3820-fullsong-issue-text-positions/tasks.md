# Tasks: Full-song validation feedback names the musical position of each issue

**Input**: Design documents from `specs/3820-mg-3820-fullsong-issue-text-positions/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

A task is ticked only after its code was built and its test ran.

## Phase 1: Setup

- [X] T001 Register `fullsong.issue_text_positions`, `fullsong.issue_text_positions_limits` and `fullsong.issue_text_hash` in tests/qt/CMakeLists.txt and configure

## Phase 2: Foundational

- [X] T002 Formatter with positions and its hash in include/midigenesis/orchestration/result_ingestion.h and src/orchestration/result_ingestion.cpp; the MG-1144 formatter and hash stay (FR-002..FR-005, FR-007)

## Phase 3: User Story 1 - The model is told which note is wrong (P1)

**Independent Test**: `fullsong.issue_text_positions`

- [X] T003 [US1] The shared check in src/orchestration/full_song_workflow.cpp uses the formatter; the repair turn is unchanged (FR-001, FR-006, FR-012)
- [X] T004 [US1] `window_check_draft` in tests/tools/real_validation.cpp uses it, behaviour version 3; mock script `fsd_check_tool` (FR-001, FR-010, FR-013)
- [X] T005 [US1] Test `positions` in tests/qt/fs/fsd_same_call.cpp: both arms, a late window, text read after the privacy layer (SC-001, FR-011)

## Phase 4: User Story 2 - Nothing is guessed (P1)

**Independent Test**: `fullsong.issue_text_positions_limits`

- [X] T006 [US2] Test `positionLimits` in tests/qt/fs/fsd_same_call.cpp (SC-002, FR-004, FR-005, FR-007)

## Phase 5: User Story 3 - Runs with different text are never pooled (P1)

**Independent Test**: `fullsong.issue_text_hash`

- [X] T007 [US3] Both hashes in the `fsd` or `issue_text` block, the pin and the resume setting in tests/tools/real_validation.cpp (FR-008, FR-009)
- [X] T008 [US3] Test `textHash` in tests/qt/fs/fsd_same_call.cpp (SC-003)
- [X] T009 [US3] Take the hash from the built program's output and freeze it in tests/qt/fs/fsd_same_call.cpp and tests/core_standalone/full_song_check.cpp
  Done: the built program gives b0053d7eac830b6c59b158b35e689a64165ad6426d155cf914097f0d6ab9b396 in both programs.

## Phase 6: Polish

- [X] T010 Run `^fullsong\.`, `core.full_song_standalone`, `^gen\.` and `test_real_validation`; fix what fails
  Done: built and run 2026-12-21 on c91ffb61d0 (main 343fd9281c merged in), Release; 57 of 57 targeted tests passed.
- [X] T011 Plant each fault of SC-004 alone, see the named test fail, remove it; record in evidence/planted.md
  Done: 4 of 4 detected, the off-by-one for each of the four counts; one temporary build with one fault switched on at a time.
- [X] T012 Converge: compare the code with spec.md and contracts/issue-text-positions.md
  Done: one gap found (T013); everything else in the spec and contract is in the code.

## Dependencies

T001, T002 -> T003, T004 -> T005; T002 -> T006; T007 -> T008; all -> T009 -> T010 -> T011 -> T012.

## Parallel Example

T005, T006 and T008 share one file, so nothing here runs in parallel.

## Implementation Strategy

User Story 1 is the smallest useful step, but all three stories land together: text without its hash must not be sent.

## Phase 7: Convergence

- [X] T013 Test that a run whose checkpoint names another issue text is refused with nothing written, in `textHash` of tests/qt/fs/fsd_same_call.cpp, per FR-008 (partial)
  Done: `fullsong.issue_text_hash` passed 2026-12-21 06:46 EST; both kinds of run (P+, and T with the check tool) resume with the same text and are refused (exit 2) with the old one.
