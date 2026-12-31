# Tasks: Requests from a song without a folder leave a record

**Input**: `specs/4878-mg-4878-unsaved-song-records/`. A task is ticked only from a build or test log or a reader's report, which its line then names.

## Tests first

- [ ] T001 [US1] `endedWithAnUndecidedAnswer` and `endedDuringTheRequest` in `tests/gui/test_mg4878_local_requests.cpp`: a second process is ended by force; the next start names the request once (FR-005, FR-006, FR-010)
- [ ] T002 [US1] `decidedAnswersAreNotNamed`, `noNoticeAfterANormalEnd` and `claudeHasItsOwnNotice` in the same file (FR-004, FR-007)
- [ ] T003 [US2] `oneRowPerRequest`, `goesOnWithoutARecord`, `aFolderKeepsItsOwnRecord` and `privatePartsNameTheLastOne` in the same file (FR-001 to FR-003, FR-008, FR-009)
- [ ] T004 [US3] `closingAsks` in the same file: Go back keeps the answer, Discard the answer closes
- [ ] T014 `freeRowsCountNowhere`, `deletedFolderWithoutAPaidRequest`, `firstPaidRequestWritesTheSign`, `noSignNoPaidRequest`, `paidRowsBringTheSignBack` and `twoWindowsAtOnce` in the same file (FR-008, FR-012, FR-013)
- [ ] T005 [US2] The notice text in `tests/core_standalone/earlier_sends_check.cpp` (FR-009)

## Code

- [ ] T006 Record, port and events in `src/gui/compose_record.cpp` and `src/gui/compose_record.h` (FR-001 to FR-006, FR-008)
- [ ] T015 The sign only for requests that may cost, and again where it is missing, in `src/gui/compose_record.cpp` (FR-012, FR-013)
- [ ] T007 Sentences in `src/gui/compose_record_words.cpp` and `src/gui/compose_record_words.h`
- [ ] T008 The window's part in `src/gui/mainwindow.cpp` (FR-001, FR-003 to FR-005, FR-007)
- [ ] T009 The notice about private parts in `src/workspace/private_present.cpp` and `src/gui/document.cpp` (FR-009)
- [ ] T010 The privacy guide (FR-011)

## Checks

- [ ] T011 The first run on the older code: red as quickstart.md says
- [ ] T012 The selection of quickstart.md green on the new code
- [ ] T013 The new sentences have the owner's yes
