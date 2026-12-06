# Tasks: E03 X3b parameter adherence (MG-784, R6-054)

**Input**: spec.md, plan.md, data-model.md, contracts/e03-analysis.md

## Phase 1: Setup

- [ ] T001 Freeze check: E03 entry sha256 `af5c7f5c…c14b` in scripts/experiments/frozen.json and the E03 row in scripts/experiments/evidence_registry.json and scripts/experiments/multiplicity_registry.json (key `E03.primary`, family C16-R1); no change to docs/lab/round6/
- [ ] T002 Allow tests/r6/e03/ in governance.r6_no_python_tooling (tools/repo_check/checks/no_python_tooling.cpp, permanent entry beside tests/r6/e65/) and list test_e03.py in the python-checks programs of tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: User Story 1 - parameter adherence decided (P1)

- [ ] T003 [US1] Write research.r6_e03 test-first in tests/r6/e03/test_e03.py: grid sizes (5 x 24 x 11 x 3 and 3 x 3 x 24 x 3), plan edits per contract, measures on synthetic MIDI; a simulated studio CLI with planted responses (all monotone -> support; one parameter flat -> null naming it, MDE stated; one parameter reversed -> contrary; a dead zone -> not support and listed; no export / crash / refused cell -> not_estimable with coverage and the exclusion listed; fallback active -> sign test p); result keys pass the runner's validity check (one primary p_raw, secondary p with ids, no adjusted value); no process/socket import; and a bounded dry run of the real E03 entry (2 songs, 1 seed) on a planted root with the slot's binaries; register in tests/r6/experiments.cmake (LABELS research, PASS_REGULAR_EXPRESSION "r6_e03: OK", TIMEOUT 300)
- [ ] T004 [US1] Implement scripts/experiments/e03/analysis.py: discover `export`, plan edits, realisation per cell with exclusions, measures (smf.py), per-song rho, Wilcoxon (or sign test under the fallback) of rho - 0.9, intersection-union p, estimate/interval/MDE, outcome rules, per-song.json, coverage; reads only tests/fixtures/r6/main (never out/r6-holdout, FR-009)

## Phase 3: User Story 2 - secondaries (P2)

- [ ] T005 [US2] In scripts/experiments/e03/analysis.py: permutation test of rho = 0 per parameter (secondary ids), dead-zone share and no-effect share, RT-C16-2 verdict, TENSION x ENERGY interaction coefficient (median, percentile bootstrap interval, no p); covered by planted cases in tests/r6/e03/test_e03.py

## Phase 4: Polish

- [ ] T006 Add the E03 row to scripts/experiments/README.md
- [ ] T007 Build through the build token and run `ctest -R "^research\.r6_e03$"` plus governance.r6_no_python_tooling, governance.r6_test_honesty and governance.r6_repo_check_helpers; fix until green
- [ ] T008 Run of record: waits on MG-769 (evidence build freeze); pass needs the frozen-build run. `python -I scripts/experiments/run_experiment.py E03 --bin-root <main>/out/r6-evidence/<commit>` from a clean tree writes result.md, result.json, per-song.json, manifest and attempts.jsonl under docs/lab/engineering/rounds/round6/results/E-03/ (outcome, estimate, interval, raw p, MDE; the Back-to-the-paper field quoted in converge)

## Dependencies

T001, T002 first; T003 before T004 and T005; T007 after T004-T006; T008 waits on MG-769.

## Parallel

T002 and T006 touch disjoint files and can run beside T003.
