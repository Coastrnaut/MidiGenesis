# Implementation Plan: E39 specification curve over the final confirmatory primaries

**Branch**: `feat/mg-752-877-client-runbooks` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/822-mg-822-e39-specification-curve-over-the-final-confirmat/spec.md`

## Summary

A registered analysis `scripts/experiments/e39/analysis.py`, run by `run_experiment.py E39` (R6-002 runner, entry hash
checked), reads the primaries from the frozen multiplicity registry, loads each source entry's stored raw table and
frozen result through the results registry (hash-checked against the source manifest), and calls the validated
specification curve of scripts/experiments/stats.py (MG-714) once per primary over the six dimensions frozen in E39.
It writes result.json, result.md and curves/ (one JSON and one SVG per primary) to results/E-39/. No product binary
runs. Pre-build on planted tables only; the run of record waits for MG-769 and every listed primary (Run hold).

## Technical Context

**Language/Version**: Python 3.10+ (`python -I`, standard library), experiments pipeline
**Primary Dependencies**: scripts/experiments/stats.py (`specification_curve`, `robustness_label`, `curve_svg`,
`validate_multiverse`), run_experiment.py, multiplicity_registry.json, evidence.py `results_build` (R6-058)
**Storage**: docs/lab/engineering/rounds/round6/results/E-39/ (RUN_FILES plus curves/)
**Testing**: research.r6_e39 (`tests/r6/e39/test_e39.py`, registered in tests/r6/experiments.cmake like
research.r6_e59): runner self-check, dry run on planted robust and fragile tables, mislabel -> void, missing raw ->
not_run, skipped dimensions listed
**Target Platform**: Windows x64, offline
**Project Type**: registered experiment (scripts, tests, docs)
**Performance Goals**: at most 17 primaries x 216 specifications x 1,999 resamples in under 30 minutes on one core
**Constraints**: entry unchanged; no p-value as E39's result; frozen outcomes and Holm never written; 0 USD; seed
20261203 with one `random.Random` per cell seeded from the cell id
**Scale/Scope**: 17 primaries in the registry today (E02, E03, E04, E05, E06, E08, E10, E17, E29, E31, E32, E43, E47,
E50, E52, E59, E63), read at run time

## Constitution Check

- Python only in scripts/experiments/ (plus its test): PASS (one analysis.py, one test, as for E59).
- Offline, recorded data only, no provider: PASS (FR-009).
- No fabricated evidence; null/contrary/not_estimable recorded: PASS (FR-007, FR-008; not_run named per primary).
- Preregistration: PASS with deviation D1 below, recorded in deviations.md before any analysis.

## Registered analysis (compared with E39 in analyze)

| E39 field | Plan |
|---|---|
| Primaries: every member of a claim-reason family of the frozen R6-123 registry | read `families[*].members` of multiplicity_registry.json; map `ENN.primary` to entry ENN |
| Dimensions: aggregation (seed mean, seed median, first seed only); zeros (drop, Pratt); exclusions (as registered; failures as failures); unknown (exclude, pessimistic, incomparable); test (Wilcoxon, sign, permutation of the mean); interval (percentile, cluster percentile) | declaration per primary with exactly these levels; the frozen level of each source as `preregistered`; non-applicable dimensions skipped and listed |
| At most 216 per primary; above 512 a seeded stratified sample of 512 | `enumerate_specifications`, `sample_specifications` (MULTIVERSE_LIMIT 512, seed 20261203) |
| Primary metric: same-sign share; robust >= 0.9, fragile < 0.5 | `specification_curve(...).summary.same_sign_share`, `robustness_label` |
| Secondaries: raw p < 0.05 share, median effect and range, most influential dimension, label changes | `significant_share`, `median_effect`, `effect_range`, `most_influential_dimension`; label changes counted from each specification's outcome class |
| Positive controls: planted robust and fragile tables; void if mislabelled | two planted tables in tests/r6/e39/ run first; a mislabel -> outcome `not_estimable` "void: control mislabelled" |
| Exclusions: none beyond the sources; missing or mismatching raw -> not_run | hash check via the source manifest; per-primary `not_run` with reason |
| Weight census, no family, no p, moves nothing | result `family: null`, `moves: []`, primary has no `p_raw` |

## Deviations (recorded in deviations.md before any analysis)

- **D1 (levels)**: stats.py's validated dimension table (MG-714) has aggregation {seed_mean, seed_median} and interval
  {percentile, bca}; E39 freezes aggregation {seed mean, seed median, first seed only} and interval {percentile,
  cluster percentile}. The entry governs: MG-822 adds `first_seed` and `cluster_percentile` to MULTIVERSE_DIMENSIONS
  (existing options kept, `bca` unused by E39) with validation cases in stats.py's validate set, before any run.
- **D2 (raw tables)**: E39 needs each source's per-unit raw table in the `mg.multiverse` row format (unit, cluster,
  seed, status ok|technical_failure, values). A source whose run folder stores none is `not_run` in E39 with reason
  `no raw table`; the result lists those sources so the gap is visible (spec Assumptions).

- **D3 (Holm beside, lead decision 2026-12-06, reversible)**: the runner refuses any adjusted value in result.json
  (MG-709), so the Holm-adjusted p of R6-090 is copied read-only from evidence-release/family-table.json into
  results/E-39/frozen-beside.json next to each frozen outcome; result.json carries the frozen outcome only.
- **D4 (seeds)**: the entry's "one random.Random per cell, seeded from the cell id" is met by the validated curve's
  fixed seeds (bootstrap seed 20261203 per specification, stratified sample with its own random.Random(20261203)).
- **D5 (primary estimate, lead decision 2026-12-06, reversible)**: the runner needs a numeric primary estimate; E39
  reports the median same-sign share over the labelled primaries, with `mde` "not_applicable (descriptive census)";
  the per-primary shares and labels in `primary.per` are the result.

## Project Structure

```text
scripts/experiments/e39/analysis.py        # registered analysis (new)
scripts/experiments/stats.py               # D1: two dimension levels plus validation cases
scripts/experiments/README.md              # E39 row
tests/r6/e39/test_e39.py                   # research.r6_e39 (new)
tests/r6/e39/controls/                     # planted robust and fragile raw tables and declarations
tests/r6/experiments.cmake                 # registration
docs/lab/engineering/rounds/round6/results/E-39/   # run of record only (after MG-769)
```

## Complexity Tracking

None beyond D1 (two option levels in a validated table).
