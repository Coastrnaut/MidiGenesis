# Tasks: E47 critique counterfactual fault recall (MG-803, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e47-result.md
**Tests**: research.r6_e47 (named in the R6-163 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E47's entry sha256 d7283f35...98c6 unchanged (no entry edit)
- [X] T002 Allow tests/r6/e47/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E47 analysis in scripts/experiments/")
- [X] T003 Write tests/r6/e47/frozen-mapping.json: {"path": "tests/r6/critique/counterfactual/mapping.json", "sha256": "fa00a4e39484b63074d96ecf38a8ffee705990789ac4f40747c15fe0a47ea247", "fault_list_version": 1}

## Phase 2: Tests first (US1, US2)

- [X] T004 [US1] Write tests/r6/e47/test_e47.py: simulated `ctx.studio` returning `critique counterfactual` envelopes per song; planted outcomes: perfect critic (support), chance-level critic (null, names margin not declared and the MDE), blind critic (contrary), missing command and changed mapping (not_estimable); no network/process imports in the analysis
- [X] T005 [US2] Add to tests/r6/e47/test_e47.py: one class never found (recall 0 with Wilson interval, others unaffected), diagnosis arm pointing away on > 25% of pairs (RT-C05-1 upheld), mock carry-through, BH-adjusted per-class p present
- [X] T006 [US1] Register CTest research.r6_e47 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e47: OK", TIMEOUT 600)

## Phase 3: Implementation (US1, US2)

- [X] T007 [US1] scripts/experiments/e47/analysis.py: catalog check, mapping pin check, one `critique counterfactual` call per song (first manifest seed, all classes, sizes 2 and 8, all arms), exclusions for crash/timeout, per-song differences, Wilcoxon one-sided (sign test when the runner's fallback is active), Hodges-Lehmann with percentile bootstrap (10,000, seed 20261203), MDE, outcome mapping, `DEVIATIONS` naming the exact baseline (D1)
- [X] T008 [US2] scripts/experiments/e47/analysis.py: arm tallies with Wilson 95%, per-class and per-size recall, per-class exact binomial p against the mean baseline with BH (q 0.05), persistence, guard, ablation, mock carry-through, RT-C05-1, coverage
- [ ] T009 [US1] Dry run of the real entry on a planted root with the slot binaries in test_e47.py (two songs; never of record), skip line when midigenesis_ws is absent

## Phase 4: Verification

- [ ] T010 Run `ctest --preset agent-ninja-release -R "^(research\.r6_e47|governance\.r6_no_python_tooling)$"` (count check: `-N -R "^research\.r6_e47$"` gives 1)
- [ ] T011 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E47 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-47/ (result.md, result.json, manifest.json, attempts.jsonl, deviations.md)

## Dependencies

T001-T003 -> T004-T006 -> T007-T008 -> T009 -> T010. T011 waits on MG-769.

## Parallel

T002 and T003 touch different files ([P]-safe); T004/T005 share test_e47.py (sequential).

## Strategy

MVP: US1 (primary and outcome). US2 secondaries next. US3 is the open run of record.
