# Research: MG-1083b

- R1 Program. Decision: new cases in r6_runner_harness. Rationale: its Planted class already reproduces plant.py
  (registry hashes, freeze.py, fixture analyses, git with fixed dates). Alternative: a cmake -P script beside
  tests/evidence/runner/runner.cmake (rejected: the report mode needs planted runs and JSON reads per step).
- R2 Planted-mode subject. Decision: `mg_evidence deviations <run> --root <planted root>`. Rationale: the repository's
  run_experiment.py forwards `deviations` to it (MG-915/MG-963), so it is the live code; the old test read the
  pre-MG-963 Python function from an export only because the name moved. Inputs: manifest/result/attempts in the run
  folder; declarations at scripts/experiments/eNN/declared.json; the analysis-commit time from a planted git commit
  (GIT_COMMITTER_DATE = fixture value). The entry methods/fallback come from the manifest, equal to every fixture's
  `entry` (checked once while planning). Alternative: keep the Python function through a subprocess (rejected: tests
  the historical side, not the live one).
- R3 stats.py internal logs. Decision: end-to-end through planted analyses and the runner's attempt log and cluster
  count check (run_experiment.py reports stats.CALLS and stats.CLUSTER_BOOTSTRAPS to mg_evidence). Alternative: inline
  `python -c` against stats.py (rejected: Python test code inside C++).
- R4 VALIDATED_METHODS ids. Decision: a hand-written 20-id list compared with scripts/experiments/validated_methods.json
  and `studio stats describe --json` (validated_methods keys). Rationale: hand expected values; the C++ port's list is
  defined in VALIDATED_METHODS order.
- R5 Census routes. test_stats_parity.py and make_pins.py: exception stats-oracle (R8-07 deletes them with stats.py,
  owner Q1). Runner fixture analyses: pending MG-1085 (Python plug-ins the runner loads, like the live per-entry
  analyses). oracle_runner.py: MG-1083c (first active importer op_check.py). Reversible lead decisions.
