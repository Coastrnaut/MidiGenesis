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

- [X] T001 Merge the MG-1042 commit the lead names (`git merge --no-edit <sha>`, committed at once); record the index export format (file name, header, row layout, 0- or 1-based) as research R10 in `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/research.md` (pre-gate edit)
- [X] T002 Add the new sources, MG-721 quantile-rule quote and R2 rows to `tests/oracles/stats_methods/PROTOCOL.md`; add the cited constants to `constants.txt`: `6364136223846793005 | O'Neill 2014 | PCG32 multiplier`, `20261209 | this spec FR-004 | Monte Carlo seed`; add the BCa (Efron 1987; Efron and Tibshirani 1993 §14.3; Abramowitz and Stegun 26.2.2) and ICC (Shrout and Fleiss 1979; McGraw and Wong 1996) sources, the frozen MC SE formula with the 0.02 x width floor named as the binding term (S9), and the shared Divergence section (FR-018) if MG-1047 has not written it

## Phase 2: Foundational (test material before code)

- [X] T003 [P] [US1] Write `tests/oracles/stats_methods/contract/goldens/holm.json` (Holm 1979 worked example, unsorted, tied, all equal, single p, p = 1) and `bh_fdr.json` (same shapes), each with `working` and `tol: exact`
- [X] T004 [P] [US2] Write `contract/indices/*.txt` in the MG-1042 format and `goldens/percentile_bootstrap_ci.json`, `cluster_bootstrap_ci.json` (exact mode, hand quantiles; one-unit and all-equal collapse cases; unequal clusters)
- [X] T004a [P] [US2] (research objection 2026-12-09 via PM, FR-015) Write `contract/indices/bca_*.txt` and `goldens/bca_ci.json`: exactly 19 non-zero differences (`method: percentile_fallback`, reason), exactly 20 non-zero (z0, jackknife acceleration, adjusted levels and bounds in `working`, tol rel:1e-12), a z0-undefined case (every resample mean on one side: fallback with reason "z0 undefined"), an all-tied-differences case; say "hand-worked, no published table for fixed indices" in each `citation`
- [X] T004b [P] (research interim ruling 2026-12-09 via PM, FR-016) Write `goldens/icc_oneway.json`: Shrout and Fleiss 1979 Table 2 data with the published .17 (tol published:2, citation with table) and the same data hand-worked (tol rel:1e-12), one unbalanced-cluster case hand-worked with n0 shown, a zero-denominator case (`icc` null with reason)
- [X] T005 [P] Write `contract/planted/` (one wrong field per new method) and `contract/invalid/` (empty family, p = 1.5, p non-number, index out of range, wrong row length, malformed header, empty cluster, one ICC group, an empty ICC group, N = k)
- [X] T006 Add mutation rows to the contract cases (`holm-step` must fail `holm` goldens; `index-off-by-one` must fail bootstrap exact goldens) and regenerate `contract/manifest.sha256`
- [X] T007 [P] [US2] Write `tests/oracles/stats_methods/StatsBootstrapMc.cmake` (each MG-721 `percentile_bootstrap_ci` / `cluster_bootstrap_ci` case with `exact_distribution`: exact quantile, oracle Monte Carlo with seed 20261209 stream 54 and 200,000 resamples, tolerance max(0.02 x width, 3 x SE) per research R3; FATAL on any bound outside)
- [X] T008 [P] [US3] Write `tests/oracles/stats_methods/parity/ThreeWayParity.cmake` (legs and call surfaces from `tests/r6/runner/test_stats_parity.py`; case sources MG-721 13 ids + D/S/P + pins + the R7 BCa captures (only with exported indices and >= 20 non-zero) for the 17 methods; tolerance classes exact, `ulp:4`/`rel:1e-12`; planted product value per group in the driver's copy; Python leg Not Run on an unpinned CPython; coverage report (FR-009): the 7 MG-721 ids with research's ruling as reason, one row per public function declared in `include/midigenesis/analysis/experiment_stats.h` and `paired_stats.h` (declarations only, listed by a CMake regex over the headers) mapped to an oracle method or a reason, and the BCa fallback-band product finding; logs per group to the evidence folder)

## Phase 3: User Story 1 - adjustments (P1)

- [X] T009 [US1] Write `tests/oracles/stats_methods/adjust.h/.cpp` (Holm step-down, BH step-up, stable ties by original index, input-order output, rejection count, `holm-step` plant) and wire `holm`, `bh_fdr` into `main.cpp`; build through the build token; run the contract

## Phase 4: User Story 2 - bootstrap (P1)

- [X] T010 [US2] Write `tests/oracles/stats_methods/pcg32.h/.cpp` from O'Neill 2014 with the paper's demo-seed vector as a contract case
- [X] T011 [US2] Write `tests/oracles/stats_methods/bootstrap.h/.cpp` (percentile and cluster; exact mode reading the index file, Monte Carlo mode; `index-off-by-one` plant; refusals) and wire `--indices`, `--mc-seed`, `--mc-stream`, `--mc-resamples` into `main.cpp`; run the contract and `StatsBootstrapMc.cmake`
- [X] T011a [US2] Write `tests/oracles/stats_methods/normal.h/.cpp` (Phi via std::erfc, Phi^-1 by bisection to 1e-15 relative or 200 halvings) and `bca.h/.cpp` (FR-015), wire `bca_ci` into `main.cpp`; write `icc.h/.cpp` (FR-016) and wire `icc_oneway`; add to `StatsBootstrapMc.cmake` the BCa consistency row (MC output equals exact mode on the oracle's own exported draws); run the contract
- [X] T012 [US2] Register `oracle.stats_bootstrap_mc` (TIMEOUT 600, exit-code judged) in `tests/oracles/stats_methods/Register.cmake`

## Phase 5: User Story 3 - three-way parity (P2)

- [X] T013 [US3] Run the parity driver by hand; every disagreement is classified per FR-018 (product defect, oracle defect, spec ambiguity), proposed in `evidence/divergences.md` and reported to the lead for research's ruling; an oracle defect is fixed only under a dated deviation entry with every leg rerun; no silent golden or oracle edit; never a tolerance change
- [X] T014 [US3] Register `governance.r6_stats_parity_native` in `tests/governance/CMakeLists.txt` next to `governance.r6_stats_parity` (unchanged), TIMEOUT 900, judged by exit code (S11: after the predecessors' edits in this branch)

## Phase 6: Polish

- [X] T015 Extend `cmake/OracleIndependence.cmake` comparison set for the new files (S18, after MG-1047's guard commit); run `governance.oracle_independence`
- [X] T016 Run `oracle.stats_methods_contract`, `oracle.stats_bootstrap_mc`, `governance.r6_stats_parity_native`, `governance.r6_stats_parity`, `governance.oracle_independence` and `^(governance|docs)\.` through the test token (-j 4 --timeout 900); logs to `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/evidence/`
- [X] T016a (FR-017) Record in `evidence/scope.txt` that the oracle target has no compile definitions, forced includes or product include directories and that only the parity driver reads committed case files
- [X] T017 Scope check: no diff under `src/`, `include/`, `scripts/experiments/`, `tests/r6/stats/reference/`; record `evidence/scope.txt`

## Dependencies

T001 (MG-1042) and MG-1047 done -> everything. T003-T008 before T009. US1 and US2 independent after T008; US3 after
US1 and US2. T014 and T015 last (S11, S18).

## Parallel examples

T003, T004, T005, T007, T008 are disjoint files.

## Implementation strategy

MVP = US1 (adjustments; like everything here it starts only after the implement gate, T001); then US2; then parity and the native registration.

## Phase 7: Convergence

- [X] T018 Record in the parity report each `tests/r6/stats/r7/pins/*.json` file as covered or excluded with a reason (draw_order and multiverse pin product draws and multiverse rows, power pins sizing helpers outside the oracle) per US3/AC1 (partial)
- [X] T019 Align `data-model.md` bootstrap result fields with the implemented `low`/`high` (FR-015 naming) as a pre-gate wording edit per data-model.md (partial)

## Phase 8: Research rulings 2026-12-10 section 21 (a5 draft; branch round8/r8-rulings-a5a7)

- [X] T020 (FR-019, PD-01/PD-01b) Return the exact Wilson boundary limits in `src/analysis/stats/experiment_stats_proportion.cpp` `wilson`, the float-k copy `wilsonF` in `src/analysis/stats/experiment_stats_power.cpp` and `scripts/experiments/stats.py` `wilson`; update the Windows capture `tests/r6/stats/r7/captures/proportion-single-mde.json` (Wilson low 0.0, was the 6.94e-18 residue; `cli.r7_stats_proportion`); add the planted check `boundaryCases` to `tests/r6/stats/r7/r7_stats_check.cpp` (core.r7_stats_proportion: k = 0 and k = n for n = 10, 100, 300, 1000, n = 0 undefined, wilson_halfwidth at p = 0)
- [X] T021 (FR-019) Goldens `zero_of_300`, `all_of_300`, `zero_of_100` in `contract/goldens/wilson_ci.json`, boundary fields `exact` there and in the seven wilson boundary rows of `parity/cases.json`; rewrite `contract/manifest.sha256`
- [X] T022 (FR-020, PD-02) Oracle `exactBinomial` returns null p values with reason `no trials` at n = 0 (`tests/oracles/stats_methods/proportion.cpp`); golden `n_zero` in `contract/goldens/exact_binomial.json` (replaces the earlier every-p-1 case); planted check of the product's n = 0 result in `boundaryCases`; move PD-01, PD-01b, PD-02 to `resolved` in `parity/divergences.json` and let `ThreeWayParity.cmake` accept an empty list
- [X] T023 (FR-021) Refuse non-canonical index-matrix lines in `tests/oracles/stats_methods/bootstrap.cpp`; invalid case `contract/invalid/index_noncanonical.json` with `contract/indices/bad_noncanonical.txt`; PROTOCOL.md and `contract/README.md` state the format conditions, the PD-01/PD-02 and McNemar contract sentences, the MG-721 reference-provenance sentence and the TOST conventions
- [X] T024 Record the rulings in `evidence/divergences.md`; run `oracle.stats_methods_contract`, `oracle.stats_bootstrap_mc`, `governance.r6_stats_parity_native`, `governance.r6_stats_parity`, `governance.oracle_independence`, `core.r7_stats_proportion`, `core.r7_stats_power`, `core.r7_stats_validate` through the test token
