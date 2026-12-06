# Implementation Plan: E09 seed variance

**Branch**: `feat/mg-765-781-album-seq-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E09 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E09`): a new registered analysis
scripts/experiments/e09/analysis.py reads, for each of 20 seeds (20261203 + k, k = 0..19), the composite score of the 24
R6-004 plans from one `studio lab rank --ranker composite --compile-seed S` call on a pool folder holding the 24 plans,
and every registered metric of each plan and seed from `studio metrics --input <plan> --seeds S`. It reports the
composite ICC(1) with a brief-cluster bootstrap interval (primary), per-metric ICC and seed SD (per-metric.json), the
seed-insensitive briefs, and the related-pair sensitivity. Pre-built before MG-769: the test drives the analysis on a
simulated studio CLI and dry-runs the real entry on a planted root with two briefs and two seeds on the slot's binaries.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context; stats.py (`icc1`, the R6-127 ids icc_oneway and
cluster_bootstrap_ci); studio CLI binaries (`lab rank`, `metrics`)
**Storage**: results/E-09/ (result.md, per-metric.json) on the run of record; out/r6-dry for dry runs
**Testing**: `research.r6_e09` (tests/r6/e09/test_e09.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: run of record about 20 rank calls + 480 metrics calls (about 4 minutes); test within 300 s
**Constraints**: no src/ change; offline; no process or socket module in the analysis
**Scale/Scope**: about 130 lines of analysis, about 150 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD: PASS. Python only in scripts/experiments and its tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; the run of record stays an open task).
- Preserve fixture hashes: PASS (the R6-004 songs are read, never changed).

## Registered analysis (from E09, entry sha256 `d570c504…aa82`)

24 briefs x 20 seeds, same generator spec, no arms. Primary: ICC(1) of the composite (between-brief share of variance),
one-way random-effects ICC with brief-cluster bootstrap CI. Secondaries: per-metric ICC; per-metric seed SD. Support
predicate `composite_icc >= 0.5`; falsifier composite ICC < 0.5. Weight check: no p, no family. Exclusions: crashes and
timeouts only, counted and listed. Methods icc_oneway, cluster_bootstrap_ci; fallback descriptive.

## Project Structure

```text
scripts/experiments/e09/analysis.py
scripts/experiments/README.md            (E09 row)
tests/r6/e09/test_e09.py
tests/r6/experiments.cmake               (research.r6_e09)
tests/r6/end_user_paths/honesty-reasons.json (test_e09.py)
specs/780-mg-780-e09-seed-variance/contracts/e09-check.md
```

## Design

1. `discover(catalog)`: both `lab rank` and `metrics` in the catalog; otherwise `not_estimable` with a coverage row.
2. Pool: copy the 24 plans into `ctx.out_dir/pool/` (file name = brief id + .mgl).
3. Per seed S: `lab rank --pool <pool> --ranker composite --compile-seed S` -> composite[brief][S] from
   `ranking.order[].{id, score}` (score null -> missing). Objectives used are taken from `result.objectives`.
4. Per brief and seed: `metrics --input <plan> --seeds S` -> values (id -> number or null).
5. Composite: groups = 20 values per brief; any missing composite cell -> `not_estimable` with the coverage table.
   `stats.icc1(groups)` gives the estimate and the brief-cluster bootstrap interval (10,000 resamples, seed 20261203);
   undefined -> `not_estimable`. Outcome support if >= 0.5 else contrary.
6. Per metric: groups of known values per brief (briefs with at least 2 known values); ICC point estimate from
   `stats.icc1(groups, resamples=1)` (interval discarded), seed SD = sqrt(within mean square); written to
   per-metric.json with known counts and reasons for undefined values.
7. Sensitivity: composite ICC without main-03 and main-15 (point estimate and interval), labelled.
8. Seed-insensitive briefs: those whose 20 composite values are equal, counted and listed.

## Complexity Tracking

None.
