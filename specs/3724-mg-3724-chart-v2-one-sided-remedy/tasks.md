# Tasks: CHART remedy round 2 (MG-3724)

Round 1's tasks (v2 one-sided rules files) are in Git history at 7e96b5c44d; round 2 replaces them (decision 309).

## Phase 1: Setup
- [X] T001 Verify MidiGenesis-tmp/chart2/lock/SHA256SUMS (before) and check build-tokens/QUIET is absent

## Phase 2: User Story 1 - parent-fixed family set (P1)
- [X] T002 [US1] In src/analysis/v4_target.cpp checkTarget, after both songs are scored, compute the credited families over the parent's `scored` families (edit unscored counts 0; edit-only families listed in `left_out`), set v4 `graded`, `chart` (gate_value x graded) and the verdict from them, keep `graded_own`
- [X] T003 [US1] Add case `credited` to tests/analysis/v4_target_check.cpp and ctest `analysis.chart_credited_families` in tests/analysis/CMakeLists.txt: an emptied family counts 0 and the CHART does not rise (AC-3a); a newly scored family is left out (AC-3c)

## Phase 3: User Story 2 - capped hook_development and energy_arc (P1)
- [X] T004 [US2] In src/analysis/v4_target.cpp credit hook_development and energy_arc at min(edit, parent) with `capped` true and the rule name `parent_families_capped/1` in v4 `credited`
- [X] T005 [US2] Extend case `credited` in tests/analysis/v4_target_check.cpp: a raised capped family is credited at the parent's value, a lowered one at the edit's (AC-3b); `target check P P` gives v4 graded equal to v1 graded (no-op identity)

## Phase 4: User Story 3 - one §9 rerun (P1)
- [X] T006 [US3] Build (`--target mg_core_tests midigenesis`, through the build token) and run the targeted tests (`analysis.chart_credited_families`, `analysis.fault_*`, `analysis.range_bounds_program`, `cli.target_*`, `cli.fault_check`, `cli.occurrences_join_position`)
- [X] T007 [US3] Copy the binary with its Qt DLLs to MidiGenesis-tmp/chart2/remedy2-<sha>/bin with SHA256SUMS; copy the round-1 scripts to remedy2-<sha>/scripts and adapt them (rules from lock/, Rock from lock/unlocked; credited family rises; no-op identity rows `check P P`; headroom)
- [X] T008 [US3] Run the rerun once (C0-C10 rows, identity rows, v1 165 and census), analyse, and write chart2/s9-remedy2-<sha>.md, .json and SHA256SUMS with the hook refusal counts, the hook sentence, C1 per genre, rises per family, the R3 disposition and the headroom count; per-title headroom stays in remedy2-<sha>/out

## Phase 5: Polish
- [X] T009 Verify lock/SHA256SUMS (after); record the results and the outcome (no tuning after the run) in this file

## Dependencies and strategy

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. T002/T004 edit the same function, so they run in
order; no parallel tasks. MVP: User Story 1 (R1 closes the missing-data path). Each story is tested by its planted
cases; User Story 3 by the report.

## Implementation notes (Skill run 2026-12-19)

- T001: lock/SHA256SUMS verified before (all OK); QUIET absent.
- T002-T005: `creditFamilies` in src/analysis/v4_target.cpp (rule `parent_families_capped/1`); case `credited` in
  tests/analysis/v4_target_check.cpp, ctest analysis.chart_credited_families.
- T006: build of mg_core_tests and midigenesis at 870bf129b1 (code as at the implement WIP commit); targeted run 21/21
  (analysis.chart_credited_families, analysis.fault_* 14, analysis.range_bounds_program, cli.target_lanes,
  cli.target_section_lines, cli.fault_check, cli.occurrences_join_position, cli.chart_bytes_mg3527).
- T007: MidiGenesis-tmp/chart2/remedy2-870bf129b1/bin with SHA256SUMS (midigenesis.exe 1f7b3164...); scripts adapted
  (run.py all|C0|self, analyse.py credited rises, v1_and_census.py identity and headroom, report.py); kept variant
  tables match (8/8 genres).
- T008 (rerun at 870bf129b1, one run, floor 1, locked rules): report MidiGenesis-tmp/chart2/s9-remedy2-870bf129b1.md / .json
  with SHA256SUMS (md 9c2333d7, json eed862c8). 11143 check rows, 0 errors. Outcome FAIL on one cell: eligible_old Jazz
  C6, 2/31 rising (93.5% no gain, bar 95%; both rises groove_lock, 0.003 and 0.005, C0 noise 0); every other cell of
  pooled 7, pooled 8 and the eight genres on all, eligible_old and eligible_new passes. Pop C1 0/133 (R3 fallback not
  needed). C10 0 rises. Capped-family credited rises 0 by construction. v1 165 single-song CHART equals the lock (median
  0.870, 114 below 0.90, no family difference). Headroom under R2: 65 of 165 titles can reach 0.90 (100 cannot).
  Identity: C0 parent columns equal round 1's locked rows 1013/1013; the self pass found 130/1013 parents 1 ULP apart
  (summation order, below the 1e-9 rise floor); fixed at 5010777667 (planted order case), self pass rerun on that binary:
  1013/1013 bit-identical. No tuning after the run; per FR-006 there is no re-lock, and the result goes to research and
  the owner (option A default).
- T009: lock/SHA256SUMS verified after (all OK). No golden or fixture moved.
