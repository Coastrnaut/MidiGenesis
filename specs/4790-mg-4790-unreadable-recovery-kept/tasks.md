# Tasks: A recovery file the studio cannot read is kept and named

**Input**: spec.md, "State on main (2026-12-31)". The tasks of the first design (T001 to T013) are replaced: MG-4496 and MG-4877 did that work.

- [ ] T001 [US1] [US2] Write `unreadableFileSurvivesSaveAndClose` in tests/gui/test_recovery_journal_kept.cpp: a damaged file, a newer version's
  file, and a whole song followed by a newer version's record keep their bytes through start, autosave, save, more work and close (FR-002, FR-003)
- [ ] T002 Build and run test_recovery_journal_kept and test_mg4877_window_journals; name the log here (SC-001 to SC-005)
- [ ] T003 A reader compares the table "State on main" with the code (FR-001 to FR-007)
