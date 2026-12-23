# Tasks: MG-2999

- [x] T001 [US1] Add the case `analysis.playing_articulation` in `tests/analysis/playing_report_check.cpp` (SC-001, SC-002)
- [x] T002 [US1] Count pedal, gate and overlap in `src/analysis/playing_report.cpp` (FR-001 to FR-004)
- [x] T003 Register the test and its audit row; compile
- [X] T004 Run the test. Run deferred to the final test run. (met: analysis.playing_articulation passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Phase 2: Convergence (2026-12-12)

The code was compared with spec.md and the contract. Found and done:

- [x] T005 Strummed chords counted as overlaps; starts close together are now one chord (spec, code and planted case).
- [x] T006 The new sort has its row in `tests/core_standalone/order_sites.tsv`.

Nothing else is missing.
