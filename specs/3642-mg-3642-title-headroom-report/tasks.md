# Tasks: MG-3642 · Per-title headroom report under the current guards

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/headroom-contract.md
**Tests**: requested (AC-4: dev fixtures pin the output); one program `tests/mgl/chart_headroom_check.cpp`.

## Phase 1: Setup

- [ ] T001 Register the test program `chart_headroom_check` and tests `mgl.chart_headroom` (core), `cli.studio.chart_headroom` (cli) and `mcp.chart_headroom` (mcp) in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Factor the analyze metric pipeline out of `analyzeChart` into `chartScore(text, dialect, weights)` and `chartTerms(score, dialect, leadLane, inheritedKey)` in src/analysis/chart_analysis.cpp, declared in include/midigenesis/analysis/chart_headroom.h; v1 report bytes unchanged (MG-3637 v1 goldens)
- [ ] T003 Declare `headroomReport(const Json& input)` and `headroomOutputSchema()` in include/midigenesis/analysis/chart_headroom.h with the input fields of data-model.md ("at most 32 witnesses", "id 1-80 chars unique", chart text "at most 262,144 bytes")

## Phase 3: User Story 1 - term headroom (P1)

Independent test: core case on planted fixtures; every weighted term row, points arithmetic, best guard-passing value.

- [ ] T004 [US1] Implement input checks and refusals (`chart.headroom.weights`, `chart.headroom.witnesses`) and analysis of O, current and each witness (with `original` = O) in src/analysis/chart_headroom.cpp
- [ ] T005 [US1] Implement term rows (weight share, current value and score, current/missing points, best guard-passing score and witness, gain to best, alone-needed score, reachable) and title values (current CHART, chart_v2, needed points, best witness, above_goal strictly > 0.9, mixed bound, unknown rules of FR-015) in src/analysis/chart_headroom.cpp
- [ ] T006 [US1] Core test: term rows, arithmetic against an independent recomputation from the chart analyze report, never-best for failing witnesses, determinism, pinned SHA-256 in tests/mgl/chart_headroom_check.cpp

## Phase 4: User Story 2 - where the points sit (P1)

Independent test: slices name lanes, pairs (role separation only) and bars; not_applicable rule.

- [ ] T007 [US2] Implement lane, pitched-pair and bar slices of the current chart through `chartTerms` with the inherited key; rank by (1 - score) x notes with stable order; top 5 and below_full count; `not_applicable` when unknown on every slice in src/analysis/chart_headroom.cpp
- [ ] T008 [US2] Test: a planted lane move shows in role separation pairs; bar and lane lists ordered; long-form terms not_applicable on bars in tests/mgl/chart_headroom_check.cpp

## Phase 5: User Story 3 - feasibility under the guards (P1)

Independent test: planted verdicts; infeasible with blocking guard; unknown reasons.

- [ ] T009 [US3] Implement guard reading from verdict lanes (RG7 `register.flagged`; HD1/pcset30/bass_line `harmony_drift.rules.<name>.lanes`; legato/held_ratio `legato.rules.<name>.lanes`), binding by `hashes.final.source`, unknown reasons (no_verdict, verdict_error, verdict_unbound, verdict_mismatch, section_missing), E1 from `melody.interval_entropy` (fail when O - witness > 0.2; entropy_unknown), status feasible/infeasible/no_witness, blocked_by counts and blocking_guard tie order in src/analysis/chart_headroom.cpp
- [ ] T010 [US3] Test: all-failing witnesses give infeasible with the planted guard; report-only verdict still fails by lanes; mismatched and error verdicts unknown; no_witness; E1 fail on a planted flat lead in tests/mgl/chart_headroom_check.cpp

## Phase 6: User Story 4 - CLI and MCP parity (P2)

- [ ] T011 [US4] Add `studio chart headroom` (files, holdout refusal, verdict files up to 3 MiB matched by hash, unmatched or duplicate verdict refused, witness id = file name, duplicate names refused) and its catalog entry in src/cli/studio/studio_chart.cpp
- [ ] T012 [US4] Add MCP tool `chart.headroom` (read-only, mgl.read, inline texts and verdict objects) in src/mcp/tools/mgl_tools.cpp and the parity row in src/mcp/cli_parity.cpp
- [ ] T013 [US4] Tests: CLI result equals the core object byte for byte; refusals; input files unchanged; MCP result equals core in tests/mgl/chart_headroom_check.cpp

## Phase 7: Polish and generated files

- [ ] T014 Regenerate catalogues (`cmake -DREASON=... -DCLASS=mcp,catalogs ... -P cmake/goldens_update.cmake`), tests/resources/generated/mcp/tool-catalog.md, the tool-safety census golden; add free-text fields to tests/ai/boundary/free-text-fields.tsv, the parity map tests/cli/studio/parity/parity-map.json, coverage map tests/cli/studio/audit/coverage-map.json, honesty reasons and the test audit as their checks require
- [ ] T015 Targeted tests after `git merge origin/cand/gate-1217`: `chart_headroom|chart_analysis`, the CLI/MCP/studio suites, and `ctest --preset agent-ninja-product`
- [ ] T016 Performance: one title with eight witnesses under 10 s (SC-006), measured in the core test and printed

## Dependencies

T001-T003 before all stories; US1 (T004-T006) before US2/US3 (they extend the same report); US4 after US1-US3. T014 after T011-T012. T015 last.

## Parallel opportunities

Within this single-file core, tasks are sequential; test writing (T006, T008, T010) can follow each implementation step.

## Implementation strategy

MVP = US1 (term headroom). Then slices (US2), guards (US3), surfaces (US4), generated files.
