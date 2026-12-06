# Tasks: Automatic preregistration-deviation report

**Input**: Design documents from `specs/706-mg-706-automatic-preregistration-deviation-report/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/deviation-report.md, quickstart.md
**Tests**: requested (named tests first): governance.r6_deviation_planted, governance.r6_deviation_report

## Phase 1: Setup

- [X] T001 Register `governance.r6_deviation_planted` (`test_deviation.py planted`) and `governance.r6_deviation_report` (`test_deviation.py report` with the runner binaries) in tests/governance/CMakeLists.txt with `python -I`, LABELS governance, PASS_REGULAR_EXPRESSION `r6_deviation_planted: OK` / `r6_deviation_report: OK`, TIMEOUT 600
- [X] T002 Skeleton tests/r6/runner/test_deviation.py (modes `planted [--evidence FILE]` and `report`; imports run_experiment by path insert, reuses tests/r6/runner/plant.py)

## Phase 2: Foundational

- [X] T003 Class table (D1-D10, X1-X6 with name and severity: minor for D2, D9, D10, X1, X6; major otherwise), markers `<!-- mg-deviation-report:begin -->` / `end`, and `deviation_findings(inputs)` skeleton in scripts/experiments/run_experiment.py

## Phase 3: User Story 2 - Ten planted classes (P1)

**Goal**: each planted class is found with exactly its class; clean gives none. **Independent test**: governance.r6_deviation_planted.

- [X] T004 [P] [US2] Planted fixtures tests/r6/runner/planted_deviations/D1.json .. D10.json, extras.json (X1-X6 each once) and clean.json, each with entry, declared, manifest, attempts, result, analysis_committed_utc and `expect`
- [X] T005 [US2] Planted mode: every fixture gives exactly its expected classes and severities; clean gives 0 findings; `--evidence` writes deviation-selftest.json, in tests/r6/runner/test_deviation.py
- [X] T006 [US2] Implement the D checks (D1 per arm and on not_run, D2, D3, D4 with case default, D5 predicates `== != < <= > >= in` with failing malformed/undeclared, D6 UTC comparison, D7 call count and seq gaps, D8, D9, D10) in scripts/experiments/run_experiment.py
- [X] T007 [US2] Implement the X checks (X1 n short, X2 undeclared exclusion, X3 undeclared method from `stats` lines, X4 metric not computed, X5 stopping maximum, X6 seeds), sorted findings, not declared / not checked lists, in scripts/experiments/run_experiment.py

## Phase 4: User Story 1 - Generated section in every run (P1)

**Goal**: every finished run has the section with registry statement; outcome and exit unchanged. **Independent test**: governance.r6_deviation_report (runner part).

- [X] T008 [US1] Report mode, runner part: clean planted dry run (E94) section says none with the registry statement, outcome and exit unchanged, `stats` lines present; a planted declared.json with an undeclared arm gives D1 while the outcome stays, in tests/r6/runner/test_deviation.py
- [X] T009 [US1] Stats call log: `CALLS` and the outermost-call wrapper on wilson, mcnemar_exact, wilcoxon_signed_rank, bootstrap_ci, bootstrap_rank_biserial, spearman, spearman_bootstrap_ci, kendall_tau_b, holm in scripts/experiments/stats.py
- [X] T010 [US1] Runner: clear and copy `stats.CALLS` into attempts.jsonl (`kind: stats`) through `sys.modules`, read declared.json and the read-only git commit time, render the section (registry statement, findings or none, not declared, not checked) and append it to deviations.md in `Run.finish`, in scripts/experiments/run_experiment.py

## Phase 5: User Story 3 - Regenerate, keep hand notes (P2)

- [X] T011 [US3] Report mode: hand notes kept byte for byte and a deleted finding restored after `deviations --write`; a file without markers gets the section appended, in tests/r6/runner/test_deviation.py
- [X] T012 [US3] `deviations <run_dir> [--root] [--write]` sub-command (report JSON `midigenesis.r6.deviations.v1`, merge between markers, exit 0/2/3) in scripts/experiments/run_experiment.py

## Phase 6: User Story 4 - Round summary (P3)

- [X] T013 [US4] Report mode: summary of two folders (clean, with findings) has the rows, counts and the internal-registry statement, in tests/r6/runner/test_deviation.py
- [X] T014 [US4] `deviation-summary <run_dir>... [--out] [--root]` sub-command in scripts/experiments/run_experiment.py

## Phase 7: Polish

- [X] T015 Report mode: exit 2 on usage, 3 on an unreadable folder; no network module (socket, http, urllib) in the runner, in tests/r6/runner/test_deviation.py
- [X] T016 Reconfigure; run the acceptance regex, the existing runner tests (`^governance\.r6_(runner|stats_parity|claim_table)`) and governance/docs; evidence .autonomy/evidence/MG-706/{feature-tests.log, deviation-selftest.json}
- [X] T017 Full Release ctest after the group's final `git merge main`

## Dependencies

T001-T003 first; US2 (T004-T007) before US1 (T008-T010, which renders T006-T007 findings); US3 and US4 after US1; T016-T017 last.

## Parallel examples

T004 (fixtures) beside T003; T009 (stats.py) beside T006-T007 (run_experiment.py).

## Implementation strategy

MVP: US2 (the acceptance classes), then US1 (runner integration), then US3, US4, polish.

## Phase 8: Convergence

- [X] T018 Name a missing or unreadable result.json or attempts.jsonl under "Not checked" in the generated section (no finding invented) in scripts/experiments/run_experiment.py, with a report-mode assertion in tests/r6/runner/test_deviation.py, per spec Edge Cases (partial)
