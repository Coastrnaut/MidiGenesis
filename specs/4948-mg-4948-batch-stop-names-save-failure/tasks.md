# Tasks: A batch record that wasn't saved is named and saved later

**Input**: Design documents from `specs/4948-mg-4948-batch-stop-names-save-failure/`

**Tests**: asked for by the ledger's acceptance text (planted fault: a failing record write).

## Phase 1: Setup

- [ ] T001 Read which program parts use the batch sender and write batch records, in `src/ai/provider/batch_send.cpp`, `src/gui/provider_studio.cpp` and `src/workspace/batch_store.cpp`; note the result in `specs/4948-mg-4948-batch-stop-names-save-failure/research.md`

## Phase 2: Foundational

- [ ] T002 Name `saveAgain`, `unsavedRecords`, `BatchCollected::unsavedRecord` and the code `batch.record_unsaved` in `include/midigenesis/ai/batch_send.h`

## Phase 3: User Story 1 - The person learns that the record is missing (P1)

**Goal**: the window names every record that couldn't be saved, and sends no new batch before.

**Independent test**: Stop with a failing write; read the text.

- [ ] T003 [US1] Test `unsavedRecords`: a failing write at Stop, at the results and after a send; offer and send refused; each request booked once; the provider asked to stop once; in `tests/core_standalone/batch_route_check.cpp` (FR-002 to FR-006, SC-003, SC-004)
- [ ] T004 [US1] Keep unsaved records and refuse offer and send in `src/ai/provider/batch_send.cpp` (FR-003 to FR-006)
- [ ] T005 [US1] Test `unsavedRecordIsNamedAndSavedLater` through the window in `tests/gui/test_batch_stop.cpp` (FR-001, FR-002, FR-004, SC-001)
- [ ] T006 [US1] The sentence after Stop and after the results, and the state line, in `src/gui/provider_studio.cpp` (FR-001, FR-002, FR-004)

## Phase 4: User Story 2 - The record is saved later (P1)

**Goal**: one change of the song is enough to save the record.

**Independent test**: writing fails once, then works; change the song; read the file.

- [ ] T007 [US2] Try again at each change of the document and when the window is destroyed, never while a request is running, in `src/gui/provider_studio.cpp` (FR-003, SC-002)
- [ ] T008 [US2] `songFolderThere` in `include/midigenesis/workspace/batch_store.h` and `src/workspace/batch_store.cpp`; a deleted file is written as a new one in `src/gui/provider_studio.cpp` (FR-007)
- [ ] T009 [US2] Test `recordFileOfAStoppedBatch` with real files: a write that fails and later works, a deleted file, a missing song folder, a restart before the record was saved, in `tests/gui/test_batch_resume.cpp` (FR-003, FR-005, FR-007, FR-008, SC-002, SC-003)

- [ ] T014 [US2] A late open state never replaces a closed record: `BatchStore::update` in `src/workspace/batch_store.cpp`, test `aLateStateDoesNotReopenAClosedBatch` in `tests/gui/test_batch_resume.cpp` (FR-010; added 2026-12-31)

## Phase 5: Polish

- [ ] T010 [P] The sentences in `docs/guides/privacy-security.md` (FR-009)
- [ ] T011 Build, and run the tests of `specs/4948-mg-4948-batch-stop-names-save-failure/quickstart.md`; name the logs in the report
- [ ] T012 Run the planted faults P1 to P5 of `specs/4948-mg-4948-batch-stop-names-save-failure/plan.md`: each named test turns red
- [ ] T013 List the new texts of `specs/4948-mg-4948-batch-stop-names-save-failure/contracts/unsaved-record.md` for the owner in the report

## Dependencies

T001 before all. T002 before T003 to T007. US1 before US2, because US2 saves what US1 keeps. T011 to T013 at the end.

**In parallel**: T010 with any task of phases 3 and 4.

## Strategy

US1 alone is already useful: the person knows about the missing record. US2 makes it whole. Both join together.
