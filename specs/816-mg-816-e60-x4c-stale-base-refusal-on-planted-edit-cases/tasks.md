# Tasks: E60 X4c stale-base refusal on planted edit cases (MG-816, R6-225)

**Input**: spec.md, plan.md, data-model.md, contracts/e60-cases.md

## Phase 1: Setup

- [X] T001 Freeze check: E60 entry sha256 `3d9fbb96…8ad866d15f` in scripts/experiments/frozen.json; registry entry (feature MG-816, runner E60) in scripts/experiments/evidence_registry.json
- [X] T002 Add `Context.workspace_import(config, source, into, seed)` to scripts/experiments/run_experiment.py (`midigenesis_ws import SOURCE --into DIR --format mgl --seed S --json`, attempt kind `setup`, not counted as a studio call)

## Phase 2: User Story 1 - Stale-base refusal census (P1)

Independent test: `research.r6_e60` (simulated workspace CLI with planted defects, bounded dry run).

- [X] T003 [US1] Write research.r6_e60 test-first in tests/r6/e60/test_e60.py: frozen cases.json equals make_cases(); 120 cases, 8 workspaces x 3 classes x 5; class order differs between workspaces; simulated CLI: all stale refused with ws.service.stale and controls committed -> support with rates 1.0, codes per class and counts per workspace; locked notes and tracks never edited; a stale disjoint commit -> contrary naming the defect; a refused control -> contrary; a crash -> excluded, not_estimable; a failed import -> its cases not observed, not_estimable; no p, no interval; no process/socket import; bounded dry run of the real entry (one song, one case per class; skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T004 [US1] Implement scripts/experiments/e60/analysis.py (make_cases, freeze check, workspace import per song, per-case info/snapshot/edit apply, rates, codes, per-workspace counts, outcome, cases-result.json and the cases.json copy, DEVIATIONS)
- [X] T005 [US1] Generate and commit scripts/experiments/e60/cases.json = make_cases() (LF, sorted keys)

## Phase 3: Polish

- [X] T006 Add the E60 row to scripts/experiments/README.md
- [X] T007 Run `ctest -R "^research\.r6_e60$"` through the build token; fix until green
- [ ] T008 Test-count check `ctest -N -R "^(research\.r6_e60)$"` gives 1; full Release ctest after merging main (count check done: 1 test; full Release ctest pending the final merge of main)
- [X] T009 Evidence of the dev test run under .autonomy/evidence/MG-816/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E60 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, cases-result.json, cases.json copy, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-60/

## Dependencies

T001 first; T002 before T004; T003 before T004; T004 before T005 (generator); T010 waits on MG-769. MVP: Phase 2.
