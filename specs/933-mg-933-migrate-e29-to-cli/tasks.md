# Tasks: Migrate E29 loop vs best-of-N to the CLI with its equivalence proof (MG-933)

**Input**: design documents in `specs/933-mg-933-migrate-e29-to-cli/` (plan.md, spec.md, research.md, data-model.md,
contracts/entry-e29.md, quickstart.md)
**Prerequisites**: MG-909, MG-907, MG-922, MG-899, MG-900, MG-902 on main (`git log main`), the shared entry command of
MG-930 (its T003-T006), then `git merge main` and reconfigure `cmake --preset windows-msvc-ninja` in the slot.
**Tests**: required by the spec (FR-006, FR-008, FR-010, FR-012).

## Phase 1: Setup

- [X] T001 Merge main once the predecessors are on main, resolve and commit in one go, reconfigure the slot preset; record the oracle revision (merge-base before the E29 rewrite) in specs/933-mg-933-migrate-e29-to-cli/quickstart.md
- [X] T002 Reuse the MG-930 oracle export fixture (tests/evidence/entries/CMakeLists.txt) for scripts/experiments/e29 and add the E29 oracle harness that sets the module SONG_IDS constant to the development ids, as the old test sets module constants (G3)

## Phase 2: Foundational

- [X] T003 Confirm the shared entry command and recorded-input reader (tools/evidence/entries/entry.cpp, recorded.cpp) read steps.json `runs` entries with call numbers `{run, log, trace, curve, export}` (each "MG-909 call numbers or null"); extend the loader only if E29 needs it
- [X] T004 Link the MG-922 trace core (Qt-free) into mg_evidence in tools/evidence/CMakeLists.txt if it is not already reachable through mg_core

## Phase 3: User Story 1 - short step list (P1)

- [X] T005 [US1] Implement run records in tools/evidence/entries/e29.cpp: evaluation summaries from the recorded `auto log` (note share over `brief.key` and `chord_fit.*`, failed ids, plan_ok over PLAN_FIELDS, objective, guard flag, seam ids, seams with the `seam.` prefix rule), locate fault counts, curve points, and the trace (AUC, first_full, stop rule D, plan_ok_at_first) from the recorded `auto log --trace` (G1)
- [X] T006 [US1] Implement the run files in tools/evidence/entries/e29.cpp: cells with O as the best-of-12 trace or the first failing status, traces.jsonl (sort_keys, one line per run), anytime-curves.json, stop-rules.json (13 RULES, D minus fixed-8 at the 90% percentile bootstrap, margin -0.05, first_full_after_iteration_3, rerun_census), objective-seam-ids.json (indent 1, unsorted as today), repair-vs-resample.json (48 cases, by_construction label, restored rounds 1-4, exact one-sided McNemar), the C13 raw table
- [X] T007 [US1] Implement the result in tools/evidence/entries/e29.cpp: census k (G2), primary (Wilcoxon exact or sign test under the fallback, HL with percentile bootstrap, MDE with bound 5.0 and the old note), secondaries L-R, L-G, L-S and the McNemar with raw p only, secondary block (end_of_budget_full, evaluations_to_first_full, guards, faults, plan_level_by_construction, stop_rules, repair_vs_resample, recorded_plan_stratum), outcome rule and every old reason text; early results `no_binaries` and `no_command` from steps.json `early`
- [X] T008 [US1] Recorded-plan stratum aggregation in tools/evidence/entries/e29.cpp (groups by provider|label, itt and per-protocol cells, mean AUC L and O; not_estimable with the old reason when `recorded.absent` is set) (G5)
- [X] T009 [US1] Constants table and `describe` in tools/evidence/entries/e29.cpp (contracts/entry-e29.md list, the five DEVIATIONS notes); SONG_IDS overridable in test mode only
- [X] T010 [US1] Rewrite scripts/experiments/e29/analysis.py as the step list (50-120 lines): binaries check, cell loop with fresh workspaces, the old calls with their argv, the declared `auto log --trace --trace-budget B` after each `auto log`, O singles stopping at the first failure, L24 and rerun runs, recorded stratum selection through corpus.py, steps.json, then `mg_evidence entry analyze --entry E29`
- [X] T011 [US1] Source check in tests/evidence/entries/test_entries.cpp: the E29 script has 50-120 lines and no summary, best-so-far, AUC, stop-rule, guard, failed-constraint, raw-table or statistics function (fails on a planted one)

## Phase 4: User Story 2 - equivalence proof (P1)

- [X] T012 [P] [US2] Capture real offline studio outputs on a development plan (loop, resample, greedy, single; budgets 12 and 24) into tests/evidence/entries/e29/real/ with a sha256 manifest; key-presence test over the contracts/entry-e29.md key list (condition 9)
- [X] T013 [US2] Point tests/r6/e29/test_e29.py `ANALYSIS` at the oracle export (load path only, no assertion edit); `research.r6_e29` passes
- [X] T014 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake: `mg_evidence equiv run --entry E29 --old-rev <oracle> --inputs dev|synthetic --dev-bin` (at most 3 briefs x 2 seeds) with the SONG_IDS override on both sides; require 0 different fields besides the listed `overrides` block; the declared trace calls are the only call-plan additions
- [X] T015 [US2] Failure paths in tests/evidence/entries/test_entries.cpp and equiv_entry.cmake (planted cases only here): a crash or timeout of a run (technical failure), census k < 5 and incomplete briefs (not_estimable), the runner not_run record; the five MG-909 refusals and the planted extra and reordered calls give their record
- [X] T016 [US2] Trace cross-check test: for every D run the trace values from `auto log --trace` equal the old Python summary, best_trace, auc, first_full and stop_index(("D",)) over the same recorded log (G1)
- [X] T017 [US2] Register CTest `research.r7_equiv_e29` (label research, timeout 900) in tests/evidence/entries/CMakeLists.txt
- [X] T018 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e29.md: inputs and classes, per-field verdicts (from `mg_evidence equiv report`), failure records, constants census, the `overrides` note, code-identity fields, proposed path-map rows, and the G4 proposal to research (tie count from the raw table, limitations L9)

## Phase 5: User Story 3 - pinned behaviours and constants (P1)

- [X] T019 [US3] Three pinned tests in tests/evidence/entries/test_entries.cpp: census k < 5 gives not_estimable "not testable on this fixture set" even with a planted strong L-O contrast; zeros and tied magnitudes give the old p, estimate and interval and the raw table lists every brief difference; an early-stopping run keeps its last best-so-far value to 12 and its AUC is the mean of 12 values equal to the trace
- [X] T020 [US3] Tests: describe equals the old Python constants; overrides appear in result.json and manifest.json; planted registered-mode override refused (`entry.refused.overrides_registered`); planted result with `overrides` rejected by the result check

## Phase 6: Polish

- [X] T021 `freeze --check` OK with entry text, claim-table rules, multiplicity registry, decision-rules.md and pre-run rows byte-unchanged; final `git merge main`, one full Release ctest through the token (`-j 8 --timeout 900`), `ctest -R "^(governance|docs)\."`, checklists 0 unchecked; evidence notes in quickstart.md

## Phase 7: Lead and research rulings of 2026-12-07 (new tasks; relayed by the lead)

- [X] T022 Research ruling (E29 ties, approach accepted): result.json stays byte-identical; `mg_evidence` computes the tie count from the raw table into numbers.md and names the source path; L9 is a separate later change (not touched here)
- [X] T023 Condition 9/10: classify every studio key E29 reads from its emitter (src file:line) as required or optional; required missing -> exit 5 plus technical-failure record, optional keeps the old default exactly; one planted missing-key case; old silent defaults listed in docs/lab/engineering/rounds/round7/equivalence/e29.md
- [X] T024 Condition 5 where E29's old script raised: the new exit 5 technical-failure record gives the same unit class (planted case, if E29 has a raise path)

## Dependencies

Setup -> T003/T004 -> T005 -> T006/T007/T008/T009 -> T010 -> US2; US3 after T005-T009. T012 runs beside T005-T009.

## Parallel examples

- T012 (captures) beside T005-T008. T019/T020 independent of T014.

## Implementation strategy

MVP: T005-T010 with the D equivalence of T014; then failure paths, pins, constants, report.
