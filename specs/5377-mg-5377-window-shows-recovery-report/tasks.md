# Tasks: The studio says after opening what it opened (MG-5377)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/recovery-summary.md](contracts/recovery-summary.md)

- [ ] T001 Wait for MG-4667 (specification, code, joined) and read the changed lines again
- [ ] T002 [US1] Test: Recover, plain opening and read-only after a killed session; each text by hand [red: today's first sentence]
- [ ] T003 [US2] Test: content that differs; a newer version of another program; a report that can't be made [red: today's first sentence]
- [ ] T004 [US1] Test: a clean opening shows no summary; the records are the same before and after; the text has a name for a screen reader
- [ ] T005 `recoveryReportText` takes the time in words from its caller
- [ ] T006 [US1] [US2] The report in `attachImpl`, its text in `recoverySummary`
- [ ] T007 docs/guides/professional.md; the text on the list of new texts
- [ ] T008 The planted faults of SC-004 as patches, not run
