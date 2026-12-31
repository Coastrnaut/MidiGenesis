# Tasks: The studio says after opening what it opened (MG-5377)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/recovery-summary.md](contracts/recovery-summary.md), [quickstart.md](quickstart.md)

**Tests**: required, written before the code. [red: ...] says without what a test must fail. No new project or package, so there is no setup phase.
A box is ticked from a build or test log, by its path.

## Phase 1: Foundational

- [ ] T001 Wait for MG-4667 (specification, code, joined) and read the changed lines of src/gui/document.cpp again
- [ ] T005 `recoveryReportText` in src/workspace/recovery_report.cpp takes the time in words from its caller

## Phase 2: User Story 1 - know what I have after a crash (P1)

**Independent test**: the tests of T002 and T004

- [ ] T002 [US1] Test in tests/gui/test_mg5377_recovery_summary.cpp: Recover, plain opening and read-only after a killed session; each text by hand; drafts, also one that can't be read; a song opened on another branch; edits kept beside the song [red: today's first sentence]
- [ ] T004 [US1] Test in the same file: a clean opening shows no summary; the records are the same before and after; the text has a name for a screen reader
- [ ] T006 [US1] The report in `attachImpl` ("made once at attaching; dropped when the song is closed"), its text in `recoverySummary`, both in src/gui/document.cpp

## Phase 3: User Story 2 - no false reassurance (P1)

**Independent test**: the test of T003

- [ ] T003 [US2] Test in the same file: content that differs; a newer version of another program; a report that can't be made [red: today's first sentence]
- [ ] T009 [US2] The code of a report that can't be made after today's first sentence, in src/gui/document.cpp

## Phase 4: Polish

- [ ] T007 docs/guides/professional.md, Recovery; the text on the list of new texts
- [ ] T008 The planted faults of SC-004 as patches, not run without the owner's approval

## Dependencies

T001 before everything; tests T002, T003, T004 (red), then T005 -> T006 -> T009 -> T007. MVP: US1.
