# Tasks: MG-3547

- [x] T001 [US1] Write `tests/core_standalone/low_tuning_everywhere_check.cpp` (SC-001, SC-002)
- [x] T002 [US1] Add `roleRangeInSong` and use it in AI phrase, evolution, both catalogs, variations and regeneration (FR-001, FR-002)
- [x] T003 [US2] Register planner, register plan, voice checker, theory report, orchestration report (FR-001)
- [x] T004 Register the test and its audit row; compile
- [x] T005 Run the test. Run deferred to the final test run. _[ran: core.low_tuning_everywhere Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Convergence

2026-12-12: every place of FR-001 calls `roleRangeInSong`, `instrumentInSong` or `tunedRange`; the places of research R4 are unchanged. Compiled, not run. Only T005 is open.
