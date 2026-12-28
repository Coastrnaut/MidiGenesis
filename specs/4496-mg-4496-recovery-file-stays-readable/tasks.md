# Tasks: The recovery file of an unsaved song stays readable

**Input**: Design documents from `specs/4496-mg-4496-recovery-file-stays-readable/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for (tests come first). Each names the planted fault that must turn it red.

## Phase 1: Setup

No task: existing files only.

## Phase 2: User Story 1 - The newest song comes back, however long I worked (P1)

**Goal**: a large file is read and cut down. **Independent test**: test_project.

- [ ] T001 [US1] Test largeJournalGivesItsNewestSong in tests/unit/test_project.cpp: 257 MiB, the newest song, then the next save cuts the file [planted: no reading from the end] (FR-001, SC-001)
- [ ] T002 [US1] Test trimmedJournalKeepsTwoSongs in tests/unit/test_project.cpp: two songs stay, no file left beside it, a torn end gives the earlier song, a file held open by another program, a file without a whole song [planted: only
  the new song stays; a file without a whole song is replaced] (FR-002, FR-003, FR-004, SC-002)
- [ ] T003 [US1] Reading from the end and the project limits in src/core/project.cpp (FR-001, FR-008)
- [ ] T004 [US1] The cut and the refusal of a song that is too large in src/core/project.cpp and include/midigenesis/core/project.h (FR-002, FR-003, FR-004, FR-007)
- [ ] T005 [P] [US1] The check sum of a large file at import in src/workspace/legacy_import.cpp (Edge Cases)

## Phase 3: User Story 2 - An unchanged song isn't written again (P2)

**Goal**: no growth without a change. **Independent test**: test_project.

- [ ] T006 [US2] Test unchangedSongIsNotWrittenAgain in tests/unit/test_project.cpp: same song, another song in between, torn end [planted: always write] (FR-005, SC-003)
- [ ] T007 [US2] The comparison with the end of the file in src/core/project.cpp (FR-005)

## Phase 4: User Story 3 - An unreadable recovery file is named and kept (P2)

**Goal**: the person knows, and the file stays. **Independent test**: test_recovery_journal_kept.

- [ ] T008 [US3] Test unreadableJournalIsSaidAndKept in tests/gui/test_recovery_journal_kept.cpp [planted: the message without keeping the file] (FR-006, SC-004)
- [ ] T009 [US3] unreadableRecovery in src/gui/document.h and src/gui/document.cpp, the line in src/gui/mainwindow.cpp (FR-006)

## Phase 5: Polish

- [ ] T010 [P] Both places in docs/guides/troubleshooting.md
- [ ] T011 The older tests of the recovery file in tests/unit/test_project.cpp and tests/gui/test_recovery_journal_kept.cpp stay green unchanged (FR-008)

- [ ] T012 [US1] Test tooLargeSongIsRefused in tests/unit/test_project.cpp: with a small reading limit (the journal's constructor value; kMaxProjectFileBytes in the product) a record above it is refused with `journal.too_large` and the file stays byte for byte as it was [planted: no refusal] (FR-007)
- [ ] T013 [US1] The reading limit as a constructor value of the journal, used for reading from the end and for the refusal, in include/midigenesis/core/project.h and src/core/project.cpp (FR-007)

## Dependencies

T003 before T004. The stories don't depend on each other.

## Implementation Strategy

Story 1 first; stories 2 and 3 in any order.
