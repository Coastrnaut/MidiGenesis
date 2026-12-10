---
description: "Task list for MG-1048 stats oracle adjustments, bootstrap and parity"
---

# Tasks: Independent stats oracle, part b (MG-1048, F33-b)

**Input**: `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/` (spec, plan, research, data-model, contracts,
quickstart)

**Tests**: required (spec FR-004..FR-008). Goldens, planted, invalid and index files and the mutation rows come before
any oracle code (T003-T008 before T009).

**Implement gate**: starts only after MG-1047 is done in this branch and the lead names the MG-1042 commit to merge
(T001). Author rule (FR-012): never open the product stats sources or `stats.py` bodies.

## Phase 1: Setup

- [ ] T001 Merge the MG-1042 commit the lead names (`git merge --no-edit <sha>`, committed at once); record the index export format (file name, header, row layout, 0- or 1-based) as research R7 in `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/research.md` (pre-gate edit)
- [ ] T002 Add the new sources, MG-721 quantile-rule quote and R2 rows to `tests/oracles/stats_methods/PROTOCOL.md`; add the cited constants to `constants.txt`: `6364136223846793005 | O'Neill 2014 | PCG32 multiplier`, `20261209 | this spec FR-004 | Monte Carlo seed`

## Phase 2: Foundational (test material before code)

- [ ] T003 [P] [US1] Write `tests/oracles/stats_methods/contract/goldens/holm.json` (Holm 1979 worked example, unsorted, tied, all equal, single p, p = 1) and `bh_fdr.json` (same shapes), each with `working` and `tol: exact`
- [ ] T004 [P] [US2] Write `contract/indices/*.txt` in the MG-1042 format and `goldens/percentile_bootstrap_ci.json`, `cluster_bootstrap_ci.json` (exact mode, hand quantiles; one-unit and all-equal collapse cases; unequal clusters)
- [ ] T005 [P] Write `contract/planted/` (one wrong field per new method) and `contract/invalid/` (empty family, p = 1.5, p non-number, index out of range, wrong row length, malformed header, empty cluster)
- [ ] T006 Add mutation rows to the contract cases (`holm-step` must fail `holm` goldens; `index-off-by-one` must fail bootstrap exact goldens) and regenerate `contract/manifest.sha256`
- [ ] T007 [P] [US2] Write `tests/oracles/stats_methods/StatsBootstrapMc.cmake` (each MG-721 `percentile_bootstrap_ci` / `cluster_bootstrap_ci` case with `exact_distribution`: exact quantile, oracle Monte Carlo with seed 20261209 stream 54 and 200,000 resamples, tolerance max(0.02 x width, 3 x SE) per research R3; FATAL on any bound outside)
- [ ] T008 [P] [US3] Write `tests/oracles/stats_methods/parity/ThreeWayParity.cmake` (legs and call surfaces from `tests/r6/runner/test_stats_parity.py`; case sources MG-721 12 ids + D/S/P + pins for the 13 methods; tolerance classes exact, `ulp:4`/`rel:1e-12`; planted product value per group in the driver's copy; Python leg Not Run on an unpinned CPython; not-in-oracle list of 8 ids + BCa; logs per group to the evidence folder)

## Phase 3: User Story 1 - adjustments (P1)

- [ ] T009 [US1] Write `tests/oracles/stats_methods/adjust.h/.cpp` (Holm step-down, BH step-up, stable ties by original index, input-order output, rejection count, `holm-step` plant) and wire `holm`, `bh_fdr` into `main.cpp`; build through the build token; run the contract

## Phase 4: User Story 2 - bootstrap (P1)

- [ ] T010 [US2] Write `tests/oracles/stats_methods/pcg32.h/.cpp` from O'Neill 2014 with the paper's demo-seed vector as a contract case
- [ ] T011 [US2] Write `tests/oracles/stats_methods/bootstrap.h/.cpp` (percentile and cluster; exact mode reading the index file, Monte Carlo mode; `index-off-by-one` plant; refusals) and wire `--indices`, `--mc-seed`, `--mc-stream`, `--mc-resamples` into `main.cpp`; run the contract and `StatsBootstrapMc.cmake`
- [ ] T012 [US2] Register `oracle.stats_bootstrap_mc` (TIMEOUT 600, exit-code judged) in `tests/oracles/stats_methods/Register.cmake`

## Phase 5: User Story 3 - three-way parity (P2)

- [ ] T013 [US3] Run the parity driver by hand; any disagreement is investigated and recorded as a finding (oracle fix with a cited reason, or a product finding reported to the lead); never a tolerance change
- [ ] T014 [US3] Register `governance.r6_stats_parity_native` in `tests/governance/CMakeLists.txt` next to `governance.r6_stats_parity` (unchanged), TIMEOUT 900, judged by exit code (S11: after the predecessors' edits in this branch)

## Phase 6: Polish

- [ ] T015 Extend `cmake/OracleIndependence.cmake` comparison set for the new files (S18, after MG-1047's guard commit); run `governance.oracle_independence`
- [ ] T016 Run `oracle.stats_methods_contract`, `oracle.stats_bootstrap_mc`, `governance.r6_stats_parity_native`, `governance.r6_stats_parity`, `governance.oracle_independence` and `^(governance|docs)\.` through the test token (-j 4 --timeout 900); logs to `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/evidence/`
- [ ] T017 Scope check: no diff under `src/`, `include/`, `scripts/experiments/`, `tests/r6/stats/reference/`; record `evidence/scope.txt`

## Dependencies

T001 (MG-1042) and MG-1047 done -> everything. T003-T008 before T009. US1 and US2 independent after T008; US3 after
US1 and US2. T014 and T015 last (S11, S18).

## Parallel examples

T003, T004, T005, T007, T008 are disjoint files.

## Implementation strategy

MVP = US1 (adjustments; like everything here it starts only after the implement gate, T001); then US2; then parity and the native registration.
