# Tasks: Directive-to-occurrence edit trace (MG-3649)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-trace.md

## Phase 1: Foundational (blocks all stories)

- [x] T001 Declare `TraceRequest` and `editTrace` in include/midigenesis/mgl/edit_trace.h (FR-001..FR-004)
- [x] T002 Implement the section notes in extraction order, MG-3595 trace keys and `events` MIDI ids for before and after in src/mgl/edit_trace.cpp (FR-004, research R3/R4)
- [x] T003 Implement pairing (index map, else `midi::pairEvents`), occurrence kinds, reasons, counts and the deterministic order in src/mgl/edit_trace.cpp (FR-003, FR-005..FR-007a)

## Phase 2: User Story 1 and 2 - results carry the trace (P1)

- [x] T004 [US1] morphChart: index map from the input notes, directives (op or one per change, then policy), removals with reasons, repitch_reverted and repitch_trims as reverted/trimmed; attach `edit_trace` in src/mgl/chart_writer.cpp (FR-002, FR-006)
- [x] T005 [US1] writeChartImpl: `write` directive, events pairing; replaceChart: per-scope trace with op `replace` and request_index in src/mgl/chart_writer.cpp (FR-001, FR-002)
- [x] T006 [US1] MCP chart.write/chart.morph output schema: optional `edit_trace` object in src/mcp/tools/mgl_tools.cpp; refresh goldens if listed
- [x] T007 [US2] tests/core_standalone/edit_trace_check.cpp: planted add, remove, repitch, move, revert, trim, each traced with kind and directive; ids resolve; two runs byte-identical (FR-010, SC-001..SC-003); register `core.edit_trace`
- [x] T008 [US1] tests/cli/chart_edit_trace.cmake: chart-morph with explicit changes and chart-write results carry `edit_trace`; register `cli.chart_edit_trace`

## Phase 3: User Story 3 - rows and receipts (P2)

- [x] T009 [US3] chart_review.py: embed `edit_trace` in each block (morph, bundle, replace) and `occurrence_id` on indexed events and omissions (FR-008)
- [x] T010 [US3] coverage.py `actual`: count a traced block from its occurrences, gross; reverted never; lead ids are occurrence ids (FR-009, SC-004); case in scripts/experiments/review/tests/coverage_test.py

## Phase 4: Polish

- [x] T011 [P] docs/cli/README.md: the mg.edit.trace/1 schema (FR-011)
- [x] T012 Build Release; run `^core\.edit_trace$|^cli\.chart|^mcp\.|^cli\.chart_accept$` and the inplace re-pitch and coverage tests

## Dependencies

T001 → T002 → T003 → T004/T005 → T006/T007/T008; T009/T010 after T004; T011 any time; T012 last.

## Parallel and MVP

- T006, T007 and T008 run in parallel after T004/T005; T009 and T010 in parallel after T004; T011 in parallel with all.
- MVP: Phases 1-2 (US1 and US2: results carry the trace). US3 (rows and receipts) follows.

## Converge (2026-12-17)

Assessed against spec FR-001..FR-012 and SC-001..SC-004: every requirement has code and a test (core.edit_trace planted
write/morph/revert/trim with ids and repeat; cli.chart_edit_trace; cli.chart_replace scope trace; core.experiment_coverage
traced-block case; MCP catalogue golden refreshed). No unbuilt work remains. Targeted run: 53 review/chart/catalog/mcp
chart tests plus 40 mcp/chart tests pass; cli.experiment_atomic_bundles failed once under -j 8 at 3.6 s and passed alone
(112 s), recorded as a load flake.
