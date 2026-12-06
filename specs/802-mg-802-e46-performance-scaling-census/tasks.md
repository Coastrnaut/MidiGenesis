# Tasks: E46 performance scaling census (MG-802, R6-157)

**Input**: spec.md, plan.md, data-model.md, contracts/e46-census.md

## Phase 1: Setup

- [X] T001 Freeze check: E46 entry sha256 `4d83efef…f86c013b` in scripts/experiments/frozen.json; registry entry (feature MG-802, runner E46) in scripts/experiments/evidence_registry.json

## Phase 2: User Story 1 - time the frozen grid and describe the scaling (P1)

**Independent test**: `research.r6_e46`

- [X] T002 [US1] Write research.r6_e46 test-first in tests/r6/e46/test_e46.py: simulated studio CLI returning mg.bench.v1 reports with planted medians (pipeline median = c * notes^k gives slope k); two complete censuses -> support, primary = census-1 pipeline slope with range over both, n_units 35; a missing stage in one cell -> not_estimable naming census, cell and stage; a failed stage / report outcome stage_failed -> not_estimable; a missing cell -> not_estimable; no `bench run` in the catalog -> not_estimable with coverage; crash or timeout of a census -> excluded, not_estimable; labels (load note, host, build) present; no p, no interval; no process/socket import; bounded dry run of the real entry (GRID "full" -> "smoke", iterations 30 -> 2, expected cells 35 -> 4; skip line plus OK line without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [X] T003 [US1] Implement scripts/experiments/e46/analysis.py census part (catalog, two `bench run --params` calls with a 86400 s limit, void checks, least-squares slopes on ln/ln, primary and range, labels, cells.tsv, bench-census-N.json)

## Phase 3: User Story 2 - secondary figures and the repeat noise figure (P2)

- [X] T004 [US2] Extend tests/r6/e46/test_e46.py: stage shares over the five component stages sum to 1 per census; repeat ratio per cell and stage with median/min/max per stage; a stage with slope > 1.0 in both censuses listed under slope_above_1 while the outcome stays support; a zero median left out and listed; unmeasurable secondaries (per-cell peak memory, 160 x 8, metric-set ablation, realism points) not_estimable with reasons
- [X] T005 [US2] Implement the secondaries in scripts/experiments/e46/analysis.py (stage shares, repeat ratios, engine medians, peak working set per invocation, slope_above_1, not_estimable secondaries, DEVIATIONS for the bench mismatches)

## Phase 4: Polish

- [X] T006 Add the E46 row to scripts/experiments/README.md
- [X] T007 Run `ctest -R "^research\.r6_e46$"` through the build token; fix until green
- [ ] T008 Test-count check `ctest -N -R "^(research\.r6_e46)$"` gives 1; full Release ctest after merging main (count check done: 1 test; full Release ctest pending the final merge of main)
- [X] T009 Evidence of the dev test run under .autonomy/evidence/MG-802/ (command, exit code, log sha256, revision; local only)
- [ ] T010 RUN OF RECORD (open until MG-769; outside ctest, no other timed work started by the agent): `python -I scripts/experiments/run_experiment.py E46 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, cells.tsv, bench-census-1.json, bench-census-2.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-46/

## Dependencies

T001 first; T002 before T003; T004 before T005; T003 before T005 (same file); T010 waits on MG-769. MVP: Phase 2.
