# Tasks: "Delete all records" names the records of Claude requests that stay

**Input**: Design documents from `specs/5040-mg-5040-delete-names-paid-records/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md, quickstart.md

**Tests**: asked for by the spec (each story has an independent test) and by the lead (a plant for today's behaviour).

## Phase 1: Setup

No setup: the window, its tests and both folders exist.

## Phase 2: Foundational

- [ ] T001 Add `RecordsOutside` and `recordsOutsideSong` (folder paths, "Claude Code folder holds kept answers, or can't be looked at") in src/gui/transcript_controls.h and src/gui/transcript_controls.cpp (FR-001, FR-007)

## Phase 3: User Story 1 - The person knows what stays (P1)

**Goal**: the window, the question and the result name what stays.

**Independent Test**: `recordsOutsideTheSongAreNamed` with both folders.

- [ ] T002 [P] [US1] Write the test `recordsOutsideTheSongAreNamed` in tests/gui/test_transcript_controls.cpp: texts per folder, question, result, unchanged bytes, plain text, accessible name (FR-001 to FR-005, FR-007, FR-008, FR-010, SC-001, SC-002)
- [ ] T003 [US1] Add the label `transcriptOutsideLabel`, the added sentences of question and result, and the button's description in src/gui/transcript_controls.cpp (FR-001 to FR-005, FR-008 to FR-010)
- [ ] T004 [US1] Give the window the two folders of the open song in src/gui/mainwindow.cpp, and check it through the real window in tests/gui/test_mg4207_session_record.cpp (FR-001)

## Phase 4: User Story 2 - Nothing is said when nothing stays (P2)

**Goal**: without such a folder all texts are today's.

**Independent Test**: the same test with no folder, with an empty one, with the title file alone, and with another song's folder.

- [ ] T005 [US2] Add these four cases to tests/gui/test_transcript_controls.cpp (FR-006, SC-001, SC-003)

## Phase 5: Polish

- [ ] T006 [P] Say the same in both places of docs/guides/privacy-security.md (FR-009)
- [ ] T007 Cut the plants 5040-P1 to 5040-P4 and show each one red (quickstart.md)
- [ ] T008 Run the two tests of quickstart.md and note the log

## Dependencies

T001 before T003 and T005; T003 before T004; T002 can be written beside T001. T007 and T008 need a build.

## Parallel Example

T002 and T006 touch different files and can be written together.

## Implementation Strategy

User Story 1 alone closes the privacy gap. User Story 2 keeps the window quiet for everybody else and comes with it.
