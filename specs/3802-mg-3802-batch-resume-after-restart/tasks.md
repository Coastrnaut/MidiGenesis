---

description: "Task list for MG-3802"
---

# Tasks: Resume a submitted batch after a restart

**Input**: Design documents from `/specs/3802-mg-3802-batch-resume-after-restart/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/batch-records.md

**Tests**: asked for by the acceptance; each has a planted fault.

**Format**: `[ID] [P?] [Story] Description`. [P] = other files, no open dependency.

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0044.ac10_batch_resumes_without_resend` and
  `backlog.cap_0044.ac11_saved_only_batch_is_uncertain` in `tests/qt/CMakeLists.txt` (offscreen, exact names)

## Phase 2: Foundational

- [x] T002 Extend `BatchRecord` in `include/midigenesis/ai/batch_send.h` and `src/ai/provider/batch_send.cpp` to
  `mg.ai.batch/2` with every field and rule of data-model.md, and add the strict reader (FR-002, FR-008)
- [x] T003 Take every counted and booked amount of an open batch from its record in `src/ai/provider/batch_send.cpp` (FR-004,
  SC-003)
- [x] T004 Write the store in `include/midigenesis/workspace/batch_store.h` and `src/workspace/batch_store.cpp`: `add`,
  `update`, `load`; file name = key; at most 64 KiB per file; damaged files are named and left alone (FR-008, FR-009, FR-011)

## Phase 3: User Story 1 - A submitted batch survives a restart (P1)

**Goal**: an open batch is found, counted and collected in a later session.

**Independent Test**: `backlog.cap_0044.ac10_batch_resumes_without_resend`

- [x] T005 [US1] Write the AC-1 slots in `tests/gui/test_batch_resume.cpp`: scenarios 1 to 6, one submission in total, equal
  amounts, no planted text in the files, and no batch record in a portable archive (FR-011)
- [x] T006 [US1] Add `resume` for submitted records, and the check of an answer without its request, in
  `src/ai/provider/batch_send.cpp` (FR-003, FR-004, FR-005)
- [x] T007 [US1] Let the window follow the song in `src/gui/provider_studio.h`, `src/gui/provider_studio.cpp` and
  `src/gui/mainwindow.cpp`: each record goes to the folder it came from; a change waits while a request runs (FR-001, FR-010)
- [x] T008 [US1] Name the record's file when results cannot be read, in `src/gui/provider_studio.cpp` (FR-012)

## Phase 4: User Story 2 - An unconfirmed record is uncertain (P1)

**Goal**: a saved record is shown, counted once and never sent.

**Independent Test**: `backlog.cap_0044.ac11_saved_only_batch_is_uncertain`

- [x] T009 [US2] Write the AC-2 slots in `tests/gui/test_batch_resume.cpp`: scenarios 1 to 4 and the read-only song
- [x] T010 [US2] Add `resume` for saved records in `src/ai/provider/batch_send.cpp` and the text in
  `src/gui/provider_studio.cpp` (FR-006, FR-007)

## Phase 5: User Story 3 - A damaged record is not ignored (P2)

**Goal**: a damaged file is named and blocks new offers; the rest works.

**Independent Test**: the damaged-record slot of `backlog.cap_0044.ac11_saved_only_batch_is_uncertain`

- [x] T011 [US3] Write the damaged-record slot in `tests/gui/test_batch_resume.cpp`
- [x] T012 [US3] Show damaged files and refuse offers in `src/gui/provider_studio.cpp` (FR-008)

## Phase 6: Polish

- [x] T013 Say in `docs/guides/privacy-security.md` what is kept, where, and what happens after a restart
- [x] T014 Build, run `^backlog\.cap_0044\.` and the provider, window and workspace tests; record the results in `analysis.md`
- [x] T015 Plant the three faults of quickstart.md, record them in `analysis.md`, put the code back

## Dependencies

- MG-3801 is built and its tests pass before T006 to T012 are checked.
- T001 to T004 come first. US1 before US2 and US3, which use its window code.

## Parallel example

T002 and T004 are in different files; T004 needs only the record's fields.

## Implementation strategy

US1 is the smallest useful step: no batch is lost any more. US2 and US3 make the unclear cases honest.
