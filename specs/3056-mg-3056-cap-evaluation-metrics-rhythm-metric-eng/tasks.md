# Tasks: MG-3056

- [x] T001 [US1] Write `tests/analysis/playing_report_check.cpp` with planted parts (SC-001, SC-002)
- [x] T002 [US1] Add the report in `src/analysis/playing_report.cpp` (FR-001 to FR-003)
- [x] T003 [US1] Show it in `src/cli/main.cpp` and the Quality panel `src/gui/panels.cpp` (FR-004)
- [x] T004 [US2] Show it in `src/mcp/tools/evaluation_tools.cpp` and `src/orchestration/song_tools.cpp` (FR-004)
- [x] T005 Register the test and its audit row; compile
- [X] T006 Run the test. Run deferred to the final test run. (met: analysis.playing_report passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

T002 before T003 and T004.

## Phase 2: Convergence (2026-12-12)

The code was compared with spec.md and the contract. Found and done:

- [x] T007 The text fields of the new MCP result stand in the list of untrusted text (`tests/ai/boundary/free-text-fields.tsv`).

Nothing else is missing.
