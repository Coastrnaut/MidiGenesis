# Tasks: Recovery of unsaved work counts a complete record that lost only its final line break

**Input**: Design documents from `specs/4202-mg-4202-recovery-counts-a-record-without-its-line-break/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reading-the-recovery-file.md

**Tests**: required (ledger criteria with a planted failure).

## Phase 1: Setup

- [X] T001 Check that MG-3913 is on this branch and `journalReadsPastDamagedRecords` in `tests/unit/test_project.cpp` passes

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The newest whole autosave is offered (Priority: P1)

**Goal**: what follows the song no longer matters. **Independent test**: recovery files made byte by byte.

- [X] T002 [US1] Test `journalCountsARecordWithoutItsLineBreak` in `tests/unit/test_project.cpp`: scenarios 1 to 4, such a record at the end
  of the file, several in a row, a header text in the title of a record that counts, a changed line break, a false header whose length ends inside the
  next record, a header with length 0
- [X] T003 [US1] Test `restoreOffersARecordWithoutItsLineBreak` in `tests/gui/test_recovery_journal_kept.cpp`: the question at the start, "Yes", the
  song is in the window (scenario 5)
- [X] T004 [US1] Test `importJournalRecordWithoutItsLineBreak` in `tests/workspace_qt/test_ws_cli.cpp`: `import --journal` (scenario 6)
- [X] T005 [US1] Reading by the contract in `src/core/project.cpp` (FR-001 to FR-004, FR-006); the comment of the function says what bounds the work

## Phase 4: User Story 2 - Damage is handled as before, and quickly (Priority: P1)

**Goal**: same results for damage, bounded work. **Independent test**: the cases of MG-3913 and two long files.

- [X] T006 [US2] Test `longDamagedJournalIsReadQuickly` in `tests/unit/test_project.cpp`: 20,000 false headers that each claim the rest of the file; one
  line with 600,000 header texts; a whole record in front; less than 10 seconds each (FR-005)
- [X] T007 [US2] `journalReadsPastDamagedRecords` in `tests/unit/test_project.cpp` stays as it is and passes (SC-002)

## Phase 5: Polish

- [X] T008 Run the tests of quickstart.md; all pass
- [X] T009 Plant the faults of quickstart.md one by one, note which test fails, take each back; write
  `specs/4202-mg-4202-recovery-counts-a-record-without-its-line-break/evidence/results.md`

## Dependencies

T002 to T004 before T005. T006 needs T005. T003 and T004 are in different files and can be written side by side.

## Strategy

Both stories belong together: the condition that goes was there to save time.
