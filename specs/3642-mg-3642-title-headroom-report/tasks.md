# Tasks: MG-3642 · Per-title headroom report under the current guards

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/headroom-contract.md
**Tests**: requested (AC-4: dev fixtures pin the output); one program `tests/mgl/chart_headroom_check.cpp`.

## Phase 1: Setup

- [x] T001 Register the test program `chart_headroom_check` and tests `mgl.chart_headroom` (core), `cli.studio.chart_headroom` (cli) and `mcp.chart_headroom` (mcp) in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Factor the analyze metric pipeline out of `analyzeChart` into `chartScore(text, dialect, weights)` and `chartTerms(score, dialect, leadLane, inheritedKey)` in src/analysis/chart_analysis.cpp, declared in include/midigenesis/analysis/chart_headroom.h; v1 report bytes unchanged (MG-3637 v1 goldens)
- [x] T003 Declare `headroomReport(const Json& input)` and `headroomOutputSchema()` in include/midigenesis/analysis/chart_headroom.h with the input fields of data-model.md ("at most 32 witnesses", "id 1-80 chars unique", chart text "at most 262,144 bytes")

## Phase 3: User Story 1 - term headroom (P1)

Independent test: core case on planted fixtures; every weighted term row, points arithmetic, best guard-passing value.

- [x] T004 [US1] Implement input checks and refusals (`chart.headroom.weights`, `chart.headroom.witnesses`) and analysis of O, current and each witness (with `original` = O) in src/analysis/chart_headroom.cpp
- [x] T005 [US1] Implement term rows (weight share, current value and score, current/missing points, best passing score and witness, gain to best, `alone` {bound_class conditional, assumptions, needed_score, reachable}) and title values (current, O and parent CHART, chart_v2 with `chart_v2_assumptions`, needed points, best single passing witness by highest v1 with `raw_v1_above_0_90` strictly > 0.9, `gap_from_best_points`, `gain_vs_O`/`gain_vs_parent` > 1e-9, `use` "triage only; F19 decides credit", unknown rules of FR-015); delete `mixed_bound` from the report and the output schema, in src/analysis/chart_headroom.cpp
- [x] T006 [US1] Core test: term rows, arithmetic against an independent recomputation from the chart analyze report, never-best for failing witnesses, determinism, pinned SHA-256 in tests/mgl/chart_headroom_check.cpp

## Phase 4: User Story 2 - where the points sit (P1)

Independent test: slices name lanes, pairs (role separation only) and bars; not_applicable rule.

- [x] T007 [US2] Implement lane, pitched-pair and bar slices of the current chart through `chartTerms` with the inherited key; rank by (1 - score) x notes with stable order; top 5 and below_full count; `not_applicable` when unknown on every slice in src/analysis/chart_headroom.cpp
- [x] T008 [US2] Test: a planted lane move shows in role separation pairs; bar and lane lists ordered; long-form terms not_applicable on bars in tests/mgl/chart_headroom_check.cpp

## Phase 5: User Story 3 - no passing witness, and why (P1)

Independent test: planted verdicts; `no_passing_witness` (heuristic) with each witness's first unresolved guard; unknown reasons.

- [x] T009 [US3] Implement the twelve guards in fixed order (RG7, HD1, pcset30, bass_line, legato, held_ratio, E1, silent_140, length_141, terms_equal_O, stamp, acceptance) read from verdict lanes (never blocking flags) with binding by `hashes.final.source`, unknown reasons (no_verdict, verdict_error, verdict_unbound, verdict_mismatch, section_missing, lanes_missing, entropy_unknown, receipt_missing, stamp_mismatch, rule_hashes_missing, verdict_pending, verdict_inconclusive), `passing`, `first_unresolved_guard`; status `passing_witness`/`no_passing_witness`/`no_witness` with `status_basis` heuristic, `proven_bound` {none, reason}, `blocked_by` and `top_unresolved_guard` (fixed-order ties); no `infeasible` value, in src/analysis/chart_headroom.cpp
- [x] T010 [US3] Test: all-unresolved witnesses give `no_passing_witness` with the planted first unresolved guards; report-only verdict still fails by lanes; mismatched, error, pending and inconclusive verdicts unknown; old stamp unknown; no_witness; the output never contains `infeasible` or `mixed_bound`, in tests/mgl/chart_headroom_check.cpp

## Phase 6: User Story 5 - CLI and MCP parity (P2)

- [x] T011 [US5] Add `studio chart headroom` (files, `--parent`, holdout refusal, verdict files up to 3 MiB matched by hash, unmatched or duplicate verdict refused, witness id = file name, duplicate names refused) and its catalog entry in src/cli/studio/studio_chart.cpp
- [x] T012 [US5] Add MCP tool `chart.headroom` (read-only, mgl.read, inline texts and verdict objects) in src/mcp/tools/mgl_tools.cpp and the parity row in src/mcp/cli_parity.cpp
- [x] T013 [US5] Tests: CLI result equals the core object byte for byte; refusals; input files unchanged; MCP result equals core in tests/mgl/chart_headroom_check.cpp

## Phase 7: Polish and generated files

- [x] T014 Regenerate catalogues (`cmake -DREASON=... -DCLASS=mcp,catalogs ... -P cmake/goldens_update.cmake`), tests/resources/generated/mcp/tool-catalog.md, the tool-safety census golden; add free-text fields to tests/ai/boundary/free-text-fields.tsv, the parity map tests/cli/studio/parity/parity-map.json, coverage map tests/cli/studio/audit/coverage-map.json, honesty reasons and the test audit as their checks require
- [x] T015 Targeted tests after `git merge origin/cand/gate-1217`: `chart_headroom|chart_analysis`, the CLI/MCP/studio suites, and `ctest --preset agent-ninja-product`
- [x] T016 Performance: one title with eight witnesses under 30 s (SC-006), measured in the core test and printed

## Phase 8: Revision 2 (Codex round 6)

- [x] T017 Merge origin/proto/1217 (MG-3640 verdict `e1`, `rule_hashes`, `lane_counts`) into feat/mg-3642-headroom in one commit, reconfigure (`cmake --preset windows-msvc-ninja`) and rebuild
- [x] T018 [US4] E1 rows for current, parent and each witness: `o`, `value`, signed `slack` = 0.2 - (o - value); carry the verdict `e1` block (delta, outcome, blocking_mode, registration status, moving_intervals, flags, lead); add `e1_lead_mismatch` when the verdict lead lane code differs from the measured lead lane, in src/analysis/chart_headroom.cpp
- [x] T019 [US4] RG7 numbers per lane (o_min, o_max, envelope [o_min - margin, o_max + margin], o_median, cand_median, shift, median_slack, out, total; margin and max shift from the verdict rule, default 7) and decision-154 numbers (HD1 same_interval/share/slack to 0.5; pcset30 new_pc/share/slack to 0.30; bass_line lowest/changed; legato longer_than_o/largest_stretch; held_ratio ratio/slack to 1.25), `missing_lanes` -> `lanes_missing`, in src/analysis/chart_headroom.cpp
- [x] T020 [US4] Guards silent_140 (measured with 0 new silent/unknown/unresolved passes; new silent fails; else receipt_missing), length_141 (`lengths.below` 0 passes; else receipt_missing), terms_equal_O (known metric terms and lead lane vs O), stamp (`128-142+RG7+HD1+E1` plus `rule_hashes`) and acceptance (`strict pass`, or `retained reference` whose causes all start `CHART ` or `gain against `), in src/analysis/chart_headroom.cpp
- [x] T021 [US4] Decision-171 population for the current chart (vs O) and each witness (vs O and vs current): per lane notes, distinct onsets, added/removed by (onset, key) multiset matching, lead moving intervals, label fixed/in_place/changed and era text; carry verdict `lane_counts`, in src/analysis/chart_headroom.cpp
- [x] T022 [US4] Conditional ceilings: `ceilings` array with `ceil_frozen5` (stepwise_ratio, velocity_range, microtiming, meter_coherence, syncopation frozen; others at 1; assumptions listed; bound_class conditional), never compared with 0.90, in src/analysis/chart_headroom.cpp
- [x] T023 [US4] Update `headroomInputSchema` (parent) and `headroomOutputSchema` for every new field in src/analysis/chart_headroom.cpp; CLI `--parent` in src/cli/studio/studio_chart.cpp
- [x] T024 [US4] Tests: planted pending verdict and inconclusive term set not passing; stamp mismatch unknown; E1 slack sign both ways and the short-lead flag carried; RG7 and decision-154 numbers equal the planted verdict values; 171 add/remove counts on a planted added note; ceil_frozen5 assumptions listed, in tests/mgl/chart_headroom_check.cpp
- [x] T025 Pin the two output SHA-256 values (kPinnedFunk, kPinnedIndustrial) from the first passing run in tests/mgl/chart_headroom_check.cpp

## Dependencies

T017 first; T001-T003 before all stories; US1 (T004-T006) before US2/US3 (they extend the same report); US4 after US1-US3. T014 after T011-T012. T018-T024 after T009; T025 after T024; T014 after T023; T015 last.

## Parallel opportunities

Within this single-file core, tasks are sequential; test writing (T006, T008, T010) can follow each implementation step.

## Implementation strategy

MVP = US1 (term headroom). Then slices (US2), guards (US3), surfaces (US4), generated files.
