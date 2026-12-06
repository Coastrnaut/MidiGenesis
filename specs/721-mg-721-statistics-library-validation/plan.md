# Implementation Plan: Statistics library validation

**Branch**: `feat/mg-721-741-stats-critique` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/721-mg-721-statistics-library-validation/spec.md (MG-721, R6-127)

## Summary

The one statistics package `scripts/experiments/stats.py` gets a "Validation (MG-721)" section: the list
`VALIDATED_METHODS` (20 ids) with the function each id names, the five missing methods (`binomial_exact`,
`cluster_mean_t` with a Student t distribution from the regularized incomplete beta, `rule_of_three`, `fisher_exact`,
`cohen_kappa`), a reference checker that runs the package on every case of `tests/r6/stats/reference/<id>.json`, the
cluster-bootstrap coverage simulation (`multiprocessing` with at most 4 workers) and the `validate` sub-command that
writes `scripts/experiments/validated_methods.json` (`mg.stats.validated_methods/1`). Reference files are written by
`tests/r6/stats/stats_reference.py` (standard library only, nothing imported from scripts/experiments; published
worked examples carried with their citation). The simulation record lives at
`tests/r6/stats/cluster_bootstrap_coverage.json` (hit strings per cell) and its evidence copy under
`.autonomy/evidence/MG-721/`. The two-stage cluster bootstrap records its cluster count in a module list
`CLUSTER_BOOTSTRAPS`; the runner (`run_experiment.py`) clears it before the analysis and, after it, refuses the run as
`not_run: method_not_validated: cluster_bootstrap_ci below <k> clusters` when any count is below `min_clusters`.
Three tests: `tests/r6/stats/test_validation.py --part reference|simulation` and
`tests/r6/runner/test_unvalidated_method.py`.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake only for the ctest registration lines
**Primary Dependencies**: stats.py (existing methods, RandomStream, quantile7), run_experiment.py (method gate),
tests/r6/runner/plant.py (planted roots), tests/r6/stats/power_reference.py and test_multiverse.py (re-run as part of
the reference part)
**Storage**: JSON: 20 reference files, the simulation record, validated_methods.json, evidence self-test files
**Testing**: governance.r6_stats_reference_values, governance.r6_stats_cluster_bootstrap_sim,
governance.r6_runner_refuses_unvalidated_method; existing stats and runner tests stay green
**Target Platform**: Windows x64, Python 3.10+
**Project Type**: experiment statistics package (scripts/experiments)
**Performance Goals**: reference part under 300 s (it re-runs the power test); simulation sample check under 300 s;
full simulation (once, `validate --simulate`) about 30-60 minutes with 4 workers
**Constraints**: offline (no socket, no studio CLI); deterministic seeds; at most 4 helper processes (CLAUDE.md)
**Scale/Scope**: ~250 lines in stats.py, ~15 in run_experiment.py, one reference script, two test files

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments Python exception (CLAUDE.md); ctest registration only; mg_core untouched |
| II Offline deterministic | PASS | no network; RandomStream / random.Random with derived seeds; byte-identical regeneration |
| III Modular | PASS | one package; no second implementation of a method inside the package (reference script is test-only, separate by design) |
| V Test-first | PASS | planted wrong reference, planted unlisted id, planted below-minimum cluster bootstrap fail without the code |
| VI Honest quality | PASS | failed methods written `failed`, not hidden; Wilson undercoverage flagged; MC SE reported |
| VII Provenance | PASS | every reference case names its source; published examples cited; record carries seeds |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/stats.py                 (+ binomial_exact, t distribution, cluster_mean_t, rule_of_three,
                                                fisher_exact, cohen_kappa, VALIDATED_METHODS, reference checker,
                                                coverage simulation, `validate` sub-command, CLUSTER_BOOTSTRAPS,
                                                logging entries for the new methods)
scripts/experiments/run_experiment.py        (cluster-count gate after the analysis)
scripts/experiments/validated_methods.json   (generated)
scripts/experiments/README.md                (validate paragraph)
tests/r6/stats/stats_reference.py            (new: enumeration script writing reference/<id>.json)
tests/r6/stats/reference/<id>.json           (20 new files)
tests/r6/stats/cluster_bootstrap_coverage.json (generated simulation record)
tests/r6/stats/test_validation.py            (new: --part reference | simulation)
tests/r6/runner/test_unvalidated_method.py   (new)
tests/governance/CMakeLists.txt              (three tests)
tests/r6/end_user_paths/honesty-reasons.json (entries for the new test scripts)
tests/fixtures/pins-manifest.json            (classes of the new files)
```

## Design decisions

- D1 Reference sources: published worked examples where one is well known (Fisher's tea-tasting table, the Student
  sleep data paired t test, Shrout and Fleiss ICC(1,1)); everything else is enumerated in stats_reference.py with its
  own independent code (combinatorics, exact resampling distributions).
- D2 Resampled methods: the reference case is small enough to enumerate the exact bootstrap distribution
  (n^n ordered resamples for the percentile bootstrap, two-stage for the cluster bootstrap); the check is the exact
  mass below the lower limit and above the upper limit, each within 0.01 of 0.025. Permutation: exact branch at 1e-6,
  Monte Carlo branch (n = 18) within 0.01 of the enumerated exact p.
- D3 Tolerance classes: `closed` 1e-6 absolute, `resampled` 0.01 absolute on probabilities.
- D4 Simulation data: proportion by beta-binomial (rate 0.3, a + b = 1 / ICC - 1), shift by normal cluster effect
  (variance ICC) plus normal error (variance 1 - ICC), mean 0.5; 10 units per cluster; data from
  `random.Random(seed_rep)`, bootstrap `RandomStream(seed_rep)`, `seed_rep = 20261203 + 100003 * cell + rep`.
- D5 The ctest re-runs the first 20 replications of each of the 16 cells (320 bootstraps of 999 resamples) and the
  Wilson flag on the D4 cell.
- D6 validated_methods.json is generated from the reference results and the committed simulation record; `validate`
  without `--simulate` never re-runs the simulation; the reference test regenerates the file into a temporary folder
  and compares bytes with the committed one.
- D7 Cluster-count gate: `cluster_bootstrap_ci` appends `len(clusters)` to `CLUSTER_BOOTSTRAPS` on every call (not
  only outermost); `icc1` resamples whole clusters with its own loop and is not counted (clarification).
- D8 Logging (MG-706 call log): new methods are logged under their ids (`binomial_exact` → exact_binomial,
  `cluster_mean_t`, `rule_of_three`, `fisher_exact`, `cohen_kappa`, `tost_paired` → tost, `hodges_lehmann`,
  `icc1` → icc_oneway, `bh` → bh_fdr, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`); existing entries unchanged.

## Known issues

- Analyze MEDIUM U1: the reference part re-runs the MG-705 power test (own timeout 900 s); measured during implement,
  and if too slow the reference part records the power test's status from a faster check instead.
- Analyze LOW F1: the refusal is written `not_run: method_not_validated: ...` (outcome plus reason) in the contract and
  as the bare `reason` in US3; the same result.json.
- Analyze LOW C1: T001 (README) maps to no FR (documentation).

## Complexity Tracking

None.
