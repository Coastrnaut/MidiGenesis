# Tasks: E02 plan ablation suite, brief-level adherence and off-target effects

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e02-result.md. Tests are requested (named test `research.r6_e02`).

## Phase 1: Setup

- [ ] T001 Freeze check: E02 entry sha256 `92c294e4…f3061bb28` in scripts/experiments/frozen.json; multiplicity registry entry E02 (family C02-R1, key E02.primary, methods wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, mann_whitney_auc, holm; fallback sign_test) in scripts/experiments/multiplicity_registry.json

## Phase 2: Foundational

- [ ] T002 Add `write(song)` to scripts/experiments/smf.py (format, ppq, tracks of absolute-tick events of every kind read() returns; round trip read(write(read(b))) equal on the R6-004 dev realisations)

## Phase 3: User Story 1 - Flat vs full on notes-only form adherence (P1)

**Independent test**: `research.r6_e02`.

- [ ] T003 [US1] Write research.r6_e02 test-first in tests/r6/e02/test_e02.py: ablation rewrites on every R6-004 song (flat has one SECTION and no SECTIONS/IN clauses; not_ablatable when the element is absent), the segmentation on synthetic bar vectors (planted boundaries and recurrence labels), a simulated studio (reproduce, snapshot writing SMFs whose channel layout follows the plan's sections, adherence, metrics) with planted effects: flat loses form -> support with positive shift and raw p < 0.05; identical arms -> null; reversed -> contrary; fallback_active -> sign test p; result passes run_experiment.validate on the frozen entry; no process/socket import; bounded dry run of the real entry on a planted root (two songs, one seed; skip line plus OK without midigenesis_ws.exe); register in tests/r6/experiments.cmake, honesty-reasons.json and the no_python_tooling allow-list
- [ ] T004 [US1] Implement scripts/experiments/e02/analysis.py: statements and rewriters (FR-002), manifest before realisation, reproduce compile check, snapshot realisations, segmentation (FR-003), scores (FR-004), primary Wilcoxon/HL/MDE, outcome (FR-008), ablations.json, realisations.json, pairs.json, DEVIATIONS

## Phase 4: User Story 2 - Secondaries, off-target and manipulation checks (P2)

- [ ] T005 [US2] Extend tests/r6/e02/test_e02.py: THEME planted effect vs REGISTER none (ids, step-down flag on THEME only); key change under flat beyond 0.05 -> not equivalent and listed as off-target effect; metric TOST rows only for off-target baseline families; uncompilable ablation listed and dropped; no p-named key outside primary.p_raw and secondaries[i].p_raw
- [ ] T006 [US2] Implement THEME/REGISTER secondaries, key TOST, metric TOSTs, manipulation checks and offtarget.json in scripts/experiments/e02/analysis.py

## Phase 5: User Story 3 - S1/S2 and red-team checks (P3)

- [ ] T007 [US3] Extend tests/r6/e02/test_e02.py: sources absent -> S1/S2 not_estimable with coverage while S3 runs; RT-C15-1 equal looped metrics -> separation 0.5 upheld; RT-C17-1 swapped notes keep markers and are scored by the plan-shaped section check
- [ ] T008 [US3] Implement S1/S2 through the R6-220 loader (sha256-mismatch excluded and listed, prompt units, Claude and Qwen apart), RT-C15-1, RT-C17-1 (smf.write) and redteam.json in scripts/experiments/e02/analysis.py

## Phase 6: Polish

- [ ] T009 Add the E02 row to scripts/experiments/README.md
- [ ] T010 Run `ctest -R "^research\.r6_e02$"` through the build token; fix until green; test-count check gives 1; full Release ctest after merging main
- [ ] T011 Evidence of the dev test run under .autonomy/evidence/MG-783/ (command, exit code, log sha256, revision; local only)
- [ ] T012 RUN OF RECORD (open until MG-769; outside ctest): `python -I scripts/experiments/run_experiment.py E02 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree; result.md, ablations.json, realisations.json, pairs.json, offtarget.json, redteam.json, deviations.md, manifest under docs/lab/engineering/rounds/round6/results/E-02/

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009..T011; T012 waits on MG-769.

## Implementation strategy

MVP = US1 (the registered primary); US2 and US3 add secondaries and red-team rows in the same files.
